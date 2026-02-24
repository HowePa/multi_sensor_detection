#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <memory>
#include <string>
#include <mutex>
#include "inference/InferenceNode.h"
#include "inference/InferResult.h"

// 暂时注释服务类型包含
// #include "inference_interfaces/srv/switch_model.hpp"

InferenceNode::InferenceNode() : Node("inference_node") {
    // 声明参数
    declare_parameter("task_name", "primary_object_detection");
    declare_parameter("input_topic", "/pipeline/synced/image");
    declare_parameter("output_detections_topic", "/inference/result");
    declare_parameter("output_debug_topic", "/inference/debug_image");
    declare_parameter("enable_debug_output", false);
    
    // 模型参数
    declare_parameter("model.type", "yolov26m_pose");
    declare_parameter("model.model_path", "/opt/system/models/yolov26m_pose.engine");
    declare_parameter("model.device", "GPU");
    declare_parameter("model.confidence_threshold", 0.5);
    
    // 获取参数
    task_name_ = get_parameter("task_name").as_string();
    input_topic_ = get_parameter("input_topic").as_string();
    output_detections_topic_ = get_parameter("output_detections_topic").as_string();
    output_debug_topic_ = get_parameter("output_debug_topic").as_string();
    enable_debug_output_ = get_parameter("enable_debug_output").as_bool();
    
    // 模型参数
    model_type_ = get_parameter("model.type").as_string();
    model_path_ = get_parameter("model.model_path").as_string();
    device_ = get_parameter("model.device").as_string();
    confidence_threshold_ = get_parameter("model.confidence_threshold").as_double();
    
    // 创建发布器
    detections_publisher_ = create_publisher<vision_msgs::msg::Detection2DArray>(output_detections_topic_, 10);
    if (enable_debug_output_) {
        debug_image_publisher_ = create_publisher<sensor_msgs::msg::Image>(output_debug_topic_, 10);
    }
    
    // 创建订阅器
    image_subscriber_ = create_subscription<sensor_msgs::msg::Image>(
        input_topic_, 10, std::bind(&InferenceNode::image_callback, this, std::placeholders::_1));
    
    // 暂时注释服务创建
    // switch_model_service_ = create_service<inference_interfaces::srv::SwitchModel>(
    //     "/inference/switch_model", std::bind(&InferenceNode::switch_model_callback, this, 
    //     std::placeholders::_1, std::placeholders::_2));
    
    // 加载默认模型
    if (!load_default_model()) {
        RCLCPP_ERROR(get_logger(), "Failed to load default model");
        return;
    }
    
    RCLCPP_INFO(get_logger(), "InferenceNode initialized successfully");
    RCLCPP_INFO(get_logger(), "Current model: %s, Device: %s", model_type_.c_str(), device_.c_str());
}

InferenceNode::~InferenceNode() {
    // 卸载模型
    if (current_model_) {
        std::lock_guard<std::mutex> lock(model_mutex_);
        current_model_->unload();
    }
}

bool InferenceNode::load_default_model() {
    return switch_model(model_type_, model_path_, device_);
}

bool InferenceNode::switch_model(const std::string& model_type, const std::string& model_path, const std::string& device) {
    std::lock_guard<std::mutex> lock(model_mutex_);
    
    // 卸载当前模型
    if (current_model_) {
        current_model_->unload();
        current_model_.reset();
    }
    
    // 创建新模型实例
    current_model_ = ModelFactory::create_model(model_type);
    if (!current_model_) {
        RCLCPP_ERROR(get_logger(), "Failed to create model instance for type: %s", model_type.c_str());
        return false;
    }
    
    // 设置置信度阈值
    current_model_->set_conf_thresh(confidence_threshold_);
    
    // 加载模型
    if (!current_model_->load(model_path, device)) {
        RCLCPP_ERROR(get_logger(), "Failed to load model from: %s", model_path.c_str());
        current_model_.reset();
        return false;
    }
    
    // 更新模型参数
    model_type_ = model_type;
    model_path_ = model_path;
    device_ = device;
    
    RCLCPP_INFO(get_logger(), "Successfully switched to model: %s on device: %s", model_type.c_str(), device.c_str());
    return true;
}

void InferenceNode::image_callback(const sensor_msgs::msg::Image::SharedPtr image_msg) {
    // 转换 sensor_msgs/Image 到 cv::Mat
    cv::Mat input_image;
    try {
        input_image = cv_bridge::toCvCopy(image_msg, sensor_msgs::image_encodings::BGR8)->image;
    } catch (cv_bridge::Exception& e) {
        RCLCPP_ERROR(get_logger(), "cv_bridge exception: %s", e.what());
        return;
    }
    
    // 执行推理（加锁保护）
    std::shared_ptr<InferResult> result;
    {
        std::lock_guard<std::mutex> lock(model_mutex_);
        if (!current_model_ || !current_model_->is_loaded()) {
            RCLCPP_WARN(get_logger(), "No model loaded, skipping inference");
            return;
        }
        
        result = current_model_->infer(input_image);
    }
    
    if (!result) {
        RCLCPP_ERROR(get_logger(), "Inference failed");
        return;
    }
    
    // 发布推理结果
    publish_detections(result, image_msg->header);
    
    // 发布调试图像
    if (enable_debug_output_ && debug_image_publisher_) {
        publish_debug_image(input_image, result);
    }
}

// 暂时注释服务回调方法
// void InferenceNode::switch_model_callback(const std::shared_ptr<inference_interfaces::srv::SwitchModel::Request> request, 
//                                          const std::shared_ptr<inference_interfaces::srv::SwitchModel::Response> response) {
//     RCLCPP_INFO(get_logger(), "Received switch model request: type=%s, path=%s, device=%s", 
//                 request->model_type.c_str(), request->model_path.c_str(), request->device.c_str());
//     
//     // 执行模型切换
//     bool success = switch_model(request->model_type, request->model_path, request->device);
//     
//     // 设置响应
//     response->success = success;
//     if (success) {
//         response->message = "Successfully switched model";
//     } else {
//         response->message = "Failed to switch model";
//     }
//     
//     RCLCPP_INFO(get_logger(), "Switch model response: success=%d, message=%s", success, response->message.c_str());
// }

void InferenceNode::publish_detections(const std::shared_ptr<InferResult>& result, const std_msgs::msg::Header& header) {
    auto detections_msg = vision_msgs::msg::Detection2DArray();
    detections_msg.header = header;
    
    // 根据模型类型处理不同的结果
    if (result->model_type == "yolov8_det") {
        // 处理目标检测结果
        auto det_result = std::dynamic_pointer_cast<DetResult>(result);
        if (det_result) {
            for (const auto& bbox : det_result->bboxes) {
                if (bbox.confidence < confidence_threshold_) {
                    continue;
                }
                
                // 创建 Detection2D 消息
                vision_msgs::msg::Detection2D detection;
                detection.header = header;
                
                // 设置边界框
                detection.bbox.size_x = bbox.bbox.width;
                detection.bbox.size_y = bbox.bbox.height;
                detection.bbox.center.position.x = bbox.bbox.x + bbox.bbox.width / 2.0;
                detection.bbox.center.position.y = bbox.bbox.y + bbox.bbox.height / 2.0;
                
                // 设置置信度
                vision_msgs::msg::ObjectHypothesisWithPose hypothesis;
                hypothesis.hypothesis.class_id = bbox.class_name;
                hypothesis.hypothesis.score = bbox.confidence;
                detection.results.push_back(hypothesis);
                
                detections_msg.detections.push_back(detection);
            }
        }
    } else if (result->model_type == "yolov26m_pose") {
        // 处理姿态检测结果（这里简化处理，只发布人体检测框）
        auto pose_result = std::dynamic_pointer_cast<PoseResult>(result);
        if (pose_result) {
            for (const auto& pose : pose_result->poses) {
                if (pose.confidence < confidence_threshold_) {
                    continue;
                }
                
                // 计算人体边界框（简化处理）
                cv::Rect bbox;
                if (!pose.keypoints.empty()) {
                    int min_x = 9999, min_y = 9999;
                    int max_x = 0, max_y = 0;
                    for (const auto& kp : pose.keypoints) {
                        min_x = std::min(min_x, static_cast<int>(kp.x));
                        min_y = std::min(min_y, static_cast<int>(kp.y));
                        max_x = std::max(max_x, static_cast<int>(kp.x));
                        max_y = std::max(max_y, static_cast<int>(kp.y));
                    }
                    bbox = cv::Rect(min_x - 10, min_y - 10, max_x - min_x + 20, max_y - min_y + 20);
                }
                
                // 创建 Detection2D 消息
                vision_msgs::msg::Detection2D detection;
                detection.header = header;
                
                // 设置边界框
                detection.bbox.size_x = bbox.width;
                detection.bbox.size_y = bbox.height;
                detection.bbox.center.position.x = bbox.x + bbox.width / 2.0;
                detection.bbox.center.position.y = bbox.y + bbox.height / 2.0;
                
                // 设置置信度
                vision_msgs::msg::ObjectHypothesisWithPose hypothesis;
                hypothesis.hypothesis.class_id = "person";
                hypothesis.hypothesis.score = pose.confidence;
                detection.results.push_back(hypothesis);
                
                detections_msg.detections.push_back(detection);
            }
        }
    }
    
    // 发布检测结果
    detections_publisher_->publish(detections_msg);
}

void InferenceNode::publish_debug_image(const cv::Mat& image, const std::shared_ptr<InferResult>& result) {
    // 创建图像副本
    cv::Mat debug_image = image.clone();
    
    // 根据模型类型绘制不同的结果
    if (result->model_type == "yolov8_det") {
        // 绘制目标检测框
        auto det_result = std::dynamic_pointer_cast<DetResult>(result);
        if (det_result) {
            for (const auto& bbox : det_result->bboxes) {
                if (bbox.confidence < confidence_threshold_) {
                    continue;
                }
                
                // 绘制边界框
                cv::rectangle(debug_image, bbox.bbox, cv::Scalar(0, 255, 0), 2);
                
                // 绘制标签
                std::string label = bbox.class_name + " " + std::to_string(bbox.confidence);
                cv::putText(debug_image, label, cv::Point(bbox.bbox.x, bbox.bbox.y - 10),
                            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 2);
            }
        }
    } else if (result->model_type == "yolov26m_pose") {
        // 绘制姿态检测结果
        auto pose_result = std::dynamic_pointer_cast<PoseResult>(result);
        if (pose_result) {
            for (const auto& pose : pose_result->poses) {
                if (pose.confidence < confidence_threshold_) {
                    continue;
                }
                
                // 绘制关键点
                for (const auto& kp : pose.keypoints) {
                    cv::circle(debug_image, kp, 3, cv::Scalar(0, 0, 255), -1);
                }
                
                // 绘制骨架（简化处理）
                if (pose.keypoints.size() >= 17) {
                    // 绘制四肢连接
                    std::vector<std::pair<int, int>> skeleton = {
                        {0, 1}, {1, 2}, {2, 3}, {3, 4},  // 右臂
                        {0, 5}, {5, 6}, {6, 7}, {7, 8},  // 左臂
                        {0, 9}, {9, 10}, {10, 11}, {11, 12},  // 右腿
                        {0, 13}, {13, 14}, {14, 15}, {15, 16}   // 左腿
                    };
                    
                    for (const auto& pair : skeleton) {
                        cv::line(debug_image, pose.keypoints[pair.first], pose.keypoints[pair.second], 
                                 cv::Scalar(255, 0, 0), 2);
                    }
                }
            }
        }
    }
    
    // 转换为 sensor_msgs/Image 并发布
    sensor_msgs::msg::Image::SharedPtr img_msg = cv_bridge::CvImage(
        std_msgs::msg::Header(), sensor_msgs::image_encodings::BGR8, debug_image).toImageMsg();
    
    debug_image_publisher_->publish(*img_msg);
}

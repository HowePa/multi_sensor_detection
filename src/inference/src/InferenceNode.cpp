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

InferenceNode::InferenceNode() : Node("inference_node") {
    declare_parameter("task_name", "primary_object_detection");
    declare_parameter("input_topic", "/pipeline/main_perception_group/synced_bundle");
    declare_parameter("input_camera_id", "cam_front");
    declare_parameter("output_detections_topic", "/perception/primary_object_detection/detections");
    declare_parameter("output_debug_topic", "/perception/primary_object_detection/debug_image");
    declare_parameter("enable_debug_output", false);
    
    declare_parameter("model.type", "yolov8_det");
    declare_parameter("model.model_path", "/opt/system/models/yolov11s.engine");
    declare_parameter("model.device", "GPU");
    declare_parameter("model.confidence_threshold", 0.5);
    
    task_name_ = get_parameter("task_name").as_string();
    input_topic_ = get_parameter("input_topic").as_string();
    input_camera_id_ = get_parameter("input_camera_id").as_string();
    output_detections_topic_ = get_parameter("output_detections_topic").as_string();
    output_debug_topic_ = get_parameter("output_debug_topic").as_string();
    enable_debug_output_ = get_parameter("enable_debug_output").as_bool();
    
    model_type_ = get_parameter("model.type").as_string();
    model_path_ = get_parameter("model.model_path").as_string();
    device_ = get_parameter("model.device").as_string();
    confidence_threshold_ = get_parameter("model.confidence_threshold").as_double();
    
    inference_publisher_ = create_publisher<message::msg::InferenceResult>(output_detections_topic_, 10);
    if (enable_debug_output_) {
        debug_image_publisher_ = create_publisher<sensor_msgs::msg::Image>(output_debug_topic_, 10);
    }
    
    bundle_subscriber_ = create_subscription<message::msg::SyncedSensorBundle>(
        input_topic_, 10, std::bind(&InferenceNode::bundle_callback, this, std::placeholders::_1));
    
    switch_model_service_ = create_service<inference::srv::SwitchModel>(
        "~/switch_model", std::bind(&InferenceNode::switch_model_callback, this, 
        std::placeholders::_1, std::placeholders::_2));
    
    if (!load_default_model()) {
        RCLCPP_ERROR(get_logger(), "Failed to load default model");
        return;
    }
    
    RCLCPP_INFO(get_logger(), "InferenceNode initialized successfully");
    RCLCPP_INFO(get_logger(), "Task: %s, Camera ID: %s", task_name_.c_str(), input_camera_id_.c_str());
    RCLCPP_INFO(get_logger(), "Current model: %s, Device: %s", model_type_.c_str(), device_.c_str());
}

InferenceNode::~InferenceNode() {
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
    
    if (current_model_) {
        current_model_->unload();
        current_model_.reset();
    }
    
    current_model_ = ModelFactory::create_model(model_type);
    if (!current_model_) {
        RCLCPP_ERROR(get_logger(), "Failed to create model instance for type: %s", model_type.c_str());
        return false;
    }
    
    current_model_->set_conf_thresh(confidence_threshold_);
    
    if (!current_model_->load(model_path, device)) {
        RCLCPP_ERROR(get_logger(), "Failed to load model from: %s", model_path.c_str());
        current_model_.reset();
        return false;
    }
    
    model_type_ = model_type;
    model_path_ = model_path;
    device_ = device;
    
    RCLCPP_INFO(get_logger(), "Successfully switched to model: %s on device: %s", model_type.c_str(), device.c_str());
    return true;
}

void InferenceNode::switch_model_callback(const std::shared_ptr<inference::srv::SwitchModel::Request> request,
                                          const std::shared_ptr<inference::srv::SwitchModel::Response> response) {
    RCLCPP_INFO(get_logger(), "Received switch model request: type=%s, path=%s, device=%s", 
                request->model_type.c_str(), request->model_path.c_str(), request->device.c_str());
    
    bool success = switch_model(request->model_type, request->model_path, request->device);
    
    response->success = success;
    if (success) {
        response->message = "Successfully switched to model: " + request->model_type;
    } else {
        response->message = "Failed to switch to model: " + request->model_type;
    }
    
    RCLCPP_INFO(get_logger(), "Switch model response: success=%s, message=%s", 
                success ? "true" : "false", response->message.c_str());
}

void InferenceNode::bundle_callback(const message::msg::SyncedSensorBundle::SharedPtr bundle_msg) {
    int image_idx = -1;
    for (size_t i = 0; i < bundle_msg->camera_ids.size(); ++i) {
        if (bundle_msg->camera_ids[i] == input_camera_id_) {
            image_idx = static_cast<int>(i);
            break;
        }
    }
    
    if (image_idx < 0) {
        RCLCPP_WARN(get_logger(), "Camera ID '%s' not found in bundle with %zu cameras", 
                    input_camera_id_.c_str(), bundle_msg->camera_ids.size());
        return;
    }
    
    cv::Mat input_image;
    try {
        input_image = cv_bridge::toCvCopy(bundle_msg->images[image_idx], 
                                          sensor_msgs::image_encodings::BGR8)->image;
    } catch (cv_bridge::Exception& e) {
        RCLCPP_ERROR(get_logger(), "cv_bridge exception: %s", e.what());
        return;
    }
    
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
    
    publish_inference_result(result, bundle_msg->header);
    
    if (enable_debug_output_ && debug_image_publisher_) {
        publish_debug_image(input_image, result);
    }
}

void InferenceNode::publish_inference_result(const std::shared_ptr<InferResult>& result, 
                                              const std_msgs::msg::Header& header) {
    auto inference_msg = message::msg::InferenceResult();
    inference_msg.header = header;
    inference_msg.model_type = result->model_type;
    inference_msg.task_name = task_name_;
    inference_msg.infer_time_ms = result->infer_time;
    inference_msg.source_camera_id = input_camera_id_;
    
    inference_msg.detections.header = header;
    
    if (result->model_type == "yolov8_det") {
        auto det_result = std::dynamic_pointer_cast<DetResult>(result);
        if (det_result) {
            for (const auto& bbox : det_result->bboxes) {
                if (bbox.confidence < confidence_threshold_) {
                    continue;
                }
                
                vision_msgs::msg::Detection2D detection;
                detection.header = header;
                
                detection.bbox.size_x = bbox.bbox.width;
                detection.bbox.size_y = bbox.bbox.height;
                detection.bbox.center.position.x = bbox.bbox.x + bbox.bbox.width / 2.0;
                detection.bbox.center.position.y = bbox.bbox.y + bbox.bbox.height / 2.0;
                
                vision_msgs::msg::ObjectHypothesisWithPose hypothesis;
                hypothesis.hypothesis.class_id = bbox.class_name;
                hypothesis.hypothesis.score = bbox.confidence;
                detection.results.push_back(hypothesis);
                
                inference_msg.detections.detections.push_back(detection);
            }
        }
    } else if (result->model_type == "yolov26m_pose") {
        auto pose_result = std::dynamic_pointer_cast<PoseResult>(result);
        if (pose_result) {
            for (const auto& pose : pose_result->poses) {
                if (pose.confidence < confidence_threshold_) {
                    continue;
                }
                
                message::msg::Pose2D pose_msg;
                pose_msg.person_id = pose.person_id;
                pose_msg.confidence = pose.confidence;
                
                for (const auto& kp : pose.keypoints) {
                    pose_msg.keypoints_xy.push_back(kp.x);
                    pose_msg.keypoints_xy.push_back(kp.y);
                }
                pose_msg.keypoint_scores = pose.scores;
                
                inference_msg.poses.push_back(pose_msg);
                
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
                
                vision_msgs::msg::Detection2D detection;
                detection.header = header;
                
                detection.bbox.size_x = bbox.width;
                detection.bbox.size_y = bbox.height;
                detection.bbox.center.position.x = bbox.x + bbox.width / 2.0;
                detection.bbox.center.position.y = bbox.y + bbox.height / 2.0;
                
                vision_msgs::msg::ObjectHypothesisWithPose hypothesis;
                hypothesis.hypothesis.class_id = "person";
                hypothesis.hypothesis.score = pose.confidence;
                detection.results.push_back(hypothesis);
                
                inference_msg.detections.detections.push_back(detection);
            }
        }
    }
    
    inference_publisher_->publish(inference_msg);
}

void InferenceNode::publish_debug_image(const cv::Mat& image, const std::shared_ptr<InferResult>& result) {
    cv::Mat debug_image = image.clone();
    
    if (result->model_type == "yolov8_det") {
        auto det_result = std::dynamic_pointer_cast<DetResult>(result);
        if (det_result) {
            for (const auto& bbox : det_result->bboxes) {
                if (bbox.confidence < confidence_threshold_) {
                    continue;
                }
                
                cv::rectangle(debug_image, bbox.bbox, cv::Scalar(0, 255, 0), 2);
                
                std::string label = bbox.class_name + " " + 
                                    std::to_string(static_cast<int>(bbox.confidence * 100)) + "%";
                cv::putText(debug_image, label, cv::Point(bbox.bbox.x, bbox.bbox.y - 10),
                            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 2);
            }
        }
    } else if (result->model_type == "yolov26m_pose") {
        auto pose_result = std::dynamic_pointer_cast<PoseResult>(result);
        if (pose_result) {
            for (const auto& pose : pose_result->poses) {
                if (pose.confidence < confidence_threshold_) {
                    continue;
                }
                
                for (const auto& kp : pose.keypoints) {
                    cv::circle(debug_image, cv::Point(static_cast<int>(kp.x), static_cast<int>(kp.y)), 
                               3, cv::Scalar(0, 0, 255), -1);
                }
                
                if (pose.keypoints.size() >= 17) {
                    std::vector<std::pair<int, int>> skeleton = {
                        {0, 1}, {1, 2}, {2, 3}, {3, 4},
                        {0, 5}, {5, 6}, {6, 7}, {7, 8},
                        {0, 9}, {9, 10}, {10, 11}, {11, 12},
                        {0, 13}, {13, 14}, {14, 15}, {15, 16}
                    };
                    
                    for (const auto& pair : skeleton) {
                        cv::line(debug_image, 
                                 cv::Point(static_cast<int>(pose.keypoints[pair.first].x), 
                                           static_cast<int>(pose.keypoints[pair.first].y)),
                                 cv::Point(static_cast<int>(pose.keypoints[pair.second].x), 
                                           static_cast<int>(pose.keypoints[pair.second].y)),
                                 cv::Scalar(255, 0, 0), 2);
                    }
                }
            }
        }
    }
    
    sensor_msgs::msg::Image::SharedPtr img_msg = cv_bridge::CvImage(
        std_msgs::msg::Header(), sensor_msgs::image_encodings::BGR8, debug_image).toImageMsg();
    
    debug_image_publisher_->publish(*img_msg);
}

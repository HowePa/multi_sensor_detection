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
    declare_parameter("input_topic", "/pipeline/main_perception_group/synced_bundle");
    
    input_topic_ = get_parameter("input_topic").as_string();
    
    load_task_configs();
    
    if (!initialize_tasks()) {
        RCLCPP_ERROR(get_logger(), "Failed to initialize inference tasks");
        return;
    }
    
    bundle_subscriber_ = create_subscription<message::msg::SyncedSensorBundle>(
        input_topic_, 10, std::bind(&InferenceNode::bundle_callback, this, std::placeholders::_1));
    
    switch_model_service_ = create_service<inference::srv::SwitchModel>(
        "~/switch_model", std::bind(&InferenceNode::switch_model_callback, this, 
        std::placeholders::_1, std::placeholders::_2));
    
    RCLCPP_INFO(get_logger(), "InferenceNode initialized with %zu tasks", task_configs_.size());
    for (const auto& config : task_configs_) {
        RCLCPP_INFO(get_logger(), "  Task: %s, Camera: %s, Model: %s", 
                    config.task_name.c_str(), config.input_camera_id.c_str(), config.model_type.c_str());
    }
}

InferenceNode::~InferenceNode() {
    std::lock_guard<std::mutex> lock(model_mutex_);
    for (auto& pair : models_) {
        if (pair.second) {
            pair.second->unload();
        }
    }
    models_.clear();
}

void InferenceNode::load_task_configs() {
    declare_parameter("tasks", std::vector<std::string>());
    
    auto task_names = get_parameter("tasks").as_string_array();
    
    if (task_names.empty()) {
        RCLCPP_INFO(get_logger(), "No tasks parameter found, loading single task from legacy parameters");
        
        InferenceTaskConfig config;
        declare_parameter("task_name", "primary_object_detection");
        declare_parameter("input_camera_id", "cam_front");
        declare_parameter("output_detections_topic", "/perception/primary_object_detection/detections");
        declare_parameter("output_debug_topic", "/perception/primary_object_detection/debug_image");
        declare_parameter("enable_debug_output", false);
        declare_parameter("enabled", true);
        
        declare_parameter("model.type", "yolov8_det");
        declare_parameter("model.model_path", "/opt/system/models/yolov11s.engine");
        declare_parameter("model.device", "GPU");
        declare_parameter("model.confidence_threshold", 0.5);
        declare_parameter("model.iou_threshold", 0.4);
        declare_parameter("model.input_width", 640);
        declare_parameter("model.input_height", 640);
        declare_parameter("model.class_names", std::vector<std::string>());
        
        config.task_name = get_parameter("task_name").as_string();
        config.input_camera_id = get_parameter("input_camera_id").as_string();
        config.output_detections_topic = get_parameter("output_detections_topic").as_string();
        config.output_debug_topic = get_parameter("output_debug_topic").as_string();
        config.enable_debug_output = get_parameter("enable_debug_output").as_bool();
        config.enabled = true;
        
        config.model_type = get_parameter("model.type").as_string();
        config.model_path = get_parameter("model.model_path").as_string();
        config.device = get_parameter("model.device").as_string();
        config.confidence_threshold = get_parameter("model.confidence_threshold").as_double();
        config.iou_threshold = get_parameter("model.iou_threshold").as_double();
        config.input_width = get_parameter("model.input_width").as_int();
        config.input_height = get_parameter("model.input_height").as_int();
        config.class_names = get_parameter("model.class_names").as_string_array();
        
        task_configs_.push_back(config);
        return;
    }
    
    for (const auto& task_name : task_names) {
        InferenceTaskConfig config;
        config.task_name = task_name;
        
        std::string prefix = "tasks." + task_name;
        
        declare_parameter(prefix + ".input_camera_id", "cam_front");
        declare_parameter(prefix + ".output_detections_topic", "/perception/" + task_name + "/detections");
        declare_parameter(prefix + ".output_debug_topic", "/perception/" + task_name + "/debug_image");
        declare_parameter(prefix + ".enable_debug_output", false);
        declare_parameter(prefix + ".enabled", true);
        
        declare_parameter(prefix + ".model.type", "yolov8_det");
        declare_parameter(prefix + ".model.model_path", "/opt/system/models/yolov11s.engine");
        declare_parameter(prefix + ".model.device", "GPU");
        declare_parameter(prefix + ".model.confidence_threshold", 0.5);
        declare_parameter(prefix + ".model.iou_threshold", 0.4);
        declare_parameter(prefix + ".model.input_width", 640);
        declare_parameter(prefix + ".model.input_height", 640);
        declare_parameter(prefix + ".model.class_names", std::vector<std::string>());
        
        config.input_camera_id = get_parameter(prefix + ".input_camera_id").as_string();
        config.output_detections_topic = get_parameter(prefix + ".output_detections_topic").as_string();
        config.output_debug_topic = get_parameter(prefix + ".output_debug_topic").as_string();
        config.enable_debug_output = get_parameter(prefix + ".enable_debug_output").as_bool();
        config.enabled = get_parameter(prefix + ".enabled").as_bool();
        
        config.model_type = get_parameter(prefix + ".model.type").as_string();
        config.model_path = get_parameter(prefix + ".model.model_path").as_string();
        config.device = get_parameter(prefix + ".model.device").as_string();
        config.confidence_threshold = get_parameter(prefix + ".model.confidence_threshold").as_double();
        config.iou_threshold = get_parameter(prefix + ".model.iou_threshold").as_double();
        config.input_width = get_parameter(prefix + ".model.input_width").as_int();
        config.input_height = get_parameter(prefix + ".model.input_height").as_int();
        config.class_names = get_parameter(prefix + ".model.class_names").as_string_array();
        
        task_configs_.push_back(config);
        RCLCPP_INFO(get_logger(), "Loaded task config: %s for camera %s", 
                    config.task_name.c_str(), config.input_camera_id.c_str());
    }
}

bool InferenceNode::initialize_tasks() {
    for (const auto& config : task_configs_) {
        if (!config.enabled) {
            RCLCPP_INFO(get_logger(), "Task %s is disabled, skipping", config.task_name.c_str());
            continue;
        }
        
        inference_publishers_[config.task_name] = 
            create_publisher<message::msg::InferenceResult>(config.output_detections_topic, 10);
        
        if (config.enable_debug_output) {
            debug_publishers_[config.task_name] = 
                create_publisher<sensor_msgs::msg::Image>(config.output_debug_topic, 10);
        }
        
        if (!load_model_for_task(config)) {
            RCLCPP_ERROR(get_logger(), "Failed to load model for task: %s", config.task_name.c_str());
            return false;
        }
    }
    
    return !task_configs_.empty();
}

bool InferenceNode::load_model_for_task(const InferenceTaskConfig& config) {
    std::lock_guard<std::mutex> lock(model_mutex_);
    
    auto model = ModelFactory::create_model(config.model_type);
    if (!model) {
        RCLCPP_ERROR(get_logger(), "Failed to create model instance for type: %s", config.model_type.c_str());
        return false;
    }
    
    model->set_conf_thresh(config.confidence_threshold);
    
    if (!model->load(config.model_path, config.device)) {
        RCLCPP_ERROR(get_logger(), "Failed to load model from: %s", config.model_path.c_str());
        return false;
    }
    
    models_[config.task_name] = std::move(model);
    
    RCLCPP_INFO(get_logger(), "Loaded model %s for task %s on device %s", 
                config.model_type.c_str(), config.task_name.c_str(), config.device.c_str());
    return true;
}

int InferenceNode::find_camera_index(const message::msg::SyncedSensorBundle::SharedPtr bundle_msg,
                                      const std::string& camera_id) {
    for (size_t i = 0; i < bundle_msg->camera_ids.size(); ++i) {
        if (bundle_msg->camera_ids[i] == camera_id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void InferenceNode::bundle_callback(const message::msg::SyncedSensorBundle::SharedPtr bundle_msg) {
    std::map<std::string, cv::Mat> camera_images;
    
    for (const auto& config : task_configs_) {
        if (!config.enabled) {
            continue;
        }
        
        int image_idx = find_camera_index(bundle_msg, config.input_camera_id);
        if (image_idx < 0) {
            RCLCPP_DEBUG(get_logger(), "Camera ID '%s' not found in bundle for task '%s'", 
                        config.input_camera_id.c_str(), config.task_name.c_str());
            continue;
        }
        
        cv::Mat input_image;
        try {
            input_image = cv_bridge::toCvCopy(bundle_msg->images[image_idx], 
                                              sensor_msgs::image_encodings::BGR8)->image;
        } catch (cv_bridge::Exception& e) {
            RCLCPP_ERROR(get_logger(), "cv_bridge exception for task %s: %s", 
                        config.task_name.c_str(), e.what());
            continue;
        }
        
        process_task(config, input_image, bundle_msg->header);
    }
}

void InferenceNode::process_task(const InferenceTaskConfig& config, 
                                  const cv::Mat& image,
                                  const std_msgs::msg::Header& header) {
    std::shared_ptr<InferResult> result;
    {
        std::lock_guard<std::mutex> lock(model_mutex_);
        
        auto it = models_.find(config.task_name);
        if (it == models_.end() || !it->second || !it->second->is_loaded()) {
            RCLCPP_WARN(get_logger(), "No model loaded for task: %s", config.task_name.c_str());
            return;
        }
        
        result = it->second->infer(image);
    }
    
    if (!result) {
        RCLCPP_ERROR(get_logger(), "Inference failed for task: %s", config.task_name.c_str());
        return;
    }
    
    publish_inference_result(result, config, header);
    
    if (config.enable_debug_output) {
        auto debug_pub_it = debug_publishers_.find(config.task_name);
        if (debug_pub_it != debug_publishers_.end()) {
            publish_debug_image(image, result, config);
        }
    }
}

void InferenceNode::switch_model_callback(const std::shared_ptr<inference::srv::SwitchModel::Request> request,
                                          const std::shared_ptr<inference::srv::SwitchModel::Response> response) {
    std::string task_name = request->task_name;
    if (task_name.empty() && !task_configs_.empty()) {
        task_name = task_configs_[0].task_name;
    }
    
    RCLCPP_INFO(get_logger(), "Received switch model request for task %s: type=%s, path=%s, device=%s", 
                task_name.c_str(), request->model_type.c_str(), 
                request->model_path.c_str(), request->device.c_str());
    
    auto it = std::find_if(task_configs_.begin(), task_configs_.end(),
                           [&task_name](const InferenceTaskConfig& c) { return c.task_name == task_name; });
    
    if (it == task_configs_.end()) {
        response->success = false;
        response->message = "Task not found: " + task_name;
        RCLCPP_ERROR(get_logger(), "%s", response->message.c_str());
        return;
    }
    
    it->model_type = request->model_type;
    it->model_path = request->model_path;
    it->device = request->device;
    
    bool success = load_model_for_task(*it);
    
    response->success = success;
    if (success) {
        response->message = "Successfully switched to model: " + request->model_type + " for task: " + task_name;
    } else {
        response->message = "Failed to switch to model: " + request->model_type + " for task: " + task_name;
    }
    
    RCLCPP_INFO(get_logger(), "Switch model response: success=%s, message=%s", 
                success ? "true" : "false", response->message.c_str());
}

void InferenceNode::publish_inference_result(const std::shared_ptr<InferResult>& result, 
                                              const InferenceTaskConfig& config,
                                              const std_msgs::msg::Header& header) {
    auto inference_msg = message::msg::InferenceResult();
    inference_msg.header = header;
    inference_msg.model_type = result->model_type;
    inference_msg.task_name = config.task_name;
    inference_msg.infer_time_ms = result->infer_time;
    inference_msg.source_camera_id = config.input_camera_id;
    
    inference_msg.detections.header = header;
    
    if (result->model_type == "yolov8_det") {
        auto det_result = std::dynamic_pointer_cast<DetResult>(result);
        if (det_result) {
            for (const auto& bbox : det_result->bboxes) {
                if (bbox.confidence < config.confidence_threshold) {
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
                if (pose.confidence < config.confidence_threshold) {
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
    
    auto pub_it = inference_publishers_.find(config.task_name);
    if (pub_it != inference_publishers_.end()) {
        pub_it->second->publish(inference_msg);
    }
}

void InferenceNode::publish_debug_image(const cv::Mat& image, 
                                         const std::shared_ptr<InferResult>& result,
                                         const InferenceTaskConfig& config) {
    cv::Mat debug_image = image.clone();
    
    if (result->model_type == "yolov8_det") {
        auto det_result = std::dynamic_pointer_cast<DetResult>(result);
        if (det_result) {
            for (const auto& bbox : det_result->bboxes) {
                if (bbox.confidence < config.confidence_threshold) {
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
                if (pose.confidence < config.confidence_threshold) {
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
    
    auto pub_it = debug_publishers_.find(config.task_name);
    if (pub_it != debug_publishers_.end()) {
        pub_it->second->publish(*img_msg);
    }
}

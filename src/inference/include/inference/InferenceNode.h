#ifndef INFERENCE_NODE_H
#define INFERENCE_NODE_H

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include <message/msg/inference_result.hpp>
#include <inference/srv/switch_model.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <memory>
#include <string>
#include <mutex>
#include "BaseModel.h"
#include "ModelFactory.h"
#include "InferResult.h"

class InferenceNode : public rclcpp::Node {
private:
    rclcpp::Subscription<message::msg::SyncedSensorBundle>::SharedPtr bundle_subscriber_;
    rclcpp::Publisher<message::msg::InferenceResult>::SharedPtr inference_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr debug_image_publisher_;
    rclcpp::Service<inference::srv::SwitchModel>::SharedPtr switch_model_service_;
    
    std::unique_ptr<BaseModel> current_model_;
    std::mutex model_mutex_;
    
    std::string task_name_;
    std::string input_topic_;
    std::string input_camera_id_;
    std::string output_detections_topic_;
    std::string output_debug_topic_;
    bool enable_debug_output_;
    
    std::string model_type_;
    std::string model_path_;
    std::string device_;
    float confidence_threshold_;

public:
    InferenceNode();
    ~InferenceNode();

private:
    void bundle_callback(const message::msg::SyncedSensorBundle::SharedPtr bundle_msg);
    void switch_model_callback(const std::shared_ptr<inference::srv::SwitchModel::Request> request,
                               const std::shared_ptr<inference::srv::SwitchModel::Response> response);
    
    bool load_default_model();
    bool switch_model(const std::string& model_type, const std::string& model_path, const std::string& device);
    void publish_inference_result(const std::shared_ptr<InferResult>& result, const std_msgs::msg::Header& header);
    void publish_debug_image(const cv::Mat& image, const std::shared_ptr<InferResult>& result);
};

#endif // INFERENCE_NODE_H

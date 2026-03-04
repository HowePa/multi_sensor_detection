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
#include <vector>
#include <map>
#include "BaseModel.h"
#include "ModelFactory.h"
#include "InferResult.h"

struct InferenceTaskConfig {
    std::string task_name;
    std::string input_camera_id;
    std::string output_detections_topic;
    std::string output_debug_topic;
    bool enable_debug_output;
    bool enabled;
    
    std::string model_type;
    std::string model_path;
    std::string device;
    float confidence_threshold;
    float iou_threshold;
    int input_width;
    int input_height;
    std::vector<std::string> class_names;
};

class InferenceNode : public rclcpp::Node {
private:
    rclcpp::Subscription<message::msg::SyncedSensorBundle>::SharedPtr bundle_subscriber_;
    rclcpp::Service<inference::srv::SwitchModel>::SharedPtr switch_model_service_;
    
    std::vector<InferenceTaskConfig> task_configs_;
    std::map<std::string, std::unique_ptr<BaseModel>> models_;
    std::map<std::string, rclcpp::Publisher<message::msg::InferenceResult>::SharedPtr> inference_publishers_;
    std::map<std::string, rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr> debug_publishers_;
    
    std::string input_topic_;
    std::mutex model_mutex_;

public:
    InferenceNode();
    ~InferenceNode();

private:
    void load_task_configs();
    bool initialize_tasks();
    bool load_model_for_task(const InferenceTaskConfig& config);
    
    void bundle_callback(const message::msg::SyncedSensorBundle::SharedPtr bundle_msg);
    void process_task(const InferenceTaskConfig& config, 
                      const cv::Mat& image,
                      const std_msgs::msg::Header& header);
    
    void switch_model_callback(const std::shared_ptr<inference::srv::SwitchModel::Request> request,
                               const std::shared_ptr<inference::srv::SwitchModel::Response> response);
    
    void publish_inference_result(const std::shared_ptr<InferResult>& result, 
                                   const InferenceTaskConfig& config,
                                   const std_msgs::msg::Header& header);
    void publish_debug_image(const cv::Mat& image, 
                             const std::shared_ptr<InferResult>& result,
                             const InferenceTaskConfig& config);
    
    int find_camera_index(const message::msg::SyncedSensorBundle::SharedPtr bundle_msg,
                          const std::string& camera_id);
};

#endif

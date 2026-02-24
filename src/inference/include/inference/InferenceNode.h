#ifndef INFERENCE_NODE_H
#define INFERENCE_NODE_H

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <memory>
#include <string>
#include <mutex>
#include "BaseModel.h"
#include "ModelFactory.h"
#include "InferResult.h"

// 暂时注释服务类型前向声明
// namespace inference_interfaces {
// namespace srv {
// class SwitchModel;
// }
// }

class InferenceNode : public rclcpp::Node {
private:
    // 订阅器和发布器
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_subscriber_;
    rclcpp::Publisher<vision_msgs::msg::Detection2DArray>::SharedPtr detections_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr debug_image_publisher_;
    
    // 暂时注释服务成员变量
    // rclcpp::Service<inference_interfaces::srv::SwitchModel>::SharedPtr switch_model_service_;
    
    // 模型管理
    std::unique_ptr<BaseModel> current_model_;
    std::mutex model_mutex_;  // 模型切换和推理的互斥锁
    
    // 参数
    std::string task_name_;
    std::string input_topic_;
    std::string output_detections_topic_;
    std::string output_debug_topic_;
    bool enable_debug_output_;
    
    // 模型参数
    std::string model_type_;
    std::string model_path_;
    std::string device_;
    float confidence_threshold_;

public:
    InferenceNode();
    ~InferenceNode();

private:
    // 回调函数
    void image_callback(const sensor_msgs::msg::Image::SharedPtr image_msg);
    // 暂时注释服务回调方法
    // void switch_model_callback(const std::shared_ptr<inference_interfaces::srv::SwitchModel::Request> request, 
    //                            const std::shared_ptr<inference_interfaces::srv::SwitchModel::Response> response);
    
    // 辅助方法
    bool load_default_model();
    bool switch_model(const std::string& model_type, const std::string& model_path, const std::string& device);
    void publish_detections(const std::shared_ptr<InferResult>& result, const std_msgs::msg::Header& header);
    void publish_debug_image(const cv::Mat& image, const std::shared_ptr<InferResult>& result);
};

#endif // INFERENCE_NODE_H

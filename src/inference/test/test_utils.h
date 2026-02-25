#ifndef INFERENCE_TEST_UTILS_H
#define INFERENCE_TEST_UTILS_H

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include <message/msg/inference_result.hpp>
#include <inference/srv/switch_model.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <chrono>
#include <thread>
#include <memory>
#include <vector>
#include <fstream>

namespace inference_test {

inline cv::Mat createTestImage(int width = 640, int height = 480) {
    cv::Mat image(height, width, CV_8UC3, cv::Scalar(128, 128, 128));
    cv::rectangle(image, cv::Point(100, 100), cv::Point(300, 400), cv::Scalar(0, 255, 0), -1);
    cv::circle(image, cv::Point(200, 250), 50, cv::Scalar(255, 0, 0), -1);
    return image;
}

inline sensor_msgs::msg::Image::SharedPtr createTestImageMsg(int width = 640, int height = 480) {
    auto msg = std::make_shared<sensor_msgs::msg::Image>();
    msg->header.stamp = rclcpp::Clock().now();
    msg->header.frame_id = "camera_frame";
    msg->height = height;
    msg->width = width;
    msg->encoding = "bgr8";
    msg->is_bigendian = false;
    msg->step = width * 3;
    
    cv::Mat image = createTestImage(width, height);
    msg->data.assign(image.datastart, image.dataend);
    
    return msg;
}

inline message::msg::SyncedSensorBundle::SharedPtr createTestBundle(
    const std::string& camera_id = "cam_front",
    int width = 640,
    int height = 480) {
    
    auto bundle = std::make_shared<message::msg::SyncedSensorBundle>();
    bundle->header.stamp = rclcpp::Clock().now();
    bundle->header.frame_id = "camera_frame";
    bundle->sync_group_name = "test_group";
    
    bundle->camera_ids.push_back(camera_id);
    bundle->images.push_back(*createTestImageMsg(width, height));
    
    bundle->lidar_id = "test_lidar";
    bundle->gps_id = "test_gps";
    
    return bundle;
}

inline message::msg::SyncedSensorBundle::SharedPtr createMultiCameraBundle(
    const std::vector<std::string>& camera_ids) {
    
    auto bundle = std::make_shared<message::msg::SyncedSensorBundle>();
    bundle->header.stamp = rclcpp::Clock().now();
    bundle->header.frame_id = "camera_frame";
    bundle->sync_group_name = "test_group";
    
    for (const auto& id : camera_ids) {
        bundle->camera_ids.push_back(id);
        bundle->images.push_back(*createTestImageMsg());
    }
    
    return bundle;
}

class InferenceResultWaiter {
public:
    InferenceResultWaiter(std::shared_ptr<rclcpp::Node> node, const std::string& topic)
        : node_(node), received_(false), count_(0) {
        subscription_ = node_->create_subscription<message::msg::InferenceResult>(
            topic, 10,
            [this](message::msg::InferenceResult::SharedPtr msg) {
                received_ = true;
                count_++;
                last_message_ = msg;
            }
        );
    }
    
    bool wait(int timeout_ms = 5000) {
        auto start = std::chrono::steady_clock::now();
        while (!received_ && 
               std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::steady_clock::now() - start).count() < timeout_ms) {
            rclcpp::spin_some(node_);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return received_;
    }
    
    bool received() const { return received_; }
    int count() const { return count_; }
    message::msg::InferenceResult::SharedPtr lastMessage() const { return last_message_; }
    
    void reset() {
        received_ = false;
        count_ = 0;
        last_message_ = nullptr;
    }

private:
    std::shared_ptr<rclcpp::Node> node_;
    bool received_;
    int count_;
    rclcpp::Subscription<message::msg::InferenceResult>::SharedPtr subscription_;
    message::msg::InferenceResult::SharedPtr last_message_;
};

class SwitchModelClient {
public:
    SwitchModelClient(std::shared_ptr<rclcpp::Node> node, const std::string& service_name = "/inference_node/switch_model")
        : node_(node), success_(false) {
        client_ = node_->create_client<inference::srv::SwitchModel>(service_name);
    }
    
    bool call(const std::string& model_type, const std::string& model_path, const std::string& device, int timeout_ms = 5000) {
        if (!client_->wait_for_service(std::chrono::milliseconds(timeout_ms))) {
            return false;
        }
        
        auto request = std::make_shared<inference::srv::SwitchModel::Request>();
        request->model_type = model_type;
        request->model_path = model_path;
        request->device = device;
        
        auto future = client_->async_send_request(request);
        
        auto start = std::chrono::steady_clock::now();
        while (std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::steady_clock::now() - start).count() < timeout_ms) {
            if (future.wait_for(std::chrono::milliseconds(10)) == std::future_status::ready) {
                auto response = future.get();
                success_ = response->success;
                message_ = response->message;
                return true;
            }
        }
        return false;
    }
    
    bool success() const { return success_; }
    std::string message() const { return message_; }

private:
    std::shared_ptr<rclcpp::Node> node_;
    rclcpp::Client<inference::srv::SwitchModel>::SharedPtr client_;
    bool success_;
    std::string message_;
};

inline void spinNodes(std::vector<std::shared_ptr<rclcpp::Node>> nodes, int duration_ms) {
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - start).count() < duration_ms) {
        for (auto& node : nodes) {
            rclcpp::spin_some(node);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

inline std::string getModelPath() {
    return "/home/howepa/multi_sensor_detection/tmp/YOLO26/yolo26m-pose.pt";
}

inline bool modelFileExists() {
    std::ifstream f(getModelPath());
    return f.good();
}

}
#endif

#ifndef COORDINATOR_TEST_UTILS_H
#define COORDINATOR_TEST_UTILS_H

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include <chrono>
#include <thread>
#include <memory>
#include <vector>

namespace coordinator_test {

inline sensor_msgs::msg::Image::SharedPtr createTestImage(int width = 640, int height = 480) {
    auto msg = std::make_shared<sensor_msgs::msg::Image>();
    msg->header.stamp = rclcpp::Clock().now();
    msg->header.frame_id = "camera_frame";
    msg->height = height;
    msg->width = width;
    msg->encoding = "bgr8";
    msg->is_bigendian = false;
    msg->step = width * 3;
    msg->data.resize(height * width * 3, 128);
    return msg;
}

inline sensor_msgs::msg::PointCloud2::SharedPtr createTestPointCloud(int point_count = 100) {
    auto msg = std::make_shared<sensor_msgs::msg::PointCloud2>();
    msg->header.stamp = rclcpp::Clock().now();
    msg->header.frame_id = "lidar_frame";
    msg->height = 1;
    msg->width = point_count;
    msg->is_bigendian = false;
    msg->is_dense = true;
    
    msg->fields.resize(3);
    msg->fields[0].name = "x";
    msg->fields[0].offset = 0;
    msg->fields[0].datatype = sensor_msgs::msg::PointField::FLOAT32;
    msg->fields[0].count = 1;
    msg->fields[1].name = "y";
    msg->fields[1].offset = 4;
    msg->fields[1].datatype = sensor_msgs::msg::PointField::FLOAT32;
    msg->fields[1].count = 1;
    msg->fields[2].name = "z";
    msg->fields[2].offset = 8;
    msg->fields[2].datatype = sensor_msgs::msg::PointField::FLOAT32;
    msg->fields[2].count = 1;
    
    msg->point_step = 12;
    msg->row_step = msg->point_step * point_count;
    msg->data.resize(msg->row_step);
    
    for (int i = 0; i < point_count; ++i) {
        float x = static_cast<float>(i);
        float y = static_cast<float>(i * 2);
        float z = 0.0f;
        memcpy(&msg->data[i * 12 + 0], &x, 4);
        memcpy(&msg->data[i * 12 + 4], &y, 4);
        memcpy(&msg->data[i * 12 + 8], &z, 4);
    }
    
    return msg;
}

inline sensor_msgs::msg::NavSatFix::SharedPtr createTestGPS() {
    auto msg = std::make_shared<sensor_msgs::msg::NavSatFix>();
    msg->header.stamp = rclcpp::Clock().now();
    msg->header.frame_id = "gps_frame";
    msg->latitude = 39.9042;
    msg->longitude = 116.4074;
    msg->altitude = 50.0;
    msg->status.status = sensor_msgs::msg::NavSatStatus::STATUS_FIX;
    msg->status.service = sensor_msgs::msg::NavSatStatus::SERVICE_GPS;
    return msg;
}

template<typename MessageType>
class MockPublisher {
public:
    MockPublisher(std::shared_ptr<rclcpp::Node> node, const std::string& topic)
        : node_(node) {
        publisher_ = node_->create_publisher<MessageType>(topic, 10);
    }
    
    void publish(const MessageType& msg) {
        publisher_->publish(msg);
    }
    
    void publishWithTimestamp(rclcpp::Time timestamp) {
        if constexpr (std::is_same_v<MessageType, sensor_msgs::msg::Image>) {
            auto msg = createTestImage();
            msg->header.stamp = timestamp;
            publisher_->publish(*msg);
        } else if constexpr (std::is_same_v<MessageType, sensor_msgs::msg::PointCloud2>) {
            auto msg = createTestPointCloud();
            msg->header.stamp = timestamp;
            publisher_->publish(*msg);
        } else if constexpr (std::is_same_v<MessageType, sensor_msgs::msg::NavSatFix>) {
            auto msg = createTestGPS();
            msg->header.stamp = timestamp;
            publisher_->publish(*msg);
        }
    }
    
    size_t getNumSubscribers() const {
        return publisher_->get_subscription_count();
    }

private:
    std::shared_ptr<rclcpp::Node> node_;
    typename rclcpp::Publisher<MessageType>::SharedPtr publisher_;
};

class SyncBundleWaiter {
public:
    SyncBundleWaiter(std::shared_ptr<rclcpp::Node> node, const std::string& topic)
        : node_(node), received_(false), count_(0) {
        subscription_ = node_->create_subscription<message::msg::SyncedSensorBundle>(
            topic, 10,
            [this](message::msg::SyncedSensorBundle::SharedPtr msg) {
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
    message::msg::SyncedSensorBundle::SharedPtr lastMessage() const { return last_message_; }
    
    void reset() {
        received_ = false;
        count_ = 0;
        last_message_ = nullptr;
    }

private:
    std::shared_ptr<rclcpp::Node> node_;
    bool received_;
    int count_;
    rclcpp::Subscription<message::msg::SyncedSensorBundle>::SharedPtr subscription_;
    message::msg::SyncedSensorBundle::SharedPtr last_message_;
};

template<typename MessageType>
class MessageWaiter {
public:
    MessageWaiter(std::shared_ptr<rclcpp::Node> node, const std::string& topic)
        : node_(node), received_(false), count_(0) {
        subscription_ = node->create_subscription<MessageType>(
            topic, 10,
            [this](typename MessageType::SharedPtr msg) {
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
    typename MessageType::SharedPtr lastMessage() const { return last_message_; }

private:
    std::shared_ptr<rclcpp::Node> node_;
    bool received_;
    int count_;
    typename rclcpp::Subscription<MessageType>::SharedPtr subscription_;
    typename MessageType::SharedPtr last_message_;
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

inline rclcpp::Duration durationFromMs(int64_t ms) {
    return rclcpp::Duration::from_nanoseconds(ms * 1000000);
}

}

#endif

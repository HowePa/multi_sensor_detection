#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <string>
#include <vector>
#include <fstream>
#include <memory>
#include <rclcpp/rclcpp.hpp>

namespace test_utils {

inline bool deviceExists(int device_id) {
    std::string device_path = "/dev/video" + std::to_string(device_id);
    std::ifstream device_file(device_path);
    return device_file.good();
}

inline std::vector<int> listVideoDevices() {
    std::vector<int> devices;
    for (int i = 0; i < 10; ++i) {
        if (deviceExists(i)) {
            devices.push_back(i);
        }
    }
    return devices;
}

inline bool fileExists(const std::string& path) {
    std::ifstream file(path);
    return file.good();
}

template<typename MessageType>
class TopicWaiter {
public:
    TopicWaiter(std::shared_ptr<rclcpp::Node> node, const std::string& topic)
        : received_(false), count_(0) {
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
            rclcpp::spin_some(subscription_->get_node_base_interface());
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return received_;
    }
    
    bool received() const { return received_; }
    int count() const { return count_; }
    typename MessageType::SharedPtr lastMessage() const { return last_message_; }

private:
    bool received_;
    int count_;
    typename rclcpp::Subscription<MessageType>::SharedPtr subscription_;
    typename MessageType::SharedPtr last_message_;
};

inline std::string getTestVideoPath() {
    return "/home/howepa/multi_sensor_detection/test/vedios/1.mp4";
}

}

#endif // TEST_UTILS_H

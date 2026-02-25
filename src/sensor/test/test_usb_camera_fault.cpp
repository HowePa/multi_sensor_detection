#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include "sensor/UsbCamera.h"
#include "test_utils.h"
#include <chrono>
#include <thread>

class UsbCameraFaultTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        node_ = std::make_shared<rclcpp::Node>("test_usb_camera_fault_" + std::to_string(std::rand()));
    }
    
    void TearDown() override {
        node_.reset();
    }
    
    std::shared_ptr<rclcpp::Node> node_;
};

TEST_F(UsbCameraFaultTest, MaxReconnectTest) {
    int device_id = 99;
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    camera->setMaxReconnectAttempts(3);
    camera->setReconnectInterval(100);
    
    EXPECT_EQ(camera->getMaxReconnectAttempts(), 3);
    
    EXPECT_FALSE(camera->initialize());
    EXPECT_FALSE(camera->isConnected());
    
    camera->start();
    
    int wait_count = 0;
    while (camera->getReconnectCount() < 3 && wait_count < 50) {
        rclcpp::spin_some(node_);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        wait_count++;
    }
    
    EXPECT_GE(camera->getReconnectCount(), 3);
}

TEST_F(UsbCameraFaultTest, ManualReconnectTest) {
    int device_id = 0;
    
    if (!test_utils::deviceExists(device_id)) {
        GTEST_SKIP() << "USB camera device /dev/video" << device_id << " not found";
    }
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    
    ASSERT_TRUE(camera->initialize());
    EXPECT_TRUE(camera->isConnected());
    
    camera->stop();
    
    EXPECT_TRUE(camera->reconnect());
    EXPECT_TRUE(camera->isConnected());
    
    camera->stop();
}

TEST_F(UsbCameraFaultTest, StatusCallbackTest) {
    int device_id = 0;
    
    if (!test_utils::deviceExists(device_id)) {
        GTEST_SKIP() << "USB camera device /dev/video" << device_id << " not found";
    }
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    
    std::vector<BaseSensor::ConnectionStatus> status_changes;
    std::vector<std::string> status_messages;
    
    camera->setStatusCallback([&status_changes, &status_messages](
        BaseSensor::ConnectionStatus status, const std::string& msg) {
        status_changes.push_back(status);
        status_messages.push_back(msg);
    });
    
    camera->initialize();
    
    EXPECT_FALSE(status_changes.empty());
    EXPECT_EQ(status_changes.back(), BaseSensor::ConnectionStatus::CONNECTED);
    
    camera->stop();
}

TEST_F(UsbCameraFaultTest, DeviceIdChangeTest) {
    auto camera = std::make_shared<UsbCamera>(0);
    
    EXPECT_EQ(camera->getDeviceId(), 0);
    
    camera->setDeviceId(1);
    EXPECT_EQ(camera->getDeviceId(), 1);
    
    camera->setDeviceId(0);
    EXPECT_EQ(camera->getDeviceId(), 0);
}

TEST_F(UsbCameraFaultTest, ErrorHandlingTest) {
    int device_id = 99;
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    
    camera->initialize();
    
    EXPECT_FALSE(camera->getLastError().empty());
    
    camera->clearLastError();
    EXPECT_TRUE(camera->getLastError().empty());
}

TEST_F(UsbCameraFaultTest, ConsecutiveFailureConfigTest) {
    auto camera = std::make_shared<UsbCamera>(0);
    
    camera->setMaxConsecutiveFailures(5);
    EXPECT_EQ(camera->getMaxConsecutiveFailures(), 5);
    
    EXPECT_EQ(camera->getConsecutiveFailures(), 0);
    camera->resetConsecutiveFailures();
    EXPECT_EQ(camera->getConsecutiveFailures(), 0);
}

#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include "sensor/UsbCamera.h"
#include "test_utils.h"

class UsbCameraTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        node_ = std::make_shared<rclcpp::Node>("test_usb_camera_" + std::to_string(std::rand()));
    }
    
    void TearDown() override {
        node_.reset();
    }
    
    std::shared_ptr<rclcpp::Node> node_;
};

TEST_F(UsbCameraTest, DeviceConnectionTest) {
    int device_id = 0;
    
    if (!test_utils::deviceExists(device_id)) {
        GTEST_SKIP() << "USB camera device /dev/video" << device_id << " not found";
    }
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    
    EXPECT_TRUE(camera->initialize()) << "Failed to initialize USB camera";
    EXPECT_TRUE(camera->isConnected()) << "Camera not connected after initialization";
    
    camera->stop();
}

TEST_F(UsbCameraTest, ImageCaptureTest) {
    int device_id = 0;
    
    if (!test_utils::deviceExists(device_id)) {
        GTEST_SKIP() << "USB camera device /dev/video" << device_id << " not found";
    }
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    
    ASSERT_TRUE(camera->initialize());
    ASSERT_TRUE(camera->start());
    
    int capture_attempts = 0;
    bool capture_success = false;
    
    while (capture_attempts < 10 && !capture_success) {
        capture_success = camera->capture();
        capture_attempts++;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    EXPECT_TRUE(capture_success) << "Failed to capture image after " << capture_attempts << " attempts";
    
    if (capture_success) {
        unsigned char* data = nullptr;
        int width = 0, height = 0;
        EXPECT_TRUE(camera->getImageData(data, width, height));
        EXPECT_NE(data, nullptr);
        EXPECT_GT(width, 0);
        EXPECT_GT(height, 0);
    }
    
    camera->stop();
}

TEST_F(UsbCameraTest, DeviceUnavailableTest) {
    int device_id = 99;
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    
    EXPECT_FALSE(camera->initialize()) << "Should fail for non-existent device";
    EXPECT_FALSE(camera->isConnected());
}

TEST_F(UsbCameraTest, ResolutionTest) {
    int device_id = 0;
    
    if (!test_utils::deviceExists(device_id)) {
        GTEST_SKIP() << "USB camera device /dev/video" << device_id << " not found";
    }
    
    auto camera = std::make_shared<UsbCamera>(device_id);
    camera->setNodeHandle(node_);
    
    ASSERT_TRUE(camera->initialize());
    
    EXPECT_TRUE(camera->setResolution(640, 480));
    
    camera->stop();
}

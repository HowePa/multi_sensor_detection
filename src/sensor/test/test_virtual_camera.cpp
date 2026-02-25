#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include "sensor/VirtualCamera.h"
#include "test_utils.h"

class VirtualCameraTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        node_ = std::make_shared<rclcpp::Node>("test_virtual_camera_" + std::to_string(std::rand()));
    }
    
    void TearDown() override {
        node_.reset();
    }
    
    std::shared_ptr<rclcpp::Node> node_;
};

TEST_F(VirtualCameraTest, ResolutionTest) {
    auto camera = std::make_shared<VirtualCamera>("test_camera");
    camera->setNodeHandle(node_);
    
    EXPECT_TRUE(camera->setResolution(1280, 720));
    EXPECT_EQ(camera->getWidth(), 1280);
    EXPECT_EQ(camera->getHeight(), 720);
    
    EXPECT_TRUE(camera->setResolution(640, 480));
    EXPECT_EQ(camera->getWidth(), 640);
    EXPECT_EQ(camera->getHeight(), 480);
    
    EXPECT_FALSE(camera->setResolution(0, 480));
    EXPECT_FALSE(camera->setResolution(640, -1));
}

TEST_F(VirtualCameraTest, ConnectionStatusTest) {
    auto camera = std::make_shared<VirtualCamera>("test_camera");
    camera->setNodeHandle(node_);
    
    EXPECT_EQ(camera->getConnectionStatus(), BaseSensor::ConnectionStatus::DISCONNECTED);
    
    camera->initialize();
    EXPECT_EQ(camera->getConnectionStatus(), BaseSensor::ConnectionStatus::CONNECTED);
    EXPECT_TRUE(camera->isConnected());
}

TEST_F(VirtualCameraTest, NoVideoFileTest) {
    auto camera = std::make_shared<VirtualCamera>("test_camera", "");
    camera->setNodeHandle(node_);
    
    ASSERT_TRUE(camera->initialize());
    ASSERT_TRUE(camera->start());
    
    EXPECT_TRUE(camera->capture());
    
    unsigned char* data = nullptr;
    int width = 0, height = 0;
    EXPECT_TRUE(camera->getImageData(data, width, height));
    EXPECT_NE(data, nullptr);
    EXPECT_GT(width, 0);
    EXPECT_GT(height, 0);
    
    camera->stop();
}

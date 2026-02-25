#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include "sensor/VirtualLidar.h"
#include "test_utils.h"

class VirtualLidarTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        node_ = std::make_shared<rclcpp::Node>("test_virtual_lidar_" + std::to_string(std::rand()));
    }
    
    void TearDown() override {
        node_.reset();
    }
    
    std::shared_ptr<rclcpp::Node> node_;
};

TEST_F(VirtualLidarTest, PointCloudDataTest) {
    auto lidar = std::make_shared<VirtualLidar>();
    lidar->setNodeHandle(node_);
    
    ASSERT_TRUE(lidar->initialize());
    ASSERT_TRUE(lidar->start());
    
    float* points = nullptr;
    int count = 0;
    
    EXPECT_TRUE(lidar->getPointCloud(points, count));
    EXPECT_NE(points, nullptr);
    EXPECT_EQ(count, 360);
    
    int valid_points = 0;
    for (int i = 0; i < count; ++i) {
        float x = points[i * 3];
        float y = points[i * 3 + 1];
        float z = points[i * 3 + 2];
        
        if (std::isfinite(x) && std::isfinite(y) && std::isfinite(z)) {
            valid_points++;
        }
    }
    
    EXPECT_EQ(valid_points, count);
    
    lidar->stop();
}

TEST_F(VirtualLidarTest, ReconnectTest) {
    auto lidar = std::make_shared<VirtualLidar>();
    lidar->setNodeHandle(node_);
    
    ASSERT_TRUE(lidar->initialize());
    EXPECT_TRUE(lidar->isConnected());
    
    EXPECT_TRUE(lidar->reconnect());
    EXPECT_TRUE(lidar->isConnected());
}

TEST_F(VirtualLidarTest, ConnectionStatusTest) {
    auto lidar = std::make_shared<VirtualLidar>();
    lidar->setNodeHandle(node_);
    
    EXPECT_EQ(lidar->getConnectionStatus(), BaseSensor::ConnectionStatus::DISCONNECTED);
    
    lidar->initialize();
    EXPECT_EQ(lidar->getConnectionStatus(), BaseSensor::ConnectionStatus::CONNECTED);
    EXPECT_TRUE(lidar->isConnected());
}

TEST_F(VirtualLidarTest, MaxRangeTest) {
    auto lidar = std::make_shared<VirtualLidar>();
    lidar->setNodeHandle(node_);
    
    EXPECT_FLOAT_EQ(lidar->getMaxRange(), 100.0f);
    EXPECT_FLOAT_EQ(lidar->getMaxRangeValue(), 100.0f);
    
    lidar->setMaxRange(200.0f);
    EXPECT_FLOAT_EQ(lidar->getMaxRangeValue(), 200.0f);
}

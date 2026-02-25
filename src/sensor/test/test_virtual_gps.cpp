#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include "sensor/VirtualGPS.h"
#include "test_utils.h"

class VirtualGPSTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        node_ = std::make_shared<rclcpp::Node>("test_virtual_gps_" + std::to_string(std::rand()));
    }
    
    void TearDown() override {
        node_.reset();
    }
    
    std::shared_ptr<rclcpp::Node> node_;
};

TEST_F(VirtualGPSTest, PositionDataTest) {
    auto gps = std::make_shared<VirtualGPS>();
    gps->setNodeHandle(node_);
    
    ASSERT_TRUE(gps->initialize());
    ASSERT_TRUE(gps->start());
    
    double lat, lon, alt;
    EXPECT_TRUE(gps->getPosition(lat, lon, alt));
    
    EXPECT_NEAR(lat, 39.9042, 0.1);
    EXPECT_NEAR(lon, 116.4074, 0.1);
    EXPECT_NEAR(alt, 50.0, 1.0);
    
    double speed, heading;
    EXPECT_TRUE(gps->getVelocity(speed, heading));
    
    EXPECT_NEAR(speed, 10.0, 0.1);
    EXPECT_NEAR(heading, 90.0, 0.1);
    
    gps->stop();
}

TEST_F(VirtualGPSTest, ReconnectTest) {
    auto gps = std::make_shared<VirtualGPS>();
    gps->setNodeHandle(node_);
    
    ASSERT_TRUE(gps->initialize());
    EXPECT_TRUE(gps->isConnected());
    
    EXPECT_TRUE(gps->reconnect());
    EXPECT_TRUE(gps->isConnected());
}

TEST_F(VirtualGPSTest, ConnectionStatusTest) {
    auto gps = std::make_shared<VirtualGPS>();
    gps->setNodeHandle(node_);
    
    EXPECT_EQ(gps->getConnectionStatus(), BaseSensor::ConnectionStatus::DISCONNECTED);
    
    gps->initialize();
    EXPECT_EQ(gps->getConnectionStatus(), BaseSensor::ConnectionStatus::CONNECTED);
    EXPECT_TRUE(gps->isConnected());
}

TEST_F(VirtualGPSTest, PositionValidationTest) {
    auto gps = std::make_shared<VirtualGPS>();
    gps->setNodeHandle(node_);
    
    EXPECT_TRUE(gps->validatePosition(39.9042, 116.4074, 50.0));
    EXPECT_TRUE(gps->validatePosition(0.0, 0.0, 0.0));
    EXPECT_TRUE(gps->validatePosition(-90.0, -180.0, -100.0));
    EXPECT_TRUE(gps->validatePosition(90.0, 180.0, 10000.0));
    
    EXPECT_FALSE(gps->validatePosition(91.0, 0.0, 0.0));
    EXPECT_FALSE(gps->validatePosition(-91.0, 0.0, 0.0));
    EXPECT_FALSE(gps->validatePosition(0.0, 181.0, 0.0));
    EXPECT_FALSE(gps->validatePosition(0.0, -181.0, 0.0));
    EXPECT_FALSE(gps->validatePosition(0.0, 0.0, -1001.0));
    EXPECT_FALSE(gps->validatePosition(0.0, 0.0, 10001.0));
}

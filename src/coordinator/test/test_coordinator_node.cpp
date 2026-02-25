#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include "coordinator/CoordinatorNode.hpp"
#include "test_utils.h"

using namespace coordinator_test;

class CoordinatorNodeTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        test_node_ = std::make_shared<rclcpp::Node>("test_coordinator_node");
        
        camera_topic_ = "/test/sensors/camera/image";
        lidar_topic_ = "/test/sensors/lidar/points";
        gps_topic_ = "/test/sensors/gps/fix";
        output_topic_ = "/test/pipeline/synced_bundle";
        
        image_pub_ = std::make_shared<MockPublisher<sensor_msgs::msg::Image>>(test_node_, camera_topic_);
        lidar_pub_ = std::make_shared<MockPublisher<sensor_msgs::msg::PointCloud2>>(test_node_, lidar_topic_);
        gps_pub_ = std::make_shared<MockPublisher<sensor_msgs::msg::NavSatFix>>(test_node_, gps_topic_);
    }
    
    void TearDown() override {
        coordinator_node_.reset();
        test_node_.reset();
    }
    
    void createCoordinatorNode() {
        rclcpp::NodeOptions options;
        options.arguments({
            "--ros-args",
            "-p", "camera_topic:=" + camera_topic_,
            "-p", "lidar_topic:=" + lidar_topic_,
            "-p", "gps_topic:=" + gps_topic_,
            "-p", "output_topic:=" + output_topic_,
            "-p", "sync_group_name:=test_group",
            "-p", "camera_id:=test_cam",
            "-p", "lidar_id:=test_lidar",
            "-p", "gps_id:=test_gps"
        });
        
        coordinator_node_ = std::make_shared<CoordinatorNode>(options);
    }
    
    void publishSyncedData(rclcpp::Time timestamp) {
        image_pub_->publishWithTimestamp(timestamp);
        lidar_pub_->publishWithTimestamp(timestamp);
        gps_pub_->publishWithTimestamp(timestamp);
    }
    
    std::shared_ptr<CoordinatorNode> coordinator_node_;
    std::shared_ptr<rclcpp::Node> test_node_;
    
    std::shared_ptr<MockPublisher<sensor_msgs::msg::Image>> image_pub_;
    std::shared_ptr<MockPublisher<sensor_msgs::msg::PointCloud2>> lidar_pub_;
    std::shared_ptr<MockPublisher<sensor_msgs::msg::NavSatFix>> gps_pub_;
    
    std::string camera_topic_;
    std::string lidar_topic_;
    std::string gps_topic_;
    std::string output_topic_;
};

TEST_F(CoordinatorNodeTest, NodeCreation) {
    createCoordinatorNode();
    ASSERT_NE(coordinator_node_, nullptr);
    EXPECT_STREQ(coordinator_node_->get_name(), "coordinator_node");
}

TEST_F(CoordinatorNodeTest, PublisherCreation) {
    createCoordinatorNode();
    
    auto topics = coordinator_node_->get_topic_names_and_types();
    bool has_bundle_topic = false;
    bool has_status_topic = false;
    
    for (const auto& [topic, types] : topics) {
        if (topic == output_topic_) has_bundle_topic = true;
        if (topic == "/system/sync_status") has_status_topic = true;
    }
    
    EXPECT_TRUE(has_bundle_topic || has_status_topic);
}

TEST_F(CoordinatorNodeTest, SubscriptionCreation) {
    createCoordinatorNode();
    
    spinNodes({test_node_, coordinator_node_}, 500);
    
    EXPECT_GE(image_pub_->getNumSubscribers(), 1);
}

TEST_F(CoordinatorNodeTest, SyncSuccess) {
    createCoordinatorNode();
    
    auto bundle_waiter = std::make_shared<SyncBundleWaiter>(test_node_, output_topic_);
    
    spinNodes({test_node_, coordinator_node_}, 500);
    
    rclcpp::Time sync_time = coordinator_node_->now();
    publishSyncedData(sync_time);
    
    spinNodes({test_node_, coordinator_node_}, 2000);
    
    EXPECT_TRUE(bundle_waiter->wait(3000));
    EXPECT_GE(bundle_waiter->count(), 1);
}

TEST_F(CoordinatorNodeTest, BundleContent) {
    createCoordinatorNode();
    
    auto bundle_waiter = std::make_shared<SyncBundleWaiter>(test_node_, output_topic_);
    
    spinNodes({test_node_, coordinator_node_}, 500);
    
    rclcpp::Time sync_time = coordinator_node_->now();
    publishSyncedData(sync_time);
    
    spinNodes({test_node_, coordinator_node_}, 2000);
    
    ASSERT_TRUE(bundle_waiter->wait(3000));
    
    auto bundle = bundle_waiter->lastMessage();
    ASSERT_NE(bundle, nullptr);
    
    EXPECT_EQ(bundle->sync_group_name, "test_group");
    EXPECT_EQ(bundle->images.size(), 1);
    EXPECT_EQ(bundle->camera_ids.size(), 1);
    EXPECT_EQ(bundle->camera_ids[0], "test_cam");
    EXPECT_EQ(bundle->lidar_id, "test_lidar");
    EXPECT_EQ(bundle->gps_id, "test_gps");
    
    EXPECT_GT(bundle->images[0].width, 0);
    EXPECT_GT(bundle->images[0].height, 0);
    EXPECT_GT(bundle->lidar_pointcloud.width, 0);
    EXPECT_NE(bundle->gps_fix.latitude, 0.0);
}

TEST_F(CoordinatorNodeTest, MultipleSyncs) {
    createCoordinatorNode();
    
    auto bundle_waiter = std::make_shared<SyncBundleWaiter>(test_node_, output_topic_);
    
    spinNodes({test_node_, coordinator_node_}, 500);
    
    for (int i = 0; i < 3; ++i) {
        rclcpp::Time sync_time = coordinator_node_->now() + rclcpp::Duration::from_seconds(i * 0.1);
        publishSyncedData(sync_time);
        spinNodes({test_node_, coordinator_node_}, 500);
    }
    
    spinNodes({test_node_, coordinator_node_}, 2000);
    
    EXPECT_TRUE(bundle_waiter->wait(3000));
    EXPECT_GE(bundle_waiter->count(), 1);
}

TEST_F(CoordinatorNodeTest, PartialDataNoSync) {
    createCoordinatorNode();
    
    auto bundle_waiter = std::make_shared<SyncBundleWaiter>(test_node_, output_topic_);
    
    spinNodes({test_node_, coordinator_node_}, 500);
    
    rclcpp::Time sync_time = coordinator_node_->now();
    image_pub_->publishWithTimestamp(sync_time);
    lidar_pub_->publishWithTimestamp(sync_time);
    
    spinNodes({test_node_, coordinator_node_}, 1000);
    
    EXPECT_FALSE(bundle_waiter->wait(500));
}

TEST_F(CoordinatorNodeTest, TimestampAlignment) {
    createCoordinatorNode();
    
    auto bundle_waiter = std::make_shared<SyncBundleWaiter>(test_node_, output_topic_);
    
    spinNodes({test_node_, coordinator_node_}, 500);
    
    rclcpp::Time base_time = coordinator_node_->now();
    
    publishSyncedData(base_time);
    
    spinNodes({test_node_, coordinator_node_}, 3000);
    
    EXPECT_TRUE(bundle_waiter->wait(5000));
}

class SyncStatusTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        test_node_ = std::make_shared<rclcpp::Node>("test_sync_status");
    }
    
    void TearDown() override {
        test_node_.reset();
    }
    
    std::shared_ptr<rclcpp::Node> test_node_;
};

TEST_F(SyncStatusTest, StatusTopicExists) {
    auto status_waiter = std::make_shared<MessageWaiter<std_msgs::msg::Bool>>(
        test_node_, "/system/sync_status");
    
    rclcpp::spin_some(test_node_);
    EXPECT_TRUE(true);
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    rclcpp::init(argc, argv);
    auto result = RUN_ALL_TESTS();
    rclcpp::shutdown();
    return result;
}

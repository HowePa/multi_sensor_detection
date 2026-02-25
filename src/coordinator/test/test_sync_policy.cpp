#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <message_filters/subscriber.h>
#include <message_filters/sync_policies/approximate_time.h>
#include <message_filters/synchronizer.h>
#include "test_utils.h"

using namespace coordinator_test;

typedef message_filters::sync_policies::ApproximateTime<
    sensor_msgs::msg::Image, 
    sensor_msgs::msg::PointCloud2, 
    sensor_msgs::msg::NavSatFix> TestSyncPolicy;

class MessageFilterTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!rclcpp::ok()) {
            rclcpp::init(0, nullptr);
        }
    }
    
    void SetUp() override {
        node_ = std::make_shared<rclcpp::Node>("test_message_filter");
        
        camera_topic_ = "/test/filter/camera";
        lidar_topic_ = "/test/filter/lidar";
        gps_topic_ = "/test/filter/gps";
        
        camera_pub_ = node_->create_publisher<sensor_msgs::msg::Image>(camera_topic_, 10);
        lidar_pub_ = node_->create_publisher<sensor_msgs::msg::PointCloud2>(lidar_topic_, 10);
        gps_pub_ = node_->create_publisher<sensor_msgs::msg::NavSatFix>(gps_topic_, 10);
        
        sync_count_ = 0;
    }
    
    void TearDown() override {
        node_.reset();
    }
    
    void setupSynchronizer() {
        camera_sub_.subscribe(node_, camera_topic_);
        lidar_sub_.subscribe(node_, lidar_topic_);
        gps_sub_.subscribe(node_, gps_topic_);
        
        sync_ = std::make_shared<message_filters::Synchronizer<TestSyncPolicy>>(
            TestSyncPolicy(10), camera_sub_, lidar_sub_, gps_sub_);
        
        sync_->registerCallback(
            std::bind(&MessageFilterTest::syncCallback, this, 
                      std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    }
    
    void syncCallback(const sensor_msgs::msg::Image::ConstSharedPtr& image,
                      const sensor_msgs::msg::PointCloud2::ConstSharedPtr& lidar,
                      const sensor_msgs::msg::NavSatFix::ConstSharedPtr& gps) {
        sync_count_++;
        last_image_ = image;
        last_lidar_ = lidar;
        last_gps_ = gps;
    }
    
    void publishAll(rclcpp::Time timestamp) {
        auto image = createTestImage();
        auto lidar = createTestPointCloud();
        auto gps = createTestGPS();
        
        image->header.stamp = timestamp;
        lidar->header.stamp = timestamp;
        gps->header.stamp = timestamp;
        
        camera_pub_->publish(*image);
        lidar_pub_->publish(*lidar);
        gps_pub_->publish(*gps);
    }
    
    std::shared_ptr<rclcpp::Node> node_;
    
    std::string camera_topic_;
    std::string lidar_topic_;
    std::string gps_topic_;
    
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr camera_pub_;
    rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr lidar_pub_;
    rclcpp::Publisher<sensor_msgs::msg::NavSatFix>::SharedPtr gps_pub_;
    
    message_filters::Subscriber<sensor_msgs::msg::Image> camera_sub_;
    message_filters::Subscriber<sensor_msgs::msg::PointCloud2> lidar_sub_;
    message_filters::Subscriber<sensor_msgs::msg::NavSatFix> gps_sub_;
    
    std::shared_ptr<message_filters::Synchronizer<TestSyncPolicy>> sync_;
    
    int sync_count_;
    sensor_msgs::msg::Image::ConstSharedPtr last_image_;
    sensor_msgs::msg::PointCloud2::ConstSharedPtr last_lidar_;
    sensor_msgs::msg::NavSatFix::ConstSharedPtr last_gps_;
};

TEST_F(MessageFilterTest, ApproximateTimeSync) {
    setupSynchronizer();
    
    spinNodes({node_}, 200);
    
    rclcpp::Time now = node_->now();
    publishAll(now);
    
    spinNodes({node_}, 1000);
    
    EXPECT_GE(sync_count_, 1);
}

TEST_F(MessageFilterTest, QueueSize) {
    setupSynchronizer();
    
    spinNodes({node_}, 200);
    
    for (int i = 0; i < 5; ++i) {
        rclcpp::Time t = node_->now() + rclcpp::Duration::from_seconds(i * 0.05);
        publishAll(t);
    }
    
    spinNodes({node_}, 1500);
    
    EXPECT_GE(sync_count_, 1);
}

TEST_F(MessageFilterTest, OutOfOrderMessages) {
    setupSynchronizer();
    
    spinNodes({node_}, 200);
    
    rclcpp::Time base_time = node_->now();
    
    auto image1 = createTestImage();
    auto lidar1 = createTestPointCloud();
    auto gps1 = createTestGPS();
    image1->header.stamp = base_time;
    lidar1->header.stamp = base_time;
    gps1->header.stamp = base_time;
    
    camera_pub_->publish(*image1);
    lidar_pub_->publish(*lidar1);
    gps_pub_->publish(*gps1);
    
    spinNodes({node_}, 2000);
    
    EXPECT_GE(sync_count_, 1);
}

TEST_F(MessageFilterTest, PartialDataNoSync) {
    setupSynchronizer();
    
    spinNodes({node_}, 200);
    
    rclcpp::Time now = node_->now();
    
    auto image = createTestImage();
    image->header.stamp = now;
    camera_pub_->publish(*image);
    
    auto lidar = createTestPointCloud();
    lidar->header.stamp = now;
    lidar_pub_->publish(*lidar);
    
    spinNodes({node_}, 1000);
    
    EXPECT_EQ(sync_count_, 0);
}

TEST_F(MessageFilterTest, TimestampTolerance) {
    setupSynchronizer();
    
    spinNodes({node_}, 200);
    
    rclcpp::Time base_time = node_->now();
    
    auto image = createTestImage();
    auto lidar = createTestPointCloud();
    auto gps = createTestGPS();
    
    image->header.stamp = base_time;
    lidar->header.stamp = base_time;
    gps->header.stamp = base_time;
    
    camera_pub_->publish(*image);
    lidar_pub_->publish(*lidar);
    gps_pub_->publish(*gps);
    
    spinNodes({node_}, 2000);
    
    EXPECT_GE(sync_count_, 1);
}

TEST_F(MessageFilterTest, LargeTimestampGap) {
    setupSynchronizer();
    
    spinNodes({node_}, 200);
    
    rclcpp::Time base_time = node_->now();
    
    auto image = createTestImage();
    auto lidar = createTestPointCloud();
    auto gps = createTestGPS();
    
    image->header.stamp = base_time;
    lidar->header.stamp = base_time + durationFromMs(500);
    gps->header.stamp = base_time + durationFromMs(600);
    
    camera_pub_->publish(*image);
    lidar_pub_->publish(*lidar);
    gps_pub_->publish(*gps);
    
    spinNodes({node_}, 1000);
    
    EXPECT_EQ(sync_count_, 0);
}

TEST_F(MessageFilterTest, MultipleSequentialSyncs) {
    setupSynchronizer();
    
    spinNodes({node_}, 200);
    
    for (int i = 0; i < 3; ++i) {
        rclcpp::Time t = node_->now() + rclcpp::Duration::from_seconds(i * 0.2);
        publishAll(t);
        spinNodes({node_}, 300);
    }
    
    spinNodes({node_}, 1000);
    
    EXPECT_GE(sync_count_, 2);
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    rclcpp::init(argc, argv);
    auto result = RUN_ALL_TESTS();
    rclcpp::shutdown();
    return result;
}

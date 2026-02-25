#ifndef COORDINATOR_NODE_HPP
#define COORDINATOR_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <std_msgs/msg/bool.hpp>
#include <message/msg/synced_sensor_bundle.hpp>
#include <message_filters/subscriber.h>
#include <message_filters/sync_policies/approximate_time.h>
#include <message_filters/synchronizer.h>
#include <string>
#include <memory>
#include <vector>
#include <chrono>
#include <mutex>

using namespace std::chrono_literals;
using namespace message_filters;

typedef sync_policies::ApproximateTime<sensor_msgs::msg::Image, 
                                        sensor_msgs::msg::PointCloud2, 
                                        sensor_msgs::msg::NavSatFix> SyncPolicy;
typedef Synchronizer<SyncPolicy> Sync;

class CoordinatorNode : public rclcpp::Node
{
public:
    explicit CoordinatorNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions());
    ~CoordinatorNode() = default;

private:
    void sync_callback(const sensor_msgs::msg::Image::ConstSharedPtr& image_msg,
                       const sensor_msgs::msg::PointCloud2::ConstSharedPtr& lidar_msg,
                       const sensor_msgs::msg::NavSatFix::ConstSharedPtr& gps_msg);
    
    void publish_sync_status();
    
    void load_parameters();

    message_filters::Subscriber<sensor_msgs::msg::Image> camera_sub_;
    message_filters::Subscriber<sensor_msgs::msg::PointCloud2> lidar_sub_;
    message_filters::Subscriber<sensor_msgs::msg::NavSatFix> gps_sub_;
    
    std::shared_ptr<Sync> sync_;
    
    rclcpp::Publisher<message::msg::SyncedSensorBundle>::SharedPtr bundle_publisher_;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr sync_status_publisher_;
    
    rclcpp::TimerBase::SharedPtr status_timer_;
    
    std::string sync_group_name_;
    std::string master_sensor_;
    std::vector<std::string> sync_sensors_;
    int sync_window_ms_;
    double max_drop_rate_;
    
    std::string camera_topic_;
    std::string lidar_topic_;
    std::string gps_topic_;
    std::string output_topic_;
    
    std::string camera_id_;
    std::string lidar_id_;
    std::string gps_id_;
    
    int total_sync_attempts_;
    int successful_syncs_;
    bool is_syncing_;
    
    std::mutex stats_mutex_;
};

#endif

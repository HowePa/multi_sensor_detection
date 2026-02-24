#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <sensor_msgs/msg/nav_sat_fix.hpp>
#include <std_msgs/msg/bool.hpp>
#include <message_filters/subscriber.h>
#include <message_filters/sync_policies/approximate_time.h>
#include <message_filters/synchronizer.h>
#include <string>
#include <memory>
#include <vector>
#include <chrono>

using namespace std::chrono_literals;
using namespace message_filters;

// Define sync policy for camera, lidar, and GPS
typedef sync_policies::ApproximateTime<sensor_msgs::msg::Image, sensor_msgs::msg::LaserScan, sensor_msgs::msg::NavSatFix> MySyncPolicy;
typedef Synchronizer<MySyncPolicy> Sync;

class DataCoordinatorNode : public rclcpp::Node
{
private:
    // Subscribers
    message_filters::Subscriber<sensor_msgs::msg::Image> camera_sub_;
    message_filters::Subscriber<sensor_msgs::msg::LaserScan> lidar_sub_;
    message_filters::Subscriber<sensor_msgs::msg::NavSatFix> gps_sub_;
    // Synchronizer
    std::shared_ptr<Sync> sync_;
    // Publishers for individual sensor data
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr lidar_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::NavSatFix>::SharedPtr gps_publisher_;
    // Publisher for sync status
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr sync_status_publisher_;
    // Timer for publishing sync status
    rclcpp::TimerBase::SharedPtr status_timer_;
    // Parameters
    std::string sync_group_name_;
    std::string master_sensor_;
    std::vector<std::string> sync_sensors_;
    int sync_window_ms_;
    double max_drop_rate_;
    // Sync statistics
    int total_sync_attempts_;
    int successful_syncs_;
    bool is_syncing_;

public:
    DataCoordinatorNode() : Node("data_coordinator_node"), total_sync_attempts_(0), successful_syncs_(0), is_syncing_(true)
    {
        // Declare parameters
        declare_parameter("sync_group_name", "main_perception_group");
        declare_parameter("master_sensor", "cam_front");
        declare_parameter("sync_sensors", std::vector<std::string>({"cam_front", "lidar_main", "gps_primary"}));
        declare_parameter("sync_window_ms", 50);
        declare_parameter("max_drop_rate", 0.1);

        // Get parameters
        sync_group_name_ = get_parameter("sync_group_name").as_string();
        master_sensor_ = get_parameter("master_sensor").as_string();
        sync_sensors_ = get_parameter("sync_sensors").as_string_array();
        sync_window_ms_ = get_parameter("sync_window_ms").as_int();
        max_drop_rate_ = get_parameter("max_drop_rate").as_double();

        // Create publishers
        image_publisher_ = create_publisher<sensor_msgs::msg::Image>("/pipeline/synced/image", 10);
        lidar_publisher_ = create_publisher<sensor_msgs::msg::LaserScan>("/pipeline/synced/lidar", 10);
        gps_publisher_ = create_publisher<sensor_msgs::msg::NavSatFix>("/pipeline/synced/gps", 10);
        sync_status_publisher_ = create_publisher<std_msgs::msg::Bool>("/system/sync_status", 10);

        // Create subscribers
        std::string camera_topic = "/sensors/cam_front/image_raw";
        std::string lidar_topic = "/sensors/lidar_main/scan";
        std::string gps_topic = "/sensors/gps_primary/fix";

        camera_sub_.subscribe(this, camera_topic);
        lidar_sub_.subscribe(this, lidar_topic);
        gps_sub_.subscribe(this, gps_topic);

        // Create synchronizer
        sync_ = std::make_shared<Sync>(MySyncPolicy(10), camera_sub_, lidar_sub_, gps_sub_);
        sync_->registerCallback(std::bind(&DataCoordinatorNode::sync_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

        // Create status timer
        status_timer_ = create_wall_timer(1s, std::bind(&DataCoordinatorNode::publish_sync_status, this));

        RCLCPP_INFO(get_logger(), "Data coordinator node initialized for sync group: %s", sync_group_name_.c_str());
    }

    void sync_callback(const sensor_msgs::msg::Image::ConstSharedPtr& image_msg, 
                      const sensor_msgs::msg::LaserScan::ConstSharedPtr& lidar_msg, 
                      const sensor_msgs::msg::NavSatFix::ConstSharedPtr& gps_msg)
    {
        total_sync_attempts_++;

        // Publish synced data individually
        image_publisher_->publish(*image_msg);
        lidar_publisher_->publish(*lidar_msg);
        gps_publisher_->publish(*gps_msg);
        successful_syncs_++;

        RCLCPP_DEBUG(get_logger(), "Published synced data for group: %s", sync_group_name_.c_str());
    }

    void publish_sync_status()
    {
        auto status_msg = std_msgs::msg::Bool();

        // Calculate sync success rate
        if (total_sync_attempts_ > 0) {
            double success_rate = static_cast<double>(successful_syncs_) / total_sync_attempts_;
            double drop_rate = 1.0 - success_rate;

            is_syncing_ = (drop_rate <= max_drop_rate_);
            status_msg.data = is_syncing_;

            RCLCPP_INFO(get_logger(), "Sync status for group %s: success_rate=%.2f, drop_rate=%.2f, is_syncing=%s", 
                       sync_group_name_.c_str(), success_rate, drop_rate, is_syncing_ ? "true" : "false");

            // Reset statistics
            total_sync_attempts_ = 0;
            successful_syncs_ = 0;
        } else {
            status_msg.data = is_syncing_;
        }

        // Publish status
        sync_status_publisher_->publish(status_msg);
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<DataCoordinatorNode>());
    rclcpp::shutdown();
    return 0;
}

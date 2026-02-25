#include "coordinator/CoordinatorNode.hpp"
#include <rclcpp/rclcpp.hpp>

CoordinatorNode::CoordinatorNode(const rclcpp::NodeOptions& options) 
    : Node("coordinator_node", options), 
      total_sync_attempts_(0), 
      successful_syncs_(0), 
      is_syncing_(true)
{
    load_parameters();
    
    bundle_publisher_ = create_publisher<message::msg::SyncedSensorBundle>(output_topic_, 10);
    sync_status_publisher_ = create_publisher<std_msgs::msg::Bool>("/system/sync_status", 10);
    
    camera_sub_.subscribe(this, camera_topic_);
    lidar_sub_.subscribe(this, lidar_topic_);
    gps_sub_.subscribe(this, gps_topic_);
    
    sync_ = std::make_shared<Sync>(SyncPolicy(10), camera_sub_, lidar_sub_, gps_sub_);
    sync_->registerCallback(std::bind(&CoordinatorNode::sync_callback, this, 
                                       std::placeholders::_1, 
                                       std::placeholders::_2, 
                                       std::placeholders::_3));
    
    status_timer_ = create_wall_timer(1s, std::bind(&CoordinatorNode::publish_sync_status, this));
    
    RCLCPP_INFO(get_logger(), "CoordinatorNode initialized for sync group: %s", sync_group_name_.c_str());
    RCLCPP_INFO(get_logger(), "Subscribing to: camera=%s, lidar=%s, gps=%s", 
                camera_topic_.c_str(), lidar_topic_.c_str(), gps_topic_.c_str());
    RCLCPP_INFO(get_logger(), "Publishing synced bundle to: %s", output_topic_.c_str());
}

void CoordinatorNode::load_parameters()
{
    declare_parameter("sync_group_name", "main_perception_group");
    declare_parameter("master_sensor", "cam_front");
    declare_parameter("sync_sensors", std::vector<std::string>({"cam_front", "lidar_main", "gps_primary"}));
    declare_parameter("sync_window_ms", 50);
    declare_parameter("max_drop_rate", 0.1);
    
    declare_parameter("camera_topic", "/sensors/cam_front/image_raw");
    declare_parameter("lidar_topic", "/sensors/lidar_main/points");
    declare_parameter("gps_topic", "/sensors/gps_primary/fix");
    declare_parameter("output_topic", "/pipeline/main_perception_group/synced_bundle");
    
    declare_parameter("camera_id", "cam_front");
    declare_parameter("lidar_id", "lidar_main");
    declare_parameter("gps_id", "gps_primary");
    
    sync_group_name_ = get_parameter("sync_group_name").as_string();
    master_sensor_ = get_parameter("master_sensor").as_string();
    sync_sensors_ = get_parameter("sync_sensors").as_string_array();
    sync_window_ms_ = get_parameter("sync_window_ms").as_int();
    max_drop_rate_ = get_parameter("max_drop_rate").as_double();
    
    camera_topic_ = get_parameter("camera_topic").as_string();
    lidar_topic_ = get_parameter("lidar_topic").as_string();
    gps_topic_ = get_parameter("gps_topic").as_string();
    output_topic_ = get_parameter("output_topic").as_string();
    
    camera_id_ = get_parameter("camera_id").as_string();
    lidar_id_ = get_parameter("lidar_id").as_string();
    gps_id_ = get_parameter("gps_id").as_string();
}

void CoordinatorNode::sync_callback(const sensor_msgs::msg::Image::ConstSharedPtr& image_msg,
                                     const sensor_msgs::msg::PointCloud2::ConstSharedPtr& lidar_msg,
                                     const sensor_msgs::msg::NavSatFix::ConstSharedPtr& gps_msg)
{
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        total_sync_attempts_++;
    }
    
    auto bundle = message::msg::SyncedSensorBundle();
    bundle.header = image_msg->header;
    bundle.sync_group_name = sync_group_name_;
    
    bundle.images.push_back(*image_msg);
    bundle.camera_ids.push_back(camera_id_);
    
    bundle.lidar_pointcloud = *lidar_msg;
    bundle.lidar_id = lidar_id_;
    
    bundle.gps_fix = *gps_msg;
    bundle.gps_id = gps_id_;
    
    bundle_publisher_->publish(bundle);
    
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        successful_syncs_++;
    }
    
    RCLCPP_DEBUG(get_logger(), "Published synced bundle for group: %s", sync_group_name_.c_str());
}

void CoordinatorNode::publish_sync_status()
{
    auto status_msg = std_msgs::msg::Bool();
    
    std::lock_guard<std::mutex> lock(stats_mutex_);
    
    if (total_sync_attempts_ > 0) {
        double success_rate = static_cast<double>(successful_syncs_) / total_sync_attempts_;
        double drop_rate = 1.0 - success_rate;
        
        is_syncing_ = (drop_rate <= max_drop_rate_);
        status_msg.data = is_syncing_;
        
        RCLCPP_INFO(get_logger(), 
                    "Sync status for group %s: success_rate=%.2f, drop_rate=%.2f, is_syncing=%s", 
                    sync_group_name_.c_str(), success_rate, drop_rate, 
                    is_syncing_ ? "true" : "false");
        
        total_sync_attempts_ = 0;
        successful_syncs_ = 0;
    } else {
        status_msg.data = is_syncing_;
    }
    
    sync_status_publisher_->publish(status_msg);
}

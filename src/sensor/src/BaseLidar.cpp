#include "sensor/BaseLidar.h"
#include <cmath>

BaseLidar::BaseLidar() : BaseSensor() {
    sensor_type_ = "LiDAR";
}

BaseLidar::~BaseLidar() {
}

const char* BaseLidar::getType() const {
    return "LiDAR";
}

void BaseLidar::setMaxRange(float range) {
    max_range_ = range;
}

float BaseLidar::getMaxRangeValue() const {
    return max_range_;
}

int BaseLidar::getPointCount() const {
    return point_count_;
}

void BaseLidar::createPublisher() {
    if (node_handle_ && !pointcloud_publisher_) {
        std::string topic = topic_name_.empty() ? "/sensors/lidar_main/points" : topic_name_;
        pointcloud_publisher_ = node_handle_->create_publisher<sensor_msgs::msg::PointCloud2>(topic, 10);
    }
}

bool BaseLidar::publishPointCloud() {
    if (!node_handle_ || !pointcloud_publisher_) {
        return false;
    }
    
    float* points = nullptr;
    int count = 0;
    if (!getPointCloud(points, count)) {
        onDataFailure("Failed to get point cloud data");
        return false;
    }
    
    if (!validatePointCloud(points, count)) {
        onDataFailure("Invalid point cloud data");
        return false;
    }
    
    onDataSuccess();
    
    sensor_msgs::msg::PointCloud2 msg;
    msg.header.stamp = node_handle_->now();
    msg.header.frame_id = frame_id_.empty() ? "lidar_link" : frame_id_;
    
    msg.height = 1;
    msg.width = count;
    
    msg.fields.resize(3);
    msg.fields[0].name = "x";
    msg.fields[0].offset = 0;
    msg.fields[0].datatype = sensor_msgs::msg::PointField::FLOAT32;
    msg.fields[0].count = 1;
    
    msg.fields[1].name = "y";
    msg.fields[1].offset = 4;
    msg.fields[1].datatype = sensor_msgs::msg::PointField::FLOAT32;
    msg.fields[1].count = 1;
    
    msg.fields[2].name = "z";
    msg.fields[2].offset = 8;
    msg.fields[2].datatype = sensor_msgs::msg::PointField::FLOAT32;
    msg.fields[2].count = 1;
    
    msg.point_step = 12;
    msg.row_step = msg.point_step * count;
    msg.is_bigendian = false;
    msg.is_dense = true;
    
    msg.data.resize(msg.row_step);
    
    for (int i = 0; i < count; ++i) {
        float x = points[i * 3];
        float y = points[i * 3 + 1];
        float z = points[i * 3 + 2];
        
        memcpy(&msg.data[i * 12 + 0], &x, 4);
        memcpy(&msg.data[i * 12 + 4], &y, 4);
        memcpy(&msg.data[i * 12 + 8], &z, 4);
    }
    
    pointcloud_publisher_->publish(msg);
    return true;
}

bool BaseLidar::validatePointCloud(float* points, int count) {
    if (!points || count <= 0) {
        return false;
    }
    
    int valid_count = 0;
    for (int i = 0; i < count; ++i) {
        float x = points[i * 3];
        float y = points[i * 3 + 1];
        float z = points[i * 3 + 2];
        
        if (std::isfinite(x) && std::isfinite(y) && std::isfinite(z)) {
            float dist = std::sqrt(x*x + y*y + z*z);
            if (dist <= max_range_ && dist > 0) {
                valid_count++;
            }
        }
    }
    
    return valid_count > count / 4;
}

void BaseLidar::setMaxInvalidDataCount(int max) {
    max_invalid_data_count_ = max;
}

int BaseLidar::getMaxInvalidDataCount() const {
    return max_invalid_data_count_;
}

int BaseLidar::getInvalidDataCount() const {
    return invalid_data_count_;
}

void BaseLidar::resetInvalidDataCount() {
    invalid_data_count_ = 0;
}

void BaseLidar::checkConnectionHealth() {
    if (invalid_data_count_ >= max_invalid_data_count_) {
        if (isConnected()) {
            setConnectionStatus(ConnectionStatus::DISCONNECTED,
                "Device disconnected after " + std::to_string(invalid_data_count_) + " invalid data readings");
            startReconnectTimer();
        }
    }
}

void BaseLidar::onDataSuccess() {
    invalid_data_count_ = 0;
    if (!isConnected()) {
        setConnectionStatus(ConnectionStatus::CONNECTED, "Device reconnected");
        stopReconnectTimer();
    }
}

void BaseLidar::onDataFailure(const std::string& reason) {
    invalid_data_count_++;
    setConnectionStatus(ConnectionStatus::DISCONNECTED, reason);
    checkConnectionHealth();
}

#include "sensor/BaseGPS.h"
#include <cmath>

BaseGPS::BaseGPS() : BaseSensor() {
    sensor_type_ = "GPS";
}

BaseGPS::~BaseGPS() {
}

const char* BaseGPS::getType() const {
    return "GPS";
}

double BaseGPS::getLatitude() const {
    return latitude_;
}

double BaseGPS::getLongitude() const {
    return longitude_;
}

double BaseGPS::getAltitude() const {
    return altitude_;
}

double BaseGPS::getSpeed() const {
    return speed_;
}

double BaseGPS::getHeading() const {
    return heading_;
}

void BaseGPS::createPublisher() {
    if (node_handle_ && !gps_publisher_) {
        std::string topic = topic_name_.empty() ? "/sensors/gps_primary/fix" : topic_name_;
        gps_publisher_ = node_handle_->create_publisher<sensor_msgs::msg::NavSatFix>(topic, 10);
    }
}

bool BaseGPS::publishGPS() {
    if (!node_handle_ || !gps_publisher_) {
        return false;
    }
    
    double lat, lon, alt;
    if (!getPosition(lat, lon, alt)) {
        onDataFailure("Failed to get GPS position");
        return false;
    }
    
    if (!validatePosition(lat, lon, alt)) {
        onDataFailure("Invalid GPS position data");
        return false;
    }
    
    onDataSuccess();
    
    last_valid_lat_ = lat;
    last_valid_lon_ = lon;
    
    sensor_msgs::msg::NavSatFix msg;
    msg.header.stamp = node_handle_->now();
    msg.header.frame_id = frame_id_.empty() ? "gps_link" : frame_id_;
    
    msg.latitude = lat;
    msg.longitude = lon;
    msg.altitude = alt;
    
    msg.status.status = sensor_msgs::msg::NavSatStatus::STATUS_FIX;
    msg.status.service = sensor_msgs::msg::NavSatStatus::SERVICE_GPS;
    
    gps_publisher_->publish(msg);
    return true;
}

bool BaseGPS::validatePosition(double lat, double lon, double alt) {
    if (!std::isfinite(lat) || !std::isfinite(lon) || !std::isfinite(alt)) {
        return false;
    }
    
    if (lat < -90.0 || lat > 90.0) {
        return false;
    }
    
    if (lon < -180.0 || lon > 180.0) {
        return false;
    }
    
    if (alt < -1000.0 || alt > 10000.0) {
        return false;
    }
    
    return true;
}

void BaseGPS::setMaxInvalidDataCount(int max) {
    max_invalid_data_count_ = max;
}

int BaseGPS::getMaxInvalidDataCount() const {
    return max_invalid_data_count_;
}

int BaseGPS::getInvalidDataCount() const {
    return invalid_data_count_;
}

void BaseGPS::resetInvalidDataCount() {
    invalid_data_count_ = 0;
}

void BaseGPS::checkConnectionHealth() {
    if (invalid_data_count_ >= max_invalid_data_count_) {
        if (isConnected()) {
            setConnectionStatus(ConnectionStatus::DISCONNECTED,
                "Device disconnected after " + std::to_string(invalid_data_count_) + " invalid readings");
            startReconnectTimer();
        }
    }
}

void BaseGPS::onDataSuccess() {
    invalid_data_count_ = 0;
    if (!isConnected()) {
        setConnectionStatus(ConnectionStatus::CONNECTED, "Device reconnected");
        stopReconnectTimer();
    }
}

void BaseGPS::onDataFailure(const std::string& reason) {
    invalid_data_count_++;
    setConnectionStatus(ConnectionStatus::DISCONNECTED, reason);
    checkConnectionHealth();
}

#include "sensor/BaseSensor.h"
#include "rclcpp/rclcpp.hpp"

BaseSensor::BaseSensor() : m_running(false) {
}

BaseSensor::~BaseSensor() {
    stopReconnectTimer();
}

void BaseSensor::setNodeHandle(std::shared_ptr<rclcpp::Node> node) {
    node_handle_ = node;
}

std::shared_ptr<rclcpp::Node> BaseSensor::getNodeHandle() const {
    return node_handle_;
}

std::string BaseSensor::getSensorName() const {
    return sensor_name_;
}

std::string BaseSensor::getSensorType() const {
    return sensor_type_;
}

std::string BaseSensor::getSensorId() const {
    return sensor_id_;
}

std::string BaseSensor::getTopicName() const {
    return topic_name_;
}

std::string BaseSensor::getFrameId() const {
    return frame_id_;
}

void BaseSensor::setSensorName(const std::string& name) {
    sensor_name_ = name;
}

void BaseSensor::setSensorType(const std::string& type) {
    sensor_type_ = type;
}

void BaseSensor::setSensorId(const std::string& id) {
    sensor_id_ = id;
}

void BaseSensor::setTopicName(const std::string& topic) {
    topic_name_ = topic;
}

void BaseSensor::setFrameId(const std::string& frame_id) {
    frame_id_ = frame_id;
}

BaseSensor::ConnectionStatus BaseSensor::getConnectionStatus() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return connection_status_;
}

bool BaseSensor::isConnected() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return connection_status_ == ConnectionStatus::CONNECTED;
}

bool BaseSensor::reconnect() {
    resetReconnectCount();
    return tryReconnect();
}

void BaseSensor::setMaxReconnectAttempts(int max) {
    max_reconnect_attempts_ = max;
}

int BaseSensor::getMaxReconnectAttempts() const {
    return max_reconnect_attempts_;
}

void BaseSensor::setReconnectInterval(int ms) {
    reconnect_interval_ms_ = ms;
}

int BaseSensor::getReconnectInterval() const {
    return reconnect_interval_ms_;
}

int BaseSensor::getReconnectCount() const {
    return reconnect_attempts_;
}

void BaseSensor::resetReconnectCount() {
    reconnect_attempts_ = 0;
}

std::string BaseSensor::getLastError() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return last_error_;
}

void BaseSensor::clearLastError() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    last_error_.clear();
}

void BaseSensor::setStatusCallback(StatusCallback callback) {
    status_callback_ = callback;
}

const char* BaseSensor::connectionStatusToString(ConnectionStatus status) {
    switch (status) {
        case ConnectionStatus::DISCONNECTED:
            return "Disconnected";
        case ConnectionStatus::CONNECTING:
            return "Connecting";
        case ConnectionStatus::CONNECTED:
            return "Connected";
        case ConnectionStatus::RECONNECTING:
            return "Reconnecting";
        case ConnectionStatus::ERROR:
            return "Error";
        default:
            return "Unknown";
    }
}

void BaseSensor::setConnectionStatus(ConnectionStatus status, const std::string& message) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    ConnectionStatus old_status = connection_status_;
    connection_status_ = status;
    
    if (!message.empty()) {
        last_error_ = message;
    }
    
    if (status_callback_ && old_status != status) {
        status_callback_(status, message);
    }
}

void BaseSensor::startReconnectTimer() {
    if (node_handle_ && !reconnect_timer_) {
        reconnect_timer_ = node_handle_->create_wall_timer(
            std::chrono::milliseconds(reconnect_interval_ms_),
            std::bind(&BaseSensor::reconnectTimerCallback, this)
        );
    }
}

void BaseSensor::stopReconnectTimer() {
    if (reconnect_timer_) {
        reconnect_timer_->cancel();
        reconnect_timer_.reset();
    }
}

void BaseSensor::reconnectTimerCallback() {
    if (reconnect_attempts_ >= max_reconnect_attempts_) {
        stopReconnectTimer();
        setConnectionStatus(ConnectionStatus::ERROR, 
            "Max reconnect attempts (" + std::to_string(max_reconnect_attempts_) + ") reached");
        return;
    }
    
    reconnect_attempts_++;
    setConnectionStatus(ConnectionStatus::RECONNECTING, 
        "Reconnect attempt " + std::to_string(reconnect_attempts_) + "/" + std::to_string(max_reconnect_attempts_));
    
    if (tryReconnect()) {
        stopReconnectTimer();
        resetReconnectCount();
        setConnectionStatus(ConnectionStatus::CONNECTED, "Reconnected successfully");
    }
}

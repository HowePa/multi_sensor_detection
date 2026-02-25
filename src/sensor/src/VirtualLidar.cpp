#include "sensor/VirtualLidar.h"
#include <cmath>

VirtualLidar::VirtualLidar() : BaseLidar() {
    sensor_id_ = "virtual_lidar";
    sensor_name_ = "VirtualLidar";
    max_range_ = 100.0f;
    point_count_ = 360;
}

VirtualLidar::~VirtualLidar() {
    stop();
    if (points_) {
        delete[] points_;
        points_ = nullptr;
    }
}

bool VirtualLidar::initialize() {
    setConnectionStatus(ConnectionStatus::CONNECTING, "Initializing virtual lidar...");
    
    if (!points_) {
        points_ = new float[point_count_ * 3];
    }
    
    setConnectionStatus(ConnectionStatus::CONNECTED, "Virtual lidar initialized");
    return true;
}

bool VirtualLidar::start() {
    if (!m_running) {
        m_running = true;
    }
    return m_running;
}

void VirtualLidar::stop() {
    if (m_running) {
        m_running = false;
        if (timer_) {
            timer_->cancel();
        }
    }
}

bool VirtualLidar::isRunning() const {
    return m_running;
}

bool VirtualLidar::getPointCloud(float*& points, int& count) {
    if (!m_running) {
        return false;
    }
    
    for (int i = 0; i < point_count_; ++i) {
        float angle = (i * M_PI) / 180.0;
        float range = max_range_ * 0.8f;
        
        int index = i * 3;
        points_[index] = range * cos(angle);
        points_[index + 1] = range * sin(angle);
        points_[index + 2] = 0.0f;
    }
    
    points = points_;
    count = point_count_;
    
    onDataSuccess();
    return true;
}

float VirtualLidar::getMaxRange() const {
    return max_range_;
}

const char* VirtualLidar::getStatus() const {
    if (!m_running) {
        return "Stopped";
    }
    
    ConnectionStatus status = getConnectionStatus();
    switch (status) {
        case ConnectionStatus::DISCONNECTED:
            return "Disconnected";
        case ConnectionStatus::CONNECTING:
            return "Connecting";
        case ConnectionStatus::RECONNECTING:
            return "Reconnecting";
        case ConnectionStatus::ERROR:
            return "Error";
        case ConnectionStatus::CONNECTED:
            return "Running";
        default:
            return "Unknown";
    }
}

bool VirtualLidar::checkDeviceAvailable() {
    return true;
}

bool VirtualLidar::tryReconnect() {
    setConnectionStatus(ConnectionStatus::RECONNECTING, "Attempting to reconnect virtual lidar");
    
    if (points_) {
        delete[] points_;
        points_ = nullptr;
    }
    
    points_ = new float[point_count_ * 3];
    
    resetReconnectCount();
    resetInvalidDataCount();
    setConnectionStatus(ConnectionStatus::CONNECTED, "Virtual lidar reconnected");
    return true;
}

void VirtualLidar::setupTimer() {
    if (node_handle_ && !timer_) {
        timer_ = node_handle_->create_wall_timer(
            std::chrono::milliseconds(100),
            std::bind(&VirtualLidar::timerCallback, this)
        );
    }
}

void VirtualLidar::timerCallback() {
    if (m_running) {
        publishPointCloud();
    }
}

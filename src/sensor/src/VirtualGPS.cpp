#include "sensor/VirtualGPS.h"

VirtualGPS::VirtualGPS() : BaseGPS() {
    sensor_id_ = "virtual_gps";
    sensor_name_ = "VirtualGPS";
    latitude_ = 39.9042;
    longitude_ = 116.4074;
    altitude_ = 50.0;
    speed_ = 10.0;
    heading_ = 90.0;
}

VirtualGPS::~VirtualGPS() {
    stop();
}

bool VirtualGPS::initialize() {
    setConnectionStatus(ConnectionStatus::CONNECTING, "Initializing virtual GPS...");
    setConnectionStatus(ConnectionStatus::CONNECTED, "Virtual GPS initialized");
    return true;
}

bool VirtualGPS::start() {
    if (!m_running) {
        m_running = true;
    }
    return m_running;
}

void VirtualGPS::stop() {
    if (m_running) {
        m_running = false;
        if (timer_) {
            timer_->cancel();
        }
    }
}

bool VirtualGPS::isRunning() const {
    return m_running;
}

bool VirtualGPS::getPosition(double& latitude, double& longitude, double& altitude) {
    if (!m_running) {
        return false;
    }
    
    latitude = latitude_;
    longitude = longitude_;
    altitude = altitude_;
    
    longitude_ += 0.0001;
    if (longitude_ > 116.5) {
        longitude_ = 116.4074;
    }
    
    onDataSuccess();
    return true;
}

bool VirtualGPS::getVelocity(double& speed, double& heading) {
    if (!m_running) {
        return false;
    }
    
    speed = speed_;
    heading = heading_;
    
    return true;
}

const char* VirtualGPS::getStatus() const {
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

bool VirtualGPS::checkDeviceAvailable() {
    return true;
}

bool VirtualGPS::tryReconnect() {
    setConnectionStatus(ConnectionStatus::RECONNECTING, "Attempting to reconnect virtual GPS");
    
    resetReconnectCount();
    resetInvalidDataCount();
    setConnectionStatus(ConnectionStatus::CONNECTED, "Virtual GPS reconnected");
    return true;
}

void VirtualGPS::setupTimer() {
    if (node_handle_ && !timer_) {
        timer_ = node_handle_->create_wall_timer(
            std::chrono::milliseconds(1000),
            std::bind(&VirtualGPS::timerCallback, this)
        );
    }
}

void VirtualGPS::timerCallback() {
    if (m_running) {
        publishGPS();
    }
}

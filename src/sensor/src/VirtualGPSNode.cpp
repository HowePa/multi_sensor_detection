#include "sensor/VirtualGPSNode.h"

VirtualGPSNode::VirtualGPSNode() :
    Node("virtual_gps_node"),
    BaseGPS(),
    m_latitude(39.9042),  // Beijing coordinates
    m_longitude(116.4074),
    m_altitude(50.0),
    m_speed(10.0),
    m_heading(90.0) { // East
}

VirtualGPSNode::~VirtualGPSNode() {
    stop();
}

bool VirtualGPSNode::initialize() {
    // Initialize virtual GPS
    return true;
}

bool VirtualGPSNode::start() {
    if (!m_running) {
        // Start virtual GPS
        m_running = true;
    }
    return m_running;
}

void VirtualGPSNode::stop() {
    if (m_running) {
        // Stop virtual GPS
        m_running = false;
    }
}

bool VirtualGPSNode::isRunning() const {
    return m_running;
}

bool VirtualGPSNode::getPosition(double& latitude, double& longitude, double& altitude) {
    if (!m_running) {
        return false;
    }
    
    // Return virtual position
    latitude = m_latitude;
    longitude = m_longitude;
    altitude = m_altitude;
    
    // Simulate movement
    m_longitude += 0.0001; // Move east
    if (m_longitude > 116.5) {
        m_longitude = 116.4074;
    }
    
    return true;
}

bool VirtualGPSNode::getVelocity(double& speed, double& heading) {
    if (!m_running) {
        return false;
    }
    
    // Return virtual velocity
    speed = m_speed;
    heading = m_heading;
    
    return true;
}

const char* VirtualGPSNode::getStatus() const {
    if (!m_running) {
        return "Stopped";
    }
    return "Running";
}
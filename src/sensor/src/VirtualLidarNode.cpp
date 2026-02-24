#include "sensor/VirtualLidarNode.h"
#include <cmath>

VirtualLidarNode::VirtualLidarNode() :
    Node("virtual_lidar_node"),
    BaseLidar(),
    m_maxRange(100.0),
    m_points(nullptr),
    m_pointCount(360) { // 1 point per degree
}

VirtualLidarNode::~VirtualLidarNode() {
    stop();
    if (m_points) {
        delete[] m_points;
        m_points = nullptr;
    }
}

bool VirtualLidarNode::initialize() {
    // Initialize virtual LiDAR
    if (!m_points) {
        m_points = new float[m_pointCount * 3]; // x, y, z for each point
    }
    return true;
}

bool VirtualLidarNode::start() {
    if (!m_running) {
        // Start virtual LiDAR
        m_running = true;
    }
    return m_running;
}

void VirtualLidarNode::stop() {
    if (m_running) {
        // Stop virtual LiDAR
        m_running = false;
    }
}

bool VirtualLidarNode::isRunning() const {
    return m_running;
}

bool VirtualLidarNode::getPointCloud(float*& points, int& count) {
    if (!m_running) {
        return false;
    }
    
    // Generate virtual point cloud
    for (int i = 0; i < m_pointCount; ++i) {
        float angle = (i * M_PI) / 180.0; // Convert degrees to radians
        float range = m_maxRange * 0.8;   // 80% of max range
        
        // Calculate x, y, z coordinates
        int index = i * 3;
        m_points[index] = range * cos(angle);   // x
        m_points[index + 1] = range * sin(angle); // y
        m_points[index + 2] = 0.0;             // z (flat ground)
    }
    
    points = m_points;
    count = m_pointCount;
    return true;
}

float VirtualLidarNode::getMaxRange() const {
    return m_maxRange;
}

const char* VirtualLidarNode::getStatus() const {
    if (!m_running) {
        return "Stopped";
    }
    return "Running";
}
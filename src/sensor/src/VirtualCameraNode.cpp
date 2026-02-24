#include "sensor/VirtualCameraNode.h"

VirtualCameraNode::VirtualCameraNode() :
    Node("virtual_camera_node"),
    BaseCamera(),
    m_width(640),
    m_height(480),
    m_imageData(nullptr),
    m_imageAvailable(false) {
}

VirtualCameraNode::~VirtualCameraNode() {
    stop();
    if (m_imageData) {
        delete[] m_imageData;
        m_imageData = nullptr;
    }
}

bool VirtualCameraNode::initialize() {
    // Initialize virtual camera
    return true;
}

bool VirtualCameraNode::start() {
    if (!m_running) {
        // Start virtual camera
        m_running = true;
    }
    return m_running;
}

void VirtualCameraNode::stop() {
    if (m_running) {
        // Stop virtual camera
        m_running = false;
    }
}

bool VirtualCameraNode::isRunning() const {
    return m_running;
}

bool VirtualCameraNode::capture() {
    if (!m_running) {
        return false;
    }
    
    // Capture virtual image
    if (!m_imageData) {
        m_imageData = new unsigned char[m_width * m_height * 3]; // RGB data
    }
    
    // Fill with dummy data (color gradient)
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            int index = (y * m_width + x) * 3;
            m_imageData[index] = (x * 255) / m_width;     // Red
            m_imageData[index + 1] = (y * 255) / m_height; // Green
            m_imageData[index + 2] = 128;                  // Blue
        }
    }
    
    m_imageAvailable = true;
    return true;
}

bool VirtualCameraNode::getImageData(unsigned char*& data, int& width, int& height) {
    if (!m_imageAvailable) {
        return false;
    }
    
    data = m_imageData;
    width = m_width;
    height = m_height;
    return true;
}

bool VirtualCameraNode::setResolution(int width, int height) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    
    // Set resolution
    m_width = width;
    m_height = height;
    
    // Reallocate image buffer
    if (m_imageData) {
        delete[] m_imageData;
        m_imageData = nullptr;
    }
    
    return true;
}

const char* VirtualCameraNode::getStatus() const {
    if (!m_running) {
        return "Stopped";
    }
    if (m_imageAvailable) {
        return "Running - Image Available";
    }
    return "Running";
}
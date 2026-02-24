#include "sensor/UsbCameraNode.h"

UsbCameraNode::UsbCameraNode(int deviceId) :
    Node("usb_camera_node"),
    BaseCamera(),
    m_deviceId(deviceId),
    m_width(640),
    m_height(480),
    m_imageData(nullptr),
    m_imageAvailable(false) {
}

UsbCameraNode::~UsbCameraNode() {
    stop();
    if (m_imageData) {
        delete[] m_imageData;
        m_imageData = nullptr;
    }
}

bool UsbCameraNode::initialize() {
    // Initialize USB camera
    // For demonstration purposes, we'll just simulate initialization
    return true;
}

bool UsbCameraNode::start() {
    if (!m_running) {
        // Start USB camera
        // For demonstration purposes, we'll just simulate starting
        m_running = true;
    }
    return m_running;
}

void UsbCameraNode::stop() {
    if (m_running) {
        // Stop USB camera
        // For demonstration purposes, we'll just simulate stopping
        m_running = false;
    }
}

bool UsbCameraNode::isRunning() const {
    return m_running;
}

bool UsbCameraNode::capture() {
    if (!m_running) {
        return false;
    }
    
    // Capture image
    // For demonstration purposes, we'll just simulate capturing
    if (!m_imageData) {
        m_imageData = new unsigned char[m_width * m_height * 3]; // RGB data
    }
    
    // Fill with dummy data
    for (int i = 0; i < m_width * m_height * 3; ++i) {
        m_imageData[i] = i % 256;
    }
    
    m_imageAvailable = true;
    return true;
}

bool UsbCameraNode::getImageData(unsigned char*& data, int& width, int& height) {
    if (!m_imageAvailable) {
        return false;
    }
    
    data = m_imageData;
    width = m_width;
    height = m_height;
    return true;
}

bool UsbCameraNode::setResolution(int width, int height) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    
    // Set resolution
    // For demonstration purposes, we'll just store the values
    m_width = width;
    m_height = height;
    
    // Reallocate image buffer
    if (m_imageData) {
        delete[] m_imageData;
        m_imageData = nullptr;
    }
    
    return true;
}

const char* UsbCameraNode::getStatus() const {
    if (!m_running) {
        return "Stopped";
    }
    if (m_imageAvailable) {
        return "Running - Image Available";
    }
    return "Running";
}
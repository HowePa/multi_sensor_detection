#include "sensor/UsbCamera.h"
#include <fstream>
#include <chrono>

UsbCamera::UsbCamera(int device_id) :
    BaseCamera(),
    device_id_(device_id),
    cap_(nullptr),
    image_data_(nullptr),
    image_available_(false) {
    sensor_id_ = "usb_camera_" + std::to_string(device_id);
    sensor_name_ = "UsbCamera_" + std::to_string(device_id);
}

UsbCamera::~UsbCamera() {
    stop();
    closeDevice();
    if (image_data_) {
        delete[] image_data_;
        image_data_ = nullptr;
    }
}

bool UsbCamera::isDeviceAccessible() {
    std::string device_path = "/dev/video" + std::to_string(device_id_);
    std::ifstream device_file(device_path);
    return device_file.good();
}

bool UsbCamera::openDevice() {
    std::lock_guard<std::mutex> lock(capture_mutex_);
    
    if (cap_) {
        delete cap_;
        cap_ = nullptr;
    }
    
    if (!isDeviceAccessible()) {
        setConnectionStatus(ConnectionStatus::DISCONNECTED, 
            "Device /dev/video" + std::to_string(device_id_) + " not accessible");
        return false;
    }
    
    cap_ = new cv::VideoCapture(device_id_, cv::CAP_V4L2);
    
    if (!cap_->isOpened()) {
        delete cap_;
        cap_ = nullptr;
        setConnectionStatus(ConnectionStatus::ERROR, 
            "Failed to open device /dev/video" + std::to_string(device_id_));
        return false;
    }
    
    cap_->set(cv::CAP_PROP_FRAME_WIDTH, width_);
    cap_->set(cv::CAP_PROP_FRAME_HEIGHT, height_);
    cap_->set(cv::CAP_PROP_FPS, fps_);
    
    width_ = static_cast<int>(cap_->get(cv::CAP_PROP_FRAME_WIDTH));
    height_ = static_cast<int>(cap_->get(cv::CAP_PROP_FRAME_HEIGHT));
    fps_ = static_cast<int>(cap_->get(cv::CAP_PROP_FPS));
    
    if (fps_ <= 0) {
        fps_ = 30;
    }
    
    setConnectionStatus(ConnectionStatus::CONNECTED, "Device opened successfully");
    return true;
}

void UsbCamera::closeDevice() {
    std::lock_guard<std::mutex> lock(capture_mutex_);
    
    if (cap_) {
        cap_->release();
        delete cap_;
        cap_ = nullptr;
    }
    
    setConnectionStatus(ConnectionStatus::DISCONNECTED, "Device closed");
}

bool UsbCamera::initialize() {
    setConnectionStatus(ConnectionStatus::CONNECTING, "Initializing device...");
    
    if (!openDevice()) {
        return false;
    }
    
    if (!image_data_) {
        image_data_ = new unsigned char[width_ * height_ * 3];
    }
    
    return true;
}

bool UsbCamera::start() {
    if (!m_running) {
        if (!isConnected() && !openDevice()) {
            startReconnectTimer();
            return false;
        }
        m_running = true;
    }
    return m_running;
}

void UsbCamera::stop() {
    if (m_running) {
        m_running = false;
        if (capture_timer_) {
            capture_timer_->cancel();
        }
    }
}

bool UsbCamera::isRunning() const {
    return m_running;
}

bool UsbCamera::capture() {
    if (!m_running) {
        return false;
    }
    
    std::lock_guard<std::mutex> lock(capture_mutex_);
    
    if (!cap_ || !cap_->isOpened()) {
        onCaptureFailure("Capture device not available");
        return false;
    }
    
    cv::Mat frame;
    if (!cap_->read(frame)) {
        onCaptureFailure("Failed to read frame from device");
        return false;
    }
    
    if (frame.empty()) {
        onCaptureFailure("Captured empty frame");
        return false;
    }
    
    if (frame.cols != width_ || frame.rows != height_) {
        if (image_data_) {
            delete[] image_data_;
        }
        width_ = frame.cols;
        height_ = frame.rows;
        image_data_ = new unsigned char[width_ * height_ * 3];
    }
    
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            cv::Vec3b pixel = frame.at<cv::Vec3b>(y, x);
            int index = (y * width_ + x) * 3;
            image_data_[index] = pixel[2];
            image_data_[index + 1] = pixel[1];
            image_data_[index + 2] = pixel[0];
        }
    }
    
    image_available_ = true;
    onCaptureSuccess();
    return true;
}

bool UsbCamera::getImageData(unsigned char*& data, int& width, int& height) {
    if (!image_available_) {
        return false;
    }
    
    data = image_data_;
    width = width_;
    height = height_;
    return true;
}

bool UsbCamera::setResolution(int width, int height) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    
    width_ = width;
    height_ = height;
    
    if (image_data_) {
        delete[] image_data_;
        image_data_ = nullptr;
    }
    
    if (cap_ && cap_->isOpened()) {
        cap_->set(cv::CAP_PROP_FRAME_WIDTH, width_);
        cap_->set(cv::CAP_PROP_FRAME_HEIGHT, height_);
        
        width_ = static_cast<int>(cap_->get(cv::CAP_PROP_FRAME_WIDTH));
        height_ = static_cast<int>(cap_->get(cv::CAP_PROP_FRAME_HEIGHT));
    }
    
    return true;
}

const char* UsbCamera::getStatus() const {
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
            return image_available_ ? "Running - Image Available" : "Running";
        default:
            return "Unknown";
    }
}

bool UsbCamera::checkDeviceAvailable() {
    return isDeviceAccessible();
}

bool UsbCamera::tryReconnect() {
    setConnectionStatus(ConnectionStatus::RECONNECTING, 
        "Attempting to reconnect to /dev/video" + std::to_string(device_id_));
    
    closeDevice();
    
    if (openDevice()) {
        resetReconnectCount();
        resetConsecutiveFailures();
        return true;
    }
    
    return false;
}

int UsbCamera::getDeviceId() const {
    return device_id_;
}

void UsbCamera::setDeviceId(int device_id) {
    if (device_id_ != device_id) {
        closeDevice();
        device_id_ = device_id;
        sensor_id_ = "usb_camera_" + std::to_string(device_id);
        sensor_name_ = "UsbCamera_" + std::to_string(device_id);
    }
}

void UsbCamera::setupTimer() {
    if (node_handle_ && !capture_timer_) {
        int interval_ms = 1000 / fps_;
        capture_timer_ = node_handle_->create_wall_timer(
            std::chrono::milliseconds(interval_ms),
            std::bind(&UsbCamera::timerCallback, this)
        );
    }
}

void UsbCamera::timerCallback() {
    if (m_running) {
        if (capture()) {
            publishImage();
        }
    }
}

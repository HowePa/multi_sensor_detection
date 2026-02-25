#include "sensor/VirtualCamera.h"
#include <opencv2/opencv.hpp>
#include <fstream>

class VirtualCamera::Impl {
public:
    Impl() : cap(nullptr) {}
    ~Impl() {
        if (cap) {
            delete cap;
            cap = nullptr;
        }
    }
    cv::VideoCapture* cap;
};

VirtualCamera::VirtualCamera(const std::string& camera_id, const std::string& video_path) :
    BaseCamera(),
    video_path_(video_path),
    image_data_(nullptr),
    image_available_(false),
    pImpl_(std::make_unique<Impl>()) {
    sensor_id_ = camera_id;
    sensor_name_ = "VirtualCamera_" + camera_id;
}

VirtualCamera::~VirtualCamera() {
    stop();
    closeVideoFile();
    if (image_data_) {
        delete[] image_data_;
        image_data_ = nullptr;
    }
}

bool VirtualCamera::openVideoFile() {
    if (video_path_.empty()) {
        setConnectionStatus(ConnectionStatus::CONNECTED, "No video file, using generated frames");
        return true;
    }
    
    std::ifstream file(video_path_);
    if (!file.good()) {
        setConnectionStatus(ConnectionStatus::ERROR, "Video file not found: " + video_path_);
        return false;
    }
    
    if (pImpl_->cap) {
        delete pImpl_->cap;
        pImpl_->cap = nullptr;
    }
    
    pImpl_->cap = new cv::VideoCapture(video_path_);
    if (!pImpl_->cap->isOpened()) {
        setConnectionStatus(ConnectionStatus::ERROR, "Failed to open video file: " + video_path_);
        return false;
    }
    
    width_ = static_cast<int>(pImpl_->cap->get(cv::CAP_PROP_FRAME_WIDTH));
    height_ = static_cast<int>(pImpl_->cap->get(cv::CAP_PROP_FRAME_HEIGHT));
    
    setConnectionStatus(ConnectionStatus::CONNECTED, "Video file opened: " + video_path_);
    return true;
}

void VirtualCamera::closeVideoFile() {
    if (pImpl_->cap) {
        pImpl_->cap->release();
        delete pImpl_->cap;
        pImpl_->cap = nullptr;
    }
}

bool VirtualCamera::initialize() {
    setConnectionStatus(ConnectionStatus::CONNECTING, "Initializing virtual camera...");
    
    if (!openVideoFile()) {
        return false;
    }
    
    if (!image_data_) {
        image_data_ = new unsigned char[width_ * height_ * 3];
    }
    
    return true;
}

bool VirtualCamera::start() {
    if (!m_running) {
        if (!isConnected() && !openVideoFile()) {
            startReconnectTimer();
            return false;
        }
        m_running = true;
    }
    return m_running;
}

void VirtualCamera::stop() {
    if (m_running) {
        m_running = false;
        if (timer_) {
            timer_->cancel();
        }
    }
}

bool VirtualCamera::isRunning() const {
    return m_running;
}

bool VirtualCamera::capture() {
    if (!m_running) {
        return false;
    }
    
    if (pImpl_->cap && pImpl_->cap->isOpened()) {
        cv::Mat frame;
        if (pImpl_->cap->read(frame)) {
            if (frame.empty()) {
                onCaptureFailure("Empty frame from video file");
                return false;
            }
            
            if (!image_data_ || frame.cols != width_ || frame.rows != height_) {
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
        
        pImpl_->cap->set(cv::CAP_PROP_POS_FRAMES, 0);
        return capture();
    } else {
        if (!image_data_) {
            image_data_ = new unsigned char[width_ * height_ * 3];
        }
        
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                int index = (y * width_ + x) * 3;
                image_data_[index] = (x * 255) / width_;
                image_data_[index + 1] = (y * 255) / height_;
                image_data_[index + 2] = 128;
            }
        }
        
        image_available_ = true;
        onCaptureSuccess();
        return true;
    }
}

bool VirtualCamera::getImageData(unsigned char*& data, int& width, int& height) {
    if (!image_available_) {
        return false;
    }
    
    data = image_data_;
    width = width_;
    height = height_;
    return true;
}

bool VirtualCamera::setResolution(int width, int height) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    
    width_ = width;
    height_ = height;
    
    if (image_data_) {
        delete[] image_data_;
        image_data_ = nullptr;
    }
    
    return true;
}

const char* VirtualCamera::getStatus() const {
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

bool VirtualCamera::checkDeviceAvailable() {
    if (video_path_.empty()) {
        return true;
    }
    
    std::ifstream file(video_path_);
    return file.good();
}

bool VirtualCamera::tryReconnect() {
    setConnectionStatus(ConnectionStatus::RECONNECTING, "Attempting to reopen video file");
    
    closeVideoFile();
    
    if (openVideoFile()) {
        resetReconnectCount();
        resetConsecutiveFailures();
        return true;
    }
    
    return false;
}

bool VirtualCamera::setVideoPath(const std::string& video_path) {
    video_path_ = video_path;
    closeVideoFile();
    
    if (openVideoFile()) {
        resetReconnectCount();
        resetConsecutiveFailures();
        return true;
    }
    
    return false;
}

void VirtualCamera::setupTimer() {
    if (node_handle_ && !timer_) {
        int interval_ms = 1000 / fps_;
        timer_ = node_handle_->create_wall_timer(
            std::chrono::milliseconds(interval_ms),
            std::bind(&VirtualCamera::timerCallback, this)
        );
    }
}

void VirtualCamera::timerCallback() {
    if (m_running) {
        if (capture()) {
            publishImage();
        }
    }
}

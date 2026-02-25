#include "sensor/BaseCamera.h"
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>

BaseCamera::BaseCamera() : BaseSensor() {
    sensor_type_ = "Camera";
}

BaseCamera::~BaseCamera() {
}

const char* BaseCamera::getType() const {
    return "Camera";
}

void BaseCamera::setFps(int fps) {
    fps_ = fps;
}

int BaseCamera::getFps() const {
    return fps_;
}

int BaseCamera::getWidth() const {
    return width_;
}

int BaseCamera::getHeight() const {
    return height_;
}

void BaseCamera::createPublisher() {
    if (node_handle_ && !image_publisher_) {
        std::string topic = topic_name_.empty() ? "/sensors/cam_front/image_raw" : topic_name_;
        image_publisher_ = node_handle_->create_publisher<sensor_msgs::msg::Image>(topic, 10);
    }
}

bool BaseCamera::publishImage() {
    if (!node_handle_ || !image_publisher_) {
        return false;
    }
    
    unsigned char* data = nullptr;
    int width = 0, height = 0;
    if (!getImageData(data, width, height)) {
        return false;
    }
    
    cv::Mat frame(height, width, CV_8UC3, data);
    
    sensor_msgs::msg::Image::SharedPtr msg = cv_bridge::CvImage(std_msgs::msg::Header(), "bgr8", frame).toImageMsg();
    
    if (!frame_id_.empty()) {
        msg->header.frame_id = frame_id_;
    }
    
    image_publisher_->publish(*msg);
    return true;
}

void BaseCamera::setMaxConsecutiveFailures(int max) {
    max_consecutive_failures_ = max;
}

int BaseCamera::getMaxConsecutiveFailures() const {
    return max_consecutive_failures_;
}

int BaseCamera::getConsecutiveFailures() const {
    return consecutive_failures_;
}

void BaseCamera::resetConsecutiveFailures() {
    consecutive_failures_ = 0;
}

void BaseCamera::checkConnectionHealth() {
    if (consecutive_failures_ >= max_consecutive_failures_) {
        if (isConnected()) {
            setConnectionStatus(ConnectionStatus::DISCONNECTED, 
                "Device disconnected after " + std::to_string(consecutive_failures_) + " consecutive failures");
            startReconnectTimer();
        }
    }
}

void BaseCamera::onCaptureSuccess() {
    consecutive_failures_ = 0;
    if (!isConnected()) {
        setConnectionStatus(ConnectionStatus::CONNECTED, "Device reconnected");
        stopReconnectTimer();
    }
}

void BaseCamera::onCaptureFailure(const std::string& reason) {
    consecutive_failures_++;
    setConnectionStatus(ConnectionStatus::DISCONNECTED, reason);
    checkConnectionHealth();
}

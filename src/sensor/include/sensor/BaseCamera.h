#ifndef BASE_CAMERA_H
#define BASE_CAMERA_H

#include "sensor/BaseSensor.h"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"

class BaseCamera : public BaseSensor {
public:
    BaseCamera();
    
    virtual ~BaseCamera();
    
    virtual bool capture() = 0;
    
    virtual bool getImageData(unsigned char*& data, int& width, int& height) = 0;
    
    virtual bool setResolution(int width, int height) = 0;
    
    virtual const char* getType() const override;
    
    bool publishImage();
    
    void setFps(int fps);
    
    int getFps() const;
    
    int getWidth() const;
    
    int getHeight() const;
    
    void createPublisher();
    
    virtual bool checkDeviceAvailable() = 0;
    
    void setMaxConsecutiveFailures(int max);
    
    int getMaxConsecutiveFailures() const;
    
    int getConsecutiveFailures() const;
    
    void resetConsecutiveFailures();

protected:
    int width_ = 640;
    
    int height_ = 480;
    
    int fps_ = 30;
    
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_publisher_;
    
    int consecutive_failures_ = 0;
    
    int max_consecutive_failures_ = 3;
    
    void checkConnectionHealth();
    
    void onCaptureSuccess();
    
    void onCaptureFailure(const std::string& reason);
};

#endif // BASE_CAMERA_H

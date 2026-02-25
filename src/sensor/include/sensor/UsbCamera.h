#ifndef USB_CAMERA_H
#define USB_CAMERA_H

#include "sensor/BaseCamera.h"
#include <opencv2/opencv.hpp>
#include <mutex>

class UsbCamera : public BaseCamera {
public:
    explicit UsbCamera(int device_id = 0);
    
    virtual ~UsbCamera();
    
    virtual bool initialize() override;
    
    virtual bool start() override;
    
    virtual void stop() override;
    
    virtual bool isRunning() const override;
    
    virtual bool capture() override;
    
    virtual bool getImageData(unsigned char*& data, int& width, int& height) override;
    
    virtual bool setResolution(int width, int height) override;
    
    virtual const char* getStatus() const override;
    
    virtual bool checkDeviceAvailable() override;
    
    virtual bool tryReconnect() override;
    
    int getDeviceId() const;
    
    void setDeviceId(int device_id);
    
    void setupTimer();

private:
    int device_id_;
    cv::VideoCapture* cap_;
    unsigned char* image_data_;
    bool image_available_;
    rclcpp::TimerBase::SharedPtr capture_timer_;
    std::mutex capture_mutex_;
    
    bool openDevice();
    void closeDevice();
    void timerCallback();
    bool isDeviceAccessible();
};

#endif // USB_CAMERA_H

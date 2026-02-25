#ifndef VIRTUAL_CAMERA_H
#define VIRTUAL_CAMERA_H

#include "sensor/BaseCamera.h"
#include <memory>

class VirtualCamera : public BaseCamera {
public:
    VirtualCamera(const std::string& camera_id = "camera1", const std::string& video_path = "");
    
    virtual ~VirtualCamera();
    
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
    
    bool setVideoPath(const std::string& video_path);
    
    void setupTimer();

private:
    std::string video_path_;
    
    unsigned char* image_data_;
    
    bool image_available_;
    
    rclcpp::TimerBase::SharedPtr timer_;
    
    class Impl;
    std::unique_ptr<Impl> pImpl_;
    
    void timerCallback();
    
    bool openVideoFile();
    void closeVideoFile();
};

#endif // VIRTUAL_CAMERA_H

#ifndef VIRTUAL_LIDAR_H
#define VIRTUAL_LIDAR_H

#include "sensor/BaseLidar.h"

class VirtualLidar : public BaseLidar {
public:
    VirtualLidar();
    
    virtual ~VirtualLidar();
    
    virtual bool initialize() override;
    
    virtual bool start() override;
    
    virtual void stop() override;
    
    virtual bool isRunning() const override;
    
    virtual bool getPointCloud(float*& points, int& count) override;
    
    virtual float getMaxRange() const override;
    
    virtual const char* getStatus() const override;
    
    virtual bool checkDeviceAvailable() override;
    
    virtual bool tryReconnect() override;
    
    void setupTimer();

private:
    rclcpp::TimerBase::SharedPtr timer_;
    
    void timerCallback();
};

#endif // VIRTUAL_LIDAR_H

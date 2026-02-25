#ifndef VIRTUAL_GPS_H
#define VIRTUAL_GPS_H

#include "sensor/BaseGPS.h"

class VirtualGPS : public BaseGPS {
public:
    VirtualGPS();
    
    virtual ~VirtualGPS();
    
    virtual bool initialize() override;
    
    virtual bool start() override;
    
    virtual void stop() override;
    
    virtual bool isRunning() const override;
    
    virtual bool getPosition(double& latitude, double& longitude, double& altitude) override;
    
    virtual bool getVelocity(double& speed, double& heading) override;
    
    virtual const char* getStatus() const override;
    
    virtual bool checkDeviceAvailable() override;
    
    virtual bool tryReconnect() override;
    
    void setupTimer();

private:
    rclcpp::TimerBase::SharedPtr timer_;
    
    void timerCallback();
};

#endif // VIRTUAL_GPS_H

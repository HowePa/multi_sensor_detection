#ifndef BASE_GPS_H
#define BASE_GPS_H

#include "sensor/BaseSensor.h"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/nav_sat_fix.hpp"

class BaseGPS : public BaseSensor {
public:
    BaseGPS();
    
    virtual ~BaseGPS();
    
    virtual bool getPosition(double& latitude, double& longitude, double& altitude) = 0;
    
    virtual bool getVelocity(double& speed, double& heading) = 0;
    
    virtual const char* getType() const override;
    
    bool publishGPS();
    
    double getLatitude() const;
    
    double getLongitude() const;
    
    double getAltitude() const;
    
    double getSpeed() const;
    
    double getHeading() const;
    
    void createPublisher();
    
    virtual bool checkDeviceAvailable() = 0;
    
    virtual bool validatePosition(double lat, double lon, double alt);
    
    void setMaxInvalidDataCount(int max);
    
    int getMaxInvalidDataCount() const;
    
    int getInvalidDataCount() const;
    
    void resetInvalidDataCount();

protected:
    double latitude_ = 0.0;
    
    double longitude_ = 0.0;
    
    double altitude_ = 0.0;
    
    double speed_ = 0.0;
    
    double heading_ = 0.0;
    
    rclcpp::Publisher<sensor_msgs::msg::NavSatFix>::SharedPtr gps_publisher_;
    
    int invalid_data_count_ = 0;
    
    int max_invalid_data_count_ = 5;
    
    double last_valid_lat_ = 0.0;
    
    double last_valid_lon_ = 0.0;
    
    void checkConnectionHealth();
    
    void onDataSuccess();
    
    void onDataFailure(const std::string& reason);
};

#endif // BASE_GPS_H

#ifndef BASE_LIDAR_H
#define BASE_LIDAR_H

#include "sensor/BaseSensor.h"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

class BaseLidar : public BaseSensor {
public:
    BaseLidar();
    
    virtual ~BaseLidar();
    
    virtual bool getPointCloud(float*& points, int& count) = 0;
    
    virtual float getMaxRange() const = 0;
    
    virtual const char* getType() const override;
    
    bool publishPointCloud();
    
    void setMaxRange(float range);
    
    float getMaxRangeValue() const;
    
    int getPointCount() const;
    
    void createPublisher();
    
    virtual bool checkDeviceAvailable() = 0;
    
    virtual bool validatePointCloud(float* points, int count);
    
    void setMaxInvalidDataCount(int max);
    
    int getMaxInvalidDataCount() const;
    
    int getInvalidDataCount() const;
    
    void resetInvalidDataCount();

protected:
    float max_range_ = 100.0f;
    
    int point_count_ = 360;
    
    float* points_ = nullptr;
    
    rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr pointcloud_publisher_;
    
    int invalid_data_count_ = 0;
    
    int max_invalid_data_count_ = 5;
    
    void checkConnectionHealth();
    
    void onDataSuccess();
    
    void onDataFailure(const std::string& reason);
};

#endif // BASE_LIDAR_H

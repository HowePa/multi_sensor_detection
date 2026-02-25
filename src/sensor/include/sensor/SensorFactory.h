#ifndef SENSOR_FACTORY_H
#define SENSOR_FACTORY_H

#include "sensor/BaseSensor.h"
#include <string>
#include <memory>

class SensorFactory {
public:
    static std::shared_ptr<BaseSensor> createUsbCamera(int device_id = 0);
    
    static std::shared_ptr<BaseSensor> createVirtualCamera(const std::string& camera_id, const std::string& video_path = "");
    
    static std::shared_ptr<BaseSensor> createVirtualCamera(const std::string& video_path = "");
    
    static std::shared_ptr<BaseSensor> createVirtualGPS();
    
    static std::shared_ptr<BaseSensor> createVirtualLidar();
    
    static std::shared_ptr<BaseSensor> createSensor(const std::string& sensor_type, const std::string& camera_id, const std::string& video_path = "");
    
    static std::shared_ptr<BaseSensor> createSensor(const std::string& sensor_type, const std::string& video_path = "");
    
    static std::shared_ptr<BaseSensor> createSensor(const std::string& sensor_type);
};

#endif // SENSOR_FACTORY_H

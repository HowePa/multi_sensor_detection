#include "sensor/SensorFactory.h"
#include "sensor/UsbCamera.h"
#include "sensor/VirtualCamera.h"
#include "sensor/VirtualGPS.h"
#include "sensor/VirtualLidar.h"

std::shared_ptr<BaseSensor> SensorFactory::createUsbCamera(int device_id) {
    return std::make_shared<UsbCamera>(device_id);
}

std::shared_ptr<BaseSensor> SensorFactory::createVirtualCamera(const std::string& camera_id, const std::string& video_path) {
    return std::make_shared<VirtualCamera>(camera_id, video_path);
}

std::shared_ptr<BaseSensor> SensorFactory::createVirtualCamera(const std::string& video_path) {
    return createVirtualCamera("camera1", video_path);
}

std::shared_ptr<BaseSensor> SensorFactory::createVirtualGPS() {
    return std::make_shared<VirtualGPS>();
}

std::shared_ptr<BaseSensor> SensorFactory::createVirtualLidar() {
    return std::make_shared<VirtualLidar>();
}

std::shared_ptr<BaseSensor> SensorFactory::createSensor(const std::string& sensor_type, const std::string& camera_id, const std::string& video_path) {
    if (sensor_type == "usb_camera") {
        return createUsbCamera();
    } else if (sensor_type == "virtual_camera") {
        return createVirtualCamera(camera_id, video_path);
    } else if (sensor_type == "virtual_gps") {
        return createVirtualGPS();
    } else if (sensor_type == "virtual_lidar") {
        return createVirtualLidar();
    }
    return nullptr;
}

std::shared_ptr<BaseSensor> SensorFactory::createSensor(const std::string& sensor_type, const std::string& video_path) {
    return createSensor(sensor_type, "camera1", video_path);
}

std::shared_ptr<BaseSensor> SensorFactory::createSensor(const std::string& sensor_type) {
    return createSensor(sensor_type, "camera1", "");
}

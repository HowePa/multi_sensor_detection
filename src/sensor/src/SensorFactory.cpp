#include "sensor/SensorFactory.h"
#include "sensor/UsbCameraNode.h"
#include "sensor/VirtualCameraNode.h"
#include "sensor/VirtualGPSNode.h"
#include "sensor/VirtualLidarNode.h"

std::shared_ptr<rclcpp::Node> SensorFactory::createUsbCamera() {
    return std::make_shared<UsbCameraNode>();
}

std::shared_ptr<rclcpp::Node> SensorFactory::createVirtualCamera() {
    return std::make_shared<VirtualCameraNode>();
}

std::shared_ptr<rclcpp::Node> SensorFactory::createVirtualGPS() {
    return std::make_shared<VirtualGPSNode>();
}

std::shared_ptr<rclcpp::Node> SensorFactory::createVirtualLidar() {
    return std::make_shared<VirtualLidarNode>();
}

std::shared_ptr<rclcpp::Node> SensorFactory::createSensor(const std::string& sensor_type) {
    if (sensor_type == "usb_camera") {
        return createUsbCamera();
    } else if (sensor_type == "virtual_camera") {
        return createVirtualCamera();
    } else if (sensor_type == "virtual_gps") {
        return createVirtualGPS();
    } else if (sensor_type == "virtual_lidar") {
        return createVirtualLidar();
    }
    return nullptr;
}
#include "sensor/SensorFactory.h"
#include "sensor/UsbCamera.h"
#include "sensor/VirtualCamera.h"
#include "sensor/VirtualLidar.h"
#include "sensor/VirtualGPS.h"
#include "sensor/BaseCamera.h"
#include "sensor/BaseLidar.h"
#include "sensor/BaseGPS.h"
#include <rclcpp/rclcpp.hpp>

int main(int argc, char * argv[]) {
    rclcpp::init(argc, argv);
    
    auto node = std::make_shared<rclcpp::Node>("sensor_node");
    
    std::string sensor_type;
    std::string sensor_id;
    std::string video_path;
    int device_id = 0;
    int width = 640;
    int height = 480;
    int fps = 30;
    std::string frame_id;
    std::string topic_name;
    bool auto_reconnect = true;
    int max_reconnect_attempts = 5;
    int reconnect_interval_ms = 1000;
    int max_consecutive_failures = 3;
    
    node->declare_parameter("type", std::string(""));
    node->declare_parameter("id", std::string(""));
    node->declare_parameter("device_id", 0);
    node->declare_parameter("video_path", std::string(""));
    node->declare_parameter("width", 640);
    node->declare_parameter("height", 480);
    node->declare_parameter("fps", 30);
    node->declare_parameter("frame_id", std::string(""));
    node->declare_parameter("topic_name", std::string(""));
    node->declare_parameter("auto_reconnect", true);
    node->declare_parameter("max_reconnect_attempts", 5);
    node->declare_parameter("reconnect_interval_ms", 1000);
    node->declare_parameter("max_consecutive_failures", 3);
    
    sensor_type = node->get_parameter("type").as_string();
    sensor_id = node->get_parameter("id").as_string();
    device_id = node->get_parameter("device_id").as_int();
    video_path = node->get_parameter("video_path").as_string();
    width = node->get_parameter("width").as_int();
    height = node->get_parameter("height").as_int();
    fps = node->get_parameter("fps").as_int();
    frame_id = node->get_parameter("frame_id").as_string();
    topic_name = node->get_parameter("topic_name").as_string();
    auto_reconnect = node->get_parameter("auto_reconnect").as_bool();
    max_reconnect_attempts = node->get_parameter("max_reconnect_attempts").as_int();
    reconnect_interval_ms = node->get_parameter("reconnect_interval_ms").as_int();
    max_consecutive_failures = node->get_parameter("max_consecutive_failures").as_int();
    
    if (sensor_type.empty()) {
        if (argc > 1) {
            sensor_type = argv[1];
        } else {
            RCLCPP_ERROR(node->get_logger(), "Sensor type not specified. Use 'type' parameter or command line argument.");
            RCLCPP_INFO(node->get_logger(), "Available sensor types: usb_camera, virtual_camera, virtual_gps, virtual_lidar");
            rclcpp::shutdown();
            return 1;
        }
    }
    
    if (sensor_id.empty()) {
        sensor_id = sensor_type + "_0";
    }
    
    RCLCPP_INFO(node->get_logger(), "Starting %s node with id: %s", sensor_type.c_str(), sensor_id.c_str());
    
    std::shared_ptr<BaseSensor> sensor;
    
    if (sensor_type == "usb_camera") {
        auto camera = std::make_shared<UsbCamera>(device_id);
        camera->setResolution(width, height);
        camera->setFps(fps);
        camera->setMaxConsecutiveFailures(max_consecutive_failures);
        sensor = camera;
    } else if (sensor_type == "virtual_camera") {
        auto camera = std::make_shared<VirtualCamera>(sensor_id, video_path);
        camera->setResolution(width, height);
        camera->setFps(fps);
        camera->setMaxConsecutiveFailures(max_consecutive_failures);
        sensor = camera;
    } else if (sensor_type == "virtual_gps") {
        sensor = std::make_shared<VirtualGPS>();
    } else if (sensor_type == "virtual_lidar") {
        sensor = std::make_shared<VirtualLidar>();
    } else {
        RCLCPP_ERROR(node->get_logger(), "Invalid sensor type: %s", sensor_type.c_str());
        RCLCPP_INFO(node->get_logger(), "Available sensor types: usb_camera, virtual_camera, virtual_gps, virtual_lidar");
        rclcpp::shutdown();
        return 1;
    }
    
    sensor->setNodeHandle(node);
    
    if (!frame_id.empty()) {
        sensor->setFrameId(frame_id);
    }
    if (!topic_name.empty()) {
        sensor->setTopicName(topic_name);
    }
    
    sensor->setMaxReconnectAttempts(max_reconnect_attempts);
    sensor->setReconnectInterval(reconnect_interval_ms);
    
    if (!sensor->initialize()) {
        RCLCPP_ERROR(node->get_logger(), "Failed to initialize sensor: %s", sensor_type.c_str());
        rclcpp::shutdown();
        return 1;
    }
    
    if (sensor_type == "usb_camera") {
        auto camera = std::dynamic_pointer_cast<UsbCamera>(sensor);
        if (camera) {
            camera->createPublisher();
            camera->start();
            camera->setupTimer();
        }
    } else if (sensor_type == "virtual_camera") {
        auto camera = std::dynamic_pointer_cast<VirtualCamera>(sensor);
        if (camera) {
            camera->createPublisher();
            camera->start();
            camera->setupTimer();
        }
    } else if (sensor_type == "virtual_lidar") {
        auto lidar = std::dynamic_pointer_cast<VirtualLidar>(sensor);
        if (lidar) {
            lidar->createPublisher();
            lidar->start();
            lidar->setupTimer();
        }
    } else if (sensor_type == "virtual_gps") {
        auto gps = std::dynamic_pointer_cast<VirtualGPS>(sensor);
        if (gps) {
            gps->createPublisher();
            gps->start();
            gps->setupTimer();
        }
    }
    
    RCLCPP_INFO(node->get_logger(), "Sensor %s initialized and started", sensor->getSensorName().c_str());
    RCLCPP_INFO(node->get_logger(), "  - Frame ID: %s", sensor->getFrameId().c_str());
    RCLCPP_INFO(node->get_logger(), "  - Topic: %s", sensor->getTopicName().c_str());
    
    rclcpp::spin(node);
    
    sensor->stop();
    rclcpp::shutdown();
    return 0;
}

#include "sensor/SensorFactory.h"

int main(int argc, char * argv[]) {
  rclcpp::init(argc, argv);
  
  std::string sensor_type = "virtual_camera"; // Default sensor type
  
  // Check if sensor type is provided as command-line argument
  if (argc > 1) {
    sensor_type = argv[1];
  }
  
  // Create sensor node using factory
  auto node = SensorFactory::createSensor(sensor_type);
  
  if (!node) {
    RCLCPP_ERROR(rclcpp::get_logger("sensor_node"), "Invalid sensor type: %s", sensor_type.c_str());
    RCLCPP_INFO(rclcpp::get_logger("sensor_node"), "Available sensor types: usb_camera, virtual_camera, virtual_gps, virtual_lidar");
    rclcpp::shutdown();
    return 1;
  }
  
  RCLCPP_INFO(rclcpp::get_logger("sensor_node"), "Starting %s node", sensor_type.c_str());
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
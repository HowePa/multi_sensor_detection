cmake_minimum_required(VERSION 3.8)
project(sensor)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)

# Include directories
include_directories(
  include
)

# Sensor library
add_library(sensor_lib
  src/BaseSensor.cpp
  src/BaseCamera.cpp
  src/BaseGPS.cpp
  src/BaseLidar.cpp
  src/UsbCameraNode.cpp
  src/VirtualCameraNode.cpp
  src/VirtualGPSNode.cpp
  src/VirtualLidarNode.cpp
  src/SensorFactory.cpp
)
ament_target_dependencies(sensor_lib rclcpp sensor_msgs diagnostic_msgs)

# Unified sensor node executable
add_executable(sensor_node src/sensor_node_main.cpp)
ament_target_dependencies(sensor_node rclcpp sensor_msgs diagnostic_msgs)
target_link_libraries(sensor_node sensor_lib)

# Install executables
install(TARGETS
  sensor_node
  sensor_lib
  DESTINATION lib/${PROJECT_NAME}
)

# Install launch files
install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

# Install config files
install(DIRECTORY
  config
  DESTINATION share/${PROJECT_NAME}
)

# Install header files
install(DIRECTORY
  include/
  DESTINATION include/${PROJECT_NAME}
)

ament_package()

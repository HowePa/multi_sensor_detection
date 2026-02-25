cmake_minimum_required(VERSION 3.8)
project(sensor)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(CURL REQUIRED)

include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
  ${CURL_INCLUDE_DIRS}
)

add_library(sensor_lib
  src/BaseSensor.cpp
  src/BaseCamera.cpp
  src/BaseGPS.cpp
  src/BaseLidar.cpp
  src/UsbCamera.cpp
  src/VirtualCamera.cpp
  src/VirtualGPS.cpp
  src/VirtualLidar.cpp
  src/SensorFactory.cpp
)
ament_target_dependencies(sensor_lib rclcpp sensor_msgs diagnostic_msgs cv_bridge)
target_link_libraries(sensor_lib ${OpenCV_LIBRARIES} ${CURL_LIBRARIES})

add_executable(sensor_node src/sensor_node_main.cpp)
ament_target_dependencies(sensor_node rclcpp sensor_msgs diagnostic_msgs cv_bridge)
target_link_libraries(sensor_node sensor_lib ${OpenCV_LIBRARIES} ${CURL_LIBRARIES})

install(TARGETS
  sensor_node
  sensor_lib
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY
  config
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY
  include/
  DESTINATION include/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  
  include_directories(test)
  
  ament_add_gtest(test_sensor_base test/test_sensor_base.cpp)
  target_link_libraries(test_sensor_base sensor_lib)
  ament_target_dependencies(test_sensor_base rclcpp sensor_msgs)
  
  ament_add_gtest(test_virtual_camera test/test_virtual_camera.cpp)
  target_link_libraries(test_virtual_camera sensor_lib ${OpenCV_LIBRARIES})
  ament_target_dependencies(test_virtual_camera rclcpp sensor_msgs cv_bridge)
  
  ament_add_gtest(test_usb_camera test/test_usb_camera.cpp)
  target_link_libraries(test_usb_camera sensor_lib ${OpenCV_LIBRARIES})
  ament_target_dependencies(test_usb_camera rclcpp sensor_msgs cv_bridge)
  
  ament_add_gtest(test_usb_camera_fault test/test_usb_camera_fault.cpp)
  target_link_libraries(test_usb_camera_fault sensor_lib ${OpenCV_LIBRARIES})
  ament_target_dependencies(test_usb_camera_fault rclcpp sensor_msgs cv_bridge)
  
  ament_add_gtest(test_virtual_lidar test/test_virtual_lidar.cpp)
  target_link_libraries(test_virtual_lidar sensor_lib)
  ament_target_dependencies(test_virtual_lidar rclcpp sensor_msgs)
  
  ament_add_gtest(test_virtual_gps test/test_virtual_gps.cpp)
  target_link_libraries(test_virtual_gps sensor_lib)
  ament_target_dependencies(test_virtual_gps rclcpp sensor_msgs)
endif()

ament_package()

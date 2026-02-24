cmake_minimum_required(VERSION 3.8)
project(alert)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)

# Include directories
include_directories(include)

# Alert rule engine node
add_executable(alert_rule_engine_node src/alert_rule_engine_node.cpp)
ament_target_dependencies(alert_rule_engine_node rclcpp sensor_msgs vision_msgs yaml-cpp std_msgs diagnostic_msgs)
target_link_libraries(alert_rule_engine_node uuid)

# Install executables
install(TARGETS
  alert_rule_engine_node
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

ament_package()

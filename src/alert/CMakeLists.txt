cmake_minimum_required(VERSION 3.8)
project(alert)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(message REQUIRED)
find_package(std_srvs REQUIRED)
find_package(visualization_msgs REQUIRED)
find_package(yaml-cpp REQUIRED)

include_directories(
  include
)

add_library(rule_manager STATIC
  src/rule_manager.cpp
)
target_link_libraries(rule_manager yaml-cpp)
target_include_directories(rule_manager PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_executable(alert_rule_engine_node src/alert_rule_engine_node.cpp)
target_link_libraries(alert_rule_engine_node
  rule_manager
  uuid
)
ament_target_dependencies(alert_rule_engine_node
  rclcpp
  sensor_msgs
  vision_msgs
  std_msgs
  diagnostic_msgs
  message
  std_srvs
  visualization_msgs
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  
  ament_add_gtest(test_alert_engine test/test_alert_engine.cpp)
  target_link_libraries(test_alert_engine rule_manager yaml-cpp)
  ament_target_dependencies(test_alert_engine rclcpp message)
endif()

install(TARGETS
  rule_manager
  alert_rule_engine_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  include/
  DESTINATION include
)

install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY
  config
  DESTINATION share/${PROJECT_NAME}
)

ament_package()

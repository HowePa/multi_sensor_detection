cmake_minimum_required(VERSION 3.8)
project(coordinator)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(message_filters REQUIRED)
find_package(message REQUIRED)

include_directories(include)

add_library(coordinator_lib src/CoordinatorNode.cpp)
ament_target_dependencies(coordinator_lib 
  rclcpp 
  sensor_msgs 
  std_msgs 
  message_filters
  message
)

add_executable(coordinator_node src/main.cpp)
target_link_libraries(coordinator_node coordinator_lib)
ament_target_dependencies(coordinator_node 
  rclcpp 
  sensor_msgs 
  std_msgs 
  message_filters
  message
)

install(TARGETS
  coordinator_node
  coordinator_lib
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  include/
  DESTINATION include
)

install(DIRECTORY
  config
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  
  include_directories(test)
  
  ament_add_gtest(test_coordinator_node test/test_coordinator_node.cpp)
  target_link_libraries(test_coordinator_node coordinator_lib)
  ament_target_dependencies(test_coordinator_node 
    rclcpp 
    sensor_msgs 
    std_msgs 
    message_filters
    message
  )
  
  ament_add_gtest(test_sync_policy test/test_sync_policy.cpp)
  ament_target_dependencies(test_sync_policy 
    rclcpp 
    sensor_msgs 
    std_msgs 
    message_filters
    message
  )
endif()

ament_package()

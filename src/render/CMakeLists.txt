cmake_minimum_required(VERSION 3.8)
project(render)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)

# Include directories
include_directories(include)

# Visualization renderer node
add_executable(visualization_renderer_node src/visualization_renderer_node.cpp)
ament_target_dependencies(visualization_renderer_node rclcpp sensor_msgs vision_msgs std_msgs cv_bridge OpenCV)

# Explicitly link against system libcurl to avoid conda version conflict
target_link_libraries(visualization_renderer_node /lib/x86_64-linux-gnu/libcurl.so.4)

# Install executables
install(TARGETS
  visualization_renderer_node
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

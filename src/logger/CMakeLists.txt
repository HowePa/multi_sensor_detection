cmake_minimum_required(VERSION 3.8)
project(logger)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)

# Find SQLite3
find_package(SQLite3 REQUIRED)

# Include directories
include_directories(include ${SQLite3_INCLUDE_DIRS})

# Audit logger node
add_executable(audit_logger_node src/audit_logger_node.cpp)
ament_target_dependencies(audit_logger_node rclcpp sensor_msgs diagnostic_msgs cv_bridge OpenCV)
target_link_libraries(audit_logger_node crypto sqlite3 /lib/x86_64-linux-gnu/libcurl.so.4)

# Install executables
install(TARGETS
  audit_logger_node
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

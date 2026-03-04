cmake_minimum_required(VERSION 3.8)
project(logger)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(message REQUIRED)
find_package(std_srvs REQUIRED)
find_package(SQLite3 REQUIRED)

include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
)

add_library(database_manager STATIC
  src/database_manager.cpp
)
target_link_libraries(database_manager sqlite3 crypto uuid)
target_include_directories(database_manager PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_library(evidence_manager STATIC
  src/evidence_manager.cpp
)
target_link_libraries(evidence_manager crypto)
ament_target_dependencies(evidence_manager sensor_msgs cv_bridge)
target_include_directories(evidence_manager PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_library(log_rotator STATIC
  src/log_rotator.cpp
)
target_link_libraries(log_rotator database_manager evidence_manager)
target_include_directories(log_rotator PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_executable(audit_logger_node src/audit_logger_node.cpp)
target_link_libraries(audit_logger_node
  database_manager
  evidence_manager
  log_rotator
  crypto
  uuid
  curl
)
ament_target_dependencies(audit_logger_node
  rclcpp
  sensor_msgs
  diagnostic_msgs
  cv_bridge
  OpenCV
  message
  std_srvs
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  
  ament_add_gtest(test_logger test/test_logger.cpp)
  target_link_libraries(test_logger database_manager evidence_manager crypto curl)
  ament_target_dependencies(test_logger rclcpp message)
endif()

install(TARGETS
  database_manager
  evidence_manager
  log_rotator
  audit_logger_node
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

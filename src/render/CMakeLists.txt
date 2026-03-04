cmake_minimum_required(VERSION 3.8)
project(render)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(message REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(CURL REQUIRED)

include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
)

add_library(base_renderer STATIC
  src/base_renderer.cpp
)
ament_target_dependencies(base_renderer rclcpp cv_bridge sensor_msgs message OpenCV)
target_include_directories(base_renderer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_library(detection_renderer STATIC
  src/detection_renderer.cpp
)
target_link_libraries(detection_renderer base_renderer)
ament_target_dependencies(detection_renderer vision_msgs message OpenCV)
target_include_directories(detection_renderer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_library(pose_renderer STATIC
  src/pose_renderer.cpp
)
target_link_libraries(pose_renderer base_renderer)
ament_target_dependencies(pose_renderer message OpenCV)
target_include_directories(pose_renderer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_library(overlay_renderer STATIC
  src/overlay_renderer.cpp
)
target_link_libraries(overlay_renderer base_renderer)
ament_target_dependencies(overlay_renderer sensor_msgs message diagnostic_msgs OpenCV)
target_include_directories(overlay_renderer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_library(roi_renderer STATIC
  src/roi_renderer.cpp
)
target_link_libraries(roi_renderer base_renderer)
ament_target_dependencies(roi_renderer OpenCV)
target_include_directories(roi_renderer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_library(renderer_manager STATIC
  src/renderer_manager.cpp
)
target_link_libraries(renderer_manager
  base_renderer
  detection_renderer
  pose_renderer
  overlay_renderer
  roi_renderer
)
ament_target_dependencies(renderer_manager rclcpp OpenCV)
target_include_directories(renderer_manager PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

add_executable(visualization_renderer_node src/visualization_renderer_node.cpp)
target_link_libraries(visualization_renderer_node
  renderer_manager
  yaml-cpp
  CURL::libcurl
)
ament_target_dependencies(visualization_renderer_node
  rclcpp
  sensor_msgs
  vision_msgs
  message
  diagnostic_msgs
  cv_bridge
  OpenCV
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  
  ament_add_gtest(test_renderer test/test_renderer.cpp)
  target_link_libraries(test_renderer
    base_renderer
    detection_renderer
    pose_renderer
    overlay_renderer
    roi_renderer
    renderer_manager
  )
  ament_target_dependencies(test_renderer rclcpp message OpenCV)
endif()

install(TARGETS
  base_renderer
  detection_renderer
  pose_renderer
  overlay_renderer
  roi_renderer
  renderer_manager
  visualization_renderer_node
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

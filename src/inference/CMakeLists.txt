cmake_minimum_required(VERSION 3.8)
project(inference)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(message REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "srv/SwitchModel.srv"
  DEPENDENCIES std_msgs
)

ament_export_dependencies(rosidl_default_runtime)

include_directories(include)

add_library(inference_lib SHARED
  src/InferenceNode.cpp 
  src/Yolov26mPoseModel.cpp 
  src/YOLOv8DetModel.cpp
)

ament_target_dependencies(inference_lib 
  rclcpp 
  sensor_msgs 
  vision_msgs 
  cv_bridge 
  OpenCV
  message
)

rosidl_target_interfaces(inference_lib ${PROJECT_NAME} "rosidl_typesupport_cpp")

target_link_libraries(inference_lib /lib/x86_64-linux-gnu/libcurl.so.4)

add_executable(inference_main src/inference_main.cpp)

target_link_libraries(inference_main inference_lib)

install(TARGETS inference_lib
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(TARGETS inference_main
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

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  
  include_directories(test)
  
  ament_add_gtest(test_model_factory test/test_model_factory.cpp)
  target_link_libraries(test_model_factory inference_lib)
  ament_target_dependencies(test_model_factory rclcpp OpenCV)
  
  ament_add_gtest(test_infer_result test/test_infer_result.cpp)
  target_link_libraries(test_infer_result inference_lib)
  ament_target_dependencies(test_infer_result rclcpp OpenCV)
  
  ament_add_gtest(test_yolov26m_pose_model test/test_yolov26m_pose_model.cpp)
  target_link_libraries(test_yolov26m_pose_model inference_lib)
  ament_target_dependencies(test_yolov26m_pose_model rclcpp OpenCV message)
  
  ament_add_gtest(test_inference_node test/test_inference_node.cpp)
  target_link_libraries(test_inference_node inference_lib)
  ament_target_dependencies(test_inference_node 
    rclcpp 
    sensor_msgs 
    vision_msgs 
    cv_bridge 
    OpenCV 
    message
  )
  
  ament_add_gtest(test_switch_model_service test/test_switch_model_service.cpp)
  target_link_libraries(test_switch_model_service inference_lib)
  ament_target_dependencies(test_switch_model_service 
    rclcpp 
    sensor_msgs 
    vision_msgs 
    cv_bridge 
    OpenCV 
    message
  )
endif()

ament_package()

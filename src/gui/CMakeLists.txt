cmake_minimum_required(VERSION 3.8)
project(gui)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(message REQUIRED)
find_package(inference REQUIRED)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Network)

find_package(OpenCV REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(yaml-cpp REQUIRED)

set(QT_RESOURCES
  resources/resources.qrc
)

set(QT_STYLES
  resources/styles/dark.qss
)

set(CORE_HEADERS
  include/gui/core/RosBridge.hpp
  include/gui/core/ConfigManager.hpp
  include/gui/core/SoundPlayer.hpp
  include/gui/core/NodeManager.hpp
  include/gui/core/NodeConfigManager.hpp
  include/gui/core/ROSInterface.hpp
  include/gui/core/LaunchManager.hpp
)

set(CORE_SOURCES
  src/core/RosBridge.cpp
  src/core/ConfigManager.cpp
  src/core/SoundPlayer.cpp
  src/core/NodeManager.cpp
  src/core/NodeConfigManager.cpp
  src/core/ROSInterface.cpp
  src/core/LaunchManager.cpp
)

set(WIDGET_HEADERS
  include/gui/widgets/VideoWidget.hpp
  include/gui/widgets/AlertItemWidget.hpp
  include/gui/widgets/DetectionPanel.hpp
)

set(WIDGET_SOURCES
  src/widgets/VideoWidget.cpp
  src/widgets/AlertItemWidget.cpp
  src/widgets/DetectionPanel.cpp
)

set(MODULE_HEADERS
  include/gui/modules/MonitorModule.hpp
  include/gui/modules/AlertModule.hpp
  include/gui/modules/AuditLogModule.hpp
  include/gui/modules/StatsModule.hpp
  include/gui/modules/SettingsModule.hpp
)

set(MODULE_SOURCES
  src/modules/MonitorModule.cpp
  src/modules/AlertModule.cpp
  src/modules/AuditLogModule.cpp
  src/modules/StatsModule.cpp
  src/modules/SettingsModule.cpp
)

set(GUI_HEADERS
  include/gui/MainWindow.hpp
)

set(GUI_SOURCES
  src/main.cpp
  src/MainWindow.cpp
)

add_executable(gui_node
  ${GUI_HEADERS}
  ${GUI_SOURCES}
  ${CORE_HEADERS}
  ${CORE_SOURCES}
  ${WIDGET_HEADERS}
  ${WIDGET_SOURCES}
  ${MODULE_HEADERS}
  ${MODULE_SOURCES}
  ${QT_RESOURCES}
)

target_include_directories(gui_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
  ${Qt6Core_INCLUDE_DIRS}
  ${Qt6Widgets_INCLUDE_DIRS}
  ${Qt6Gui_INCLUDE_DIRS}
  ${Qt6Network_INCLUDE_DIRS}
  ${OpenCV_INCLUDE_DIRS}
  ${cv_bridge_INCLUDE_DIRS}
)

ament_target_dependencies(gui_node
  rclcpp
  std_msgs
  sensor_msgs
  vision_msgs
  diagnostic_msgs
  std_srvs
  cv_bridge
  message
  inference
)

target_link_libraries(gui_node
  Qt6::Core
  Qt6::Widgets
  Qt6::Gui
  Qt6::Network
  ${OpenCV_LIBRARIES}
  yaml-cpp
  curl
)

install(TARGETS gui_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY config
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY resources
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

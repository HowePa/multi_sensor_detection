cmake_minimum_required(VERSION 3.8)
project(gui)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(message REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Qt5 COMPONENTS Widgets Charts REQUIRED)

# Include directories
include_directories(include)

# GUI application
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MonitorModule.cpp
    src/StatsModule.cpp
    src/LogsModule.cpp
    src/SettingsModule.cpp
)

# Add QSS style file and resources
set(RESOURCES
    resource/style/nav_styles.qss
    gui_resources.qrc
)

# Use Qt's MOC to process files with Q_OBJECT macro
qt5_wrap_cpp(MOC_SOURCES
    include/gui/MainWindow.hpp
    include/gui/MonitorModule.hpp
    include/gui/StatsModule.hpp
    include/gui/LogsModule.hpp
    include/gui/SettingsModule.hpp
)

# Process Qt resources
qt5_add_resources(QRC_SOURCES gui_resources.qrc)

add_executable(gui_app ${SOURCES} ${MOC_SOURCES} ${QRC_SOURCES})
ament_target_dependencies(gui_app rclcpp sensor_msgs vision_msgs message cv_bridge OpenCV)
target_link_libraries(gui_app Qt5::Widgets Qt5::Charts)

# Include the generated MOC files
target_include_directories(gui_app PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

# Install executables
install(TARGETS
  gui_app
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()
# 嵌入式多传感器图像监测系统

## 项目概述

本项目为面向嵌入式场景的多传感器融合实时监测系统，集成多路摄像头、激光雷达、GPS定位模块，通过AI视觉模型实现目标实时检测，具备可视化展示、智能告警、审计日志全链路追溯能力，可广泛应用于车载感知、园区安防、工业巡检等嵌入式边缘计算场景。

## 核心技术栈

- ROS2 Humble Hawksbill LTS
- Qt 6.2+ LTS
- OpenCV 4.5+
- TensorRT 8.6+ / ONNX Runtime 1.15+
- SQLite3 3.37+
- CMake 3.16+
- C++17及以上

## 系统架构

系统采用分层解耦设计，从上到下分为5层：
1. **硬件层**：多路摄像头、激光雷达、GPS定位模块
2. **驱动适配层**：传感器驱动节点，负责硬件数据采集与标准化
3. **ROS2中间件层**：基于DDS的发布-订阅通信，时间同步机制，参数服务
4. **核心业务层**：数据协调同步、通用感知推理、可视化渲染、告警规则引擎、审计日志
5. **应用交互层**：Qt主控台GUI

## 核心功能模块

1. **sensor_hub**：传感器驱动包，支持多路摄像头、激光雷达、GPS数据采集
   - 每路摄像头对应独立节点，支持热插拔识别与状态监控
   - 标准化传感器数据发布，按设备ID唯一区分

2. **coordinator**：数据协调同步包，实现多传感器数据时间戳对齐
   - 基于ROS2 `message_filters`实现多源数据的近似时间同步
   - 动态创建同步组，支持任意数量传感器的同步适配
   - 实时监控同步成功率，异常时触发告警
   - 输出统一的 `SyncedSensorBundle` 消息，包含同步后的所有传感器数据

3. **perception_inference**：感知推理包，支持YOLO等主流视觉检测模型
   - 抽象推理引擎接口，适配TensorRT、ONNX Runtime等推理框架
   - 支持模型灵活替换，无需修改核心代码
   - 输出标准化的检测结果消息

4. **visualization_renderer**：可视化渲染包，实现检测结果叠加与传感器数据可视化
   - 支持检测框、类别标签、置信度、ROI区域、告警标识、GPS/雷达数据叠加
   - 与推理逻辑解耦，无需修改推理代码即可调整渲染样式

5. **alert_rule_engine**：告警规则引擎包，基于规则生成智能告警
   - 支持基于检测结果、设备状态的可配置告警规则
   - 支持多级告警分级（INFO、WARNING、ERROR、CRITICAL）
   - 支持告警防抖、重复告警抑制，避免告警风暴

6. **audit_logger**：审计日志包，实现告警事件持久化存储与证据管理
   - 采用SQLite3嵌入式数据库存储审计日志
   - 支持告警关联证据（抓拍图片、原始数据）的持久化
   - 实现日志轮转、哈希校验，保证日志不可篡改

7. **qt_main_station**：Qt主控台包，提供系统前端交互入口
   - 支持多路视频流实时渲染、检测结果叠加展示
   - 提供告警提示与管理、设备状态监控、审计日志查询
   - 支持系统配置管理与参数调整

## 快速开始

### 环境要求

- Ubuntu 22.04 LTS
- ROS2 Humble Hawksbill LTS
- OpenCV 4.5+
- SQLite3 3.37+
- CMake 3.16+
- C++17及以上

### 安装依赖

```bash
# 安装ROS2 Humble（如果未安装）
# 参考：https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debians.html

# 安装其他依赖
sudo apt update
sudo apt install -y \
    libopencv-dev \
    libsqlite3-dev \
    libssl-dev \
    libcurl4-openssl-dev \
    uuid-dev \
    qtbase5-dev \
    qtchooser \
    qt5-qmake \
    qtbase5-dev-tools \
    libqt5charts5-dev \
    ros-humble-vision-msgs \
    ros-humble-cv-bridge
```

### 编译系统

```bash
# 克隆仓库
cd /home/howepa
# 已经在multi_sensor_detection目录中

# 编译系统
colcon build

# 激活环境
source install/setup.bash
```

### 运行系统

```bash
# 一键启动全系统
ros2 launch system_bringup full_system.launch.py

# 或者分别启动各模块
# 启动传感器驱动
ros2 launch system_bringup sensor_bringup.launch.py

# 启动数据处理流水线
ros2 launch system_bringup pipeline_bringup.launch.py

# 启动告警与审计系统
ros2 launch system_bringup alert_audit_bringup.launch.py

# 启动GUI界面
ros2 run qt_main_station qt_main_station
```

## 配置说明

系统采用中心化配置设计，所有硬件、算法、业务参数均通过配置文件定义，位于 `src/system_bringup/config/` 目录：

1. **sensor_manifest.yaml**：硬件设备清单配置
   - 定义摄像头、激光雷达、GPS设备的详细参数
   - 支持设备热插拔、自动重连配置

2. **pipeline_manifest.yaml**：数据处理流水线配置
   - 定义同步组规则、推理任务参数、渲染规则
   - 支持模型类型、推理设备、预处理参数配置

3. **alert_rules.yaml**：告警规则配置
   - 定义告警触发条件、分级策略、防抖配置
   - 支持基于目标检测、设备状态、系统状态的规则匹配

4. **audit_config.yaml**：审计日志配置
   - 定义存储策略、轮转规则、证据管理配置
   - 支持数据安全配置，保证审计数据不可篡改

## 测试与验证

### 查看传感器数据

```bash
# 查看摄像头图像
ros2 topic echo /sensors/cam_front/image_raw

# 查看激光雷达数据
ros2 topic echo /sensors/lidar_main/points

# 查看GPS数据
ros2 topic echo /sensors/gps_primary/fix
```

### 查看检测结果

```bash
# 查看目标检测结果
ros2 topic echo /perception/primary_object_detection/detections

# 查看渲染后的图像
ros2 topic echo /visualization/cam_front/rendered_image
```

### 查看告警与审计

```bash
# 查看告警事件
ros2 topic echo /system/alerts

# 查看审计日志状态
ros2 topic echo /system/audit_status
```

## GUI界面使用指南

系统提供基于Qt6开发的可视化主控台界面，支持实时监控、数据统计、日志查询和系统配置功能。

### 主要功能模块

1. **视频实时渲染模块**：支持多路视频流实时渲染、检测结果叠加展示
2. **告警提示与管理模块**：分级告警弹窗、声音提示、告警列表展示
3. **设备状态监控模块**：设备运行状态、故障信息实时监控
4. **审计日志查询模块**：支持按关键词搜索日志，查看系统运行状态和告警记录
5. **系统配置管理模块**：支持参数配置修改、推理启停、设备控制等操作

### 使用说明

1. 启动GUI应用：`ros2 run qt_main_station qt_main_station`
2. 在左侧导航栏选择功能模块
3. 在监控预览模块，可以点击布局按钮切换画面布局
4. 在数据统计模块，可以查看系统运行数据和趋势
5. 在日志查询模块，可以输入关键词搜索特定日志
6. 在系统设置模块，可以修改系统配置并保存

## 扩展指南

### 新增传感器设备

1. 在 `sensor_manifest.yaml` 中新增设备配置，定义设备ID、类型、硬件参数
2. 若为已有类型设备，直接复用现有驱动节点，启动时自动加载配置
3. 若为新增类型设备，开发对应驱动节点，遵循标准化Topic发布数据
4. 在 `pipeline_manifest.yaml` 中更新同步组配置，将新设备加入同步组
5. 重启系统，完成设备接入

### 新增推理模型

1. 将模型转换为对应推理框架支持的格式（TensorRT engine/ONNX）
2. 在 `pipeline_manifest.yaml` 中新增/修改推理任务配置，定义模型类型、路径、参数
3. 若为已有框架的模型，直接复用现有推理引擎，启动时自动加载模型
4. 若为新增框架的模型，基于推理基类实现对应框架的适配子类，无需修改其他业务代码
5. 重启推理节点，完成模型替换

### 新增告警规则

在 `alert_rules.yaml` 中新增规则配置，定义规则ID、触发条件、告警参数，保存后通过ROS2参数服务动态更新，无需重启节点即可生效。

## 故障排查

1. **传感器连接问题**：检查设备路径是否正确，权限是否足够
2. **数据同步问题**：检查同步窗口配置，确保传感器数据帧率稳定
3. **推理性能问题**：调整模型输入尺寸、置信度阈值，或使用更轻量级模型
4. **存储问题**：检查磁盘空间，调整日志轮转配置
5. **CURL库冲突问题**：若遇到`undefined reference to curl_*@CURL_OPENSSL_4`错误，可能是conda环境中的libcurl与系统libcurl冲突导致，可通过以下方法解决：
   - 在对应包的CMakeLists.txt中添加：`target_link_libraries(target_name /lib/x86_64-linux-gnu/libcurl.so.4)`
   - 或暂时移除conda环境中的libcurl路径：`export LD_LIBRARY_PATH=/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH`

## 系统安全与可靠性

1. **节点异常容错与恢复**：基于ROS2 Lifecycle节点实现状态管理，异常自动重启
2. **数据容错处理**：数据校验、缓存、降级处理，保证核心功能正常运行
3. **审计日志安全**：SHA256哈希防篡改、权限控制、备份机制
4. **系统安全加固**：设备访问权限控制、网络安全加固、最小权限原则

## 许可证

Apache License 2.0
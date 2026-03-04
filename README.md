# 嵌入式多传感器图像监测系统

## 系统架构

### 节点功能

| 节点 | 功能 |
|------|------|
| **sensor** | 传感器驱动，采集摄像头、激光雷达、GPS数据 |
| **coordinator** | 多传感器数据时间同步，输出同步数据包 |
| **inference** | AI推理引擎，支持多任务并行推理（目标检测、姿态估计） |
| **render** | 可视化渲染，支持多通道独立渲染，叠加检测框、标签、告警信息 |
| **alert** | 告警规则引擎，基于检测结果生成告警 |
| **logger** | 审计日志，持久化告警事件与证据 |
| **gui** | Qt主控台，提供可视化交互界面 |

### 消息流转

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                              传感器层 (Sensor Layer)                          │
├─────────────────────────────────────────────────────────────────────────────┤
│  cam_front        cam_virtual_1      cam_virtual_2      lidar_virtual        │
│     │                  │                  │                │                 │
│     └──────────────────┴──────────────────┴────────────────┘                 │
│                                   │                                           │
│                    /sensors/cam_front/image_raw                               │
│                    /sensors/cam_virtual_1/image_raw                           │
│                    /sensors/cam_virtual_2/image_raw                           │
│                    /sensors/lidar_virtual/points                              │
│                    /sensors/gps_virtual/fix                                   │
└─────────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           同步层 (Sync Layer)                                 │
├─────────────────────────────────────────────────────────────────────────────┤
│                          CoordinatorNode                                      │
│  ┌─────────────────────────────────────────────────────────────────────┐    │
│  │ Sync Group: main_perception_group                                    │    │
│  │   - master_sensor: cam_front                                         │    │
│  │   - sync_sensors: [cam_front, cam_virtual_1, cam_virtual_2,          │    │
│  │                    lidar_virtual, gps_virtual]                       │    │
│  │   - sync_window: 50ms                                                │    │
│  └─────────────────────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────────────────────┘
                                    │
                    /pipeline/main_perception_group/synced_bundle
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           推理层 (Inference Layer)                            │
├─────────────────────────────────────────────────────────────────────────────┤
│                            InferenceNode                                      │
│  ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐          │
│  │ cam_front_det    │  │ cam_virtual_1_det│  │ cam_virtual_2_det│          │
│  │   (yolov26m)     │  │   (yolov26m)     │  │   (yolov26m)     │          │
│  └────────┬─────────┘  └────────┬─────────┘  └────────┬─────────┘          │
│           │                     │                     │                      │
└───────────┼─────────────────────┼─────────────────────┼──────────────────────┘
            │                     │                     │
            │ /perception/cam_front/detections          │
            │                     │ /perception/cam_virtual_1/detections
            │                     │                     │ /perception/cam_virtual_2/detections
            ▼                     ▼                     ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           渲染层 (Render Layer)                               │
├─────────────────────────────────────────────────────────────────────────────┤
│                       VisualizationRendererNode                               │
│  ┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐          │
│  │ Channel: cam_front│  │Channel:cam_virt_1│  │Channel:cam_virt_2│          │
│  │  image + infer   │  │  image + infer   │  │  image + infer   │          │
│  │      ↓ render    │  │      ↓ render    │  │      ↓ render    │          │
│  └────────┬─────────┘  └────────┬─────────┘  └────────┬─────────┘          │
│           │                     │                     │                      │
└───────────┼─────────────────────┼─────────────────────┼──────────────────────┘
            │                     │                     │
            │ /visualization/cam_front/rendered         │
            │                     │ /visualization/cam_virtual_1/rendered
            │                     │                     │ /visualization/cam_virtual_2/rendered
            ▼                     ▼                     ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           显示层 (Display Layer)                              │
├─────────────────────────────────────────────────────────────────────────────┤
│                              GUI (Qt)                                         │
│  ┌─────────────────────────────────────────────────────────────────────┐    │
│  │                         Multi-View Display                            │    │
│  │  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐                   │    │
│  │  │  cam_front  │  │ cam_virtual_1│  │ cam_virtual_2│                   │    │
│  │  │   (主视图)   │  │   (辅视图1)  │  │   (辅视图2)  │                   │    │
│  │  └─────────────┘  └─────────────┘  └─────────────┘                   │    │
│  └─────────────────────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                         告警与审计层 (Alert & Audit)                          │
├─────────────────────────────────────────────────────────────────────────────┤
│  ┌─────────────────┐                          ┌─────────────────┐           │
│  │  AlertNode      │◄── /perception/*/detections │  LoggerNode    │           │
│  │  (规则引擎)      │                          │  (审计日志)     │           │
│  └────────┬────────┘                          └─────────────────┘           │
│           │ /system/alerts                                                    │
│           ▼                                                                   │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 话题命名规范

| 类别 | 话题名称 | 说明 |
|------|----------|------|
| **传感器输入** | `/sensors/{camera_id}/image_raw` | 各摄像头原始图像 |
| | `/sensors/lidar_virtual/points` | 激光雷达点云 |
| | `/sensors/gps_virtual/fix` | GPS定位数据 |
| **同步输出** | `/pipeline/{group_name}/synced_bundle` | 同步后的传感器数据包 |
| **推理输出** | `/perception/{camera_id}/detections` | 各摄像头检测结果 |
| | `/perception/{camera_id}/debug_image` | 调试图像（可选） |
| **渲染输出** | `/visualization/{camera_id}/rendered` | 各摄像头渲染后图像 |
| **系统话题** | `/system/alerts` | 告警消息 |
| | `/system/sync_status` | 同步状态 |
| | `/system/renderer_status` | 渲染节点状态 |

## 依赖环境安装

### 系统要求

- Ubuntu 22.04 LTS
- ROS2 Humble Hawksbill LTS
- CMake 3.16+
- C++17

### 安装 ROS2 Humble

```bash
# 添加ROS2源
sudo apt update && sudo apt install -y curl gnupg lsb-release
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg
echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null

# 安装ROS2
sudo apt update
sudo apt install -y ros-humble-desktop
```

### 安装项目依赖

```bash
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
    ros-humble-cv-bridge \
    ros-humble-diagnostic-msgs \
    libyaml-cpp-dev
```

## QuickStart

### 编译

```bash
cd /home/howepa/multi_sensor_detection
colcon build
source install/setup.bash
```

### 运行

#### 方式一：一键启动全系统

```bash
# 启动所有节点（包括传感器、处理流水线、告警审计）
ros2 launch startup full_system.launch.py
```

#### 方式二：分模块启动

```bash
# 启动传感器
ros2 launch startup sensor_bringup.launch.py

# 启动数据处理流水线（coordinator + inference + render）
ros2 launch startup pipeline_bringup.launch.py

# 启动告警和审计
ros2 launch startup alert_audit_bringup.launch.py
```

#### 方式三：单独启动各节点

```bash
ros2 run sensor sensor_node
ros2 run coordinator coordinator_node
ros2 run inference inference_main
ros2 run render visualization_renderer_node
ros2 run alert alert_rule_engine_node
ros2 run logger audit_logger_node
```

### GUI 启动

GUI 是独立的 Qt 应用程序，需要在后台节点运行后单独启动。

#### 启动方式

```bash
# 方式一：使用 launch 文件启动（推荐）
ros2 launch gui gui.launch.py

# 方式二：指定自定义配置文件
ros2 launch gui gui.launch.py config:=/path/to/custom_gui_config.yaml

# 方式三：直接运行可执行文件
ros2 run gui gui_node --config /path/to/gui_config.yaml
```

#### GUI 功能模块

| 功能模块 | 说明 |
|---------|------|
| **监控** | 实时显示三路摄像头的渲染画面，包含检测框、标签、姿态骨架 |
| **告警** | 显示当前和历史告警事件，支持级别筛选 |
| **日志** | 审计日志查看和导出 |
| **统计** | 检测统计、帧率、告警数量等数据可视化 |
| **设置** | 系统参数配置 |

#### GUI 依赖的后台节点

GUI 需要以下后台节点运行才能正常工作：

- **render 节点**：提供多路渲染后的视频画面
  - `/visualization/cam_front/rendered`
  - `/visualization/cam_virtual_1/rendered`
  - `/visualization/cam_virtual_2/rendered`
- **alert 节点**：提供告警信息 (`/system/alerts`)
- **sensor 节点**：提供GPS数据 (`/sensors/gps_virtual/fix`)

### 使用自定义配置

系统支持通过命令行参数指定配置文件：

```bash
# 使用自定义传感器配置
ros2 launch startup sensor_bringup.launch.py \
    sensor_config:=/path/to/custom_sensor.yaml

# 使用自定义流水线配置
ros2 launch startup pipeline_bringup.launch.py \
    pipeline_config:=/path/to/custom_pipeline.yaml

# 使用自定义告警配置
ros2 launch startup alert_audit_bringup.launch.py \
    alert_config:=/path/to/custom_alert.yaml \
    audit_config:=/path/to/custom_audit.yaml

# 完整系统使用自定义配置
ros2 launch startup full_system.launch.py \
    sensor_config:=/path/to/custom_sensor.yaml \
    pipeline_config:=/path/to/custom_pipeline.yaml \
    alert_config:=/path/to/custom_alert.yaml \
    audit_config:=/path/to/custom_audit.yaml
```

配置文件模板位于 `src/startup/config/` 目录。

### 配置文件说明

#### pipeline_manifest.yaml

主要配置文件，包含三个核心配置段：

```yaml
pipeline:
  ros__parameters:
    # 同步组配置 - 定义传感器数据同步策略
    sync_groups:
      - name: "main_perception_group"
        master_sensor: "cam_front"
        sync_sensors: ["cam_front", "cam_virtual_1", "cam_virtual_2", ...]
        
    # 推理任务配置 - 每个任务对应一个摄像头
    inference_tasks:
      - name: "cam_front_detection"
        input_camera_id: "cam_front"
        model:
          type: "yolov26m_pose"
          model_path: "/path/to/model.pt"
          device: "GPU"
          confidence_threshold: 0.5
          
    # 渲染配置 - 多通道独立渲染
    visualization:
      render_channels:
        - camera_id: "cam_front"
          image_topic: "/sensors/cam_front/image_raw"
          inference_topic: "/perception/cam_front/detections"
          output_topic: "/visualization/cam_front/rendered"
```

#### gui_config.yaml

GUI 配置文件，定义视频通道和话题订阅：

```yaml
# 视频通道配置 - 支持多路摄像头显示
video_channels:
  - camera_id: "cam_front"
    name: "前置摄像头"
    resolution: "1080p"
    fps: 30
    rendered_topic: "/visualization/cam_front/rendered"
    inference_topic: "/perception/cam_front/detections"
    enabled: true
    
  - camera_id: "cam_virtual_1"
    name: "虚拟摄像头1"
    resolution: "720p"
    fps: 30
    rendered_topic: "/visualization/cam_virtual_1/rendered"
    inference_topic: "/perception/cam_virtual_1/detections"
    enabled: true

# 系统话题配置
topics:
  sync_status: "/system/sync_status"
  gps: "/sensors/gps_virtual/fix"
  alerts: "/system/alerts"
```

### 验证

```bash
# 查看传感器数据
ros2 topic echo /sensors/cam_front/image_raw

# 查看同步数据包
ros2 topic echo /pipeline/main_perception_group/synced_bundle

# 查看各摄像头检测结果
ros2 topic echo /perception/cam_front/detections
ros2 topic echo /perception/cam_virtual_1/detections
ros2 topic echo /perception/cam_virtual_2/detections

# 查看各路渲染输出
ros2 topic echo /visualization/cam_front/rendered
ros2 topic echo /visualization/cam_virtual_1/rendered
ros2 topic echo /visualization/cam_virtual_2/rendered

# 查看告警
ros2 topic echo /system/alerts

# 查看所有活跃节点
ros2 node list

# 查看所有话题
ros2 topic list

# 查看节点详细信息
ros2 node info /inference_node
ros2 node info /visualization_renderer_node
```

## 系统特性

### 多传感器同步

- 支持多摄像头、激光雷达、GPS数据的时间同步
- 可配置同步窗口和最大丢帧率
- 输出统一的 `SyncedSensorBundle` 消息

### 多任务推理

- 单节点支持多任务并行推理
- 每个任务可配置独立模型和参数
- 支持目标检测 (yolov8_det) 和姿态估计 (yolov26m_pose)

### 多通道渲染

- 支持多路摄像头独立渲染
- 共享渲染器实例，节省资源
- 每路独立 FPS 统计

### 多路视频显示

- GUI 支持三路摄像头同时显示
- 配置驱动，易于扩展
- 支持全景/单路视图切换

### 可扩展性

- 通过配置文件灵活添加/删除摄像头
- 支持动态启用/禁用各模块
- 向后兼容单摄像头配置

## 项目结构

```
multi_sensor_detection/
├── src/
│   ├── sensor/          # 传感器驱动
│   ├── coordinator/     # 数据同步
│   ├── inference/       # AI推理
│   ├── render/          # 可视化渲染
│   ├── alert/           # 告警规则引擎
│   ├── logger/          # 审计日志
│   ├── gui/             # Qt主控台
│   │   ├── config/      # GUI配置
│   │   ├── launch/      # GUI启动文件
│   │   ├── resources/   # 图标、样式
│   │   └── src/         # 源代码
│   │       ├── core/    # 核心模块（ROS桥接、配置管理）
│   │       ├── modules/ # 功能模块（监控、告警、日志、统计、设置）
│   │       └── widgets/ # UI组件
│   ├── startup/         # 系统启动
│   │   ├── config/      # 配置文件
│   │   └── launch/      # 启动文件
│   └── message/         # 自定义消息
├── README.md
└── install/             # 编译输出
```

# 传感器模块

本目录包含多传感器检测系统的传感器模块实现。该模块为不同类型的传感器提供统一接口，并实现了工厂模式用于创建传感器节点。

## 代码结构

```
src/sensor/
├── include/
│   └── sensor/                # 头文件
│       ├── BaseSensor.h        # 所有传感器的基类
│       ├── BaseCamera.h        # 相机传感器的基类
│       ├── BaseGPS.h           # GPS传感器的基类
│       ├── BaseLidar.h         # LiDAR传感器的基类
│       ├── UsbCameraNode.h     # USB相机节点实现
│       ├── VirtualCameraNode.h # 虚拟相机节点实现
│       ├── VirtualGPSNode.h    # 虚拟GPS节点实现
│       ├── VirtualLidarNode.h  # 虚拟LiDAR节点实现
│       └── SensorFactory.h     # 用于创建传感器节点的工厂类
├── src/
│   ├── BaseSensor.cpp          # 基传感器实现
│   ├── BaseCamera.cpp          # 基相机实现
│   ├── BaseGPS.cpp             # 基GPS实现
│   ├── BaseLidar.cpp           # 基LiDAR实现
│   ├── UsbCameraNode.cpp       # USB相机节点实现
│   ├── VirtualCameraNode.cpp   # 虚拟相机节点实现
│   ├── VirtualGPSNode.cpp      # 虚拟GPS节点实现
│   ├── VirtualLidarNode.cpp    # 虚拟LiDAR节点实现
│   ├── SensorFactory.cpp       # 传感器工厂实现
│   └── sensor_node_main.cpp    # 统一的主入口点
├── CMakeLists.txt              # CMake构建配置
└── README.md                   # 本文档
```

## 架构

传感器模块遵循层次继承结构：

1. **BaseSensor** - 所有传感器类型的抽象基类
   - **BaseCamera** - 相机传感器的抽象基类
     - **UsbCameraNode** - 作为ROS 2节点的USB相机实现
     - **VirtualCameraNode** - 作为ROS 2节点的用于测试的虚拟相机实现
   - **BaseGPS** - GPS传感器的抽象基类
     - **VirtualGPSNode** - 作为ROS 2节点的用于测试的虚拟GPS实现
   - **BaseLidar** - LiDAR传感器的抽象基类
     - **VirtualLidarNode** - 作为ROS 2节点的用于测试的虚拟LiDAR实现

## 工厂模式

**SensorFactory** 类提供了工厂模式实现，用于创建传感器节点：

- 类型特定的创建方法（例如 `createUsbCamera()`）
- 通用的 `createSensor()` 方法，接受传感器类型字符串
- 返回ROS 2 Node智能指针，便于集成

## 统一主入口点

模块使用单个主入口点（`sensor_node_main.cpp`）：

- 接受传感器类型作为命令行参数
- 使用SensorFactory创建相应的传感器节点
- 初始化ROS 2并运行节点
- 为无效传感器类型提供错误处理

## 传感器配置

### USB相机配置

- **设备ID**：默认值为0，可通过构造函数参数指定
- **分辨率**：默认值为640x480，可通过 `setResolution()` 方法设置
- **话题**：发布图像数据到 `/usb_camera/image_raw` 话题

### 虚拟相机配置

- **分辨率**：默认值为640x480，可通过 `setResolution()` 方法设置
- **话题**：发布图像数据到 `/virtual_camera/image_raw` 话题

### 虚拟GPS配置

- **默认位置**：初始位置设置为北京坐标 (39.9042, 116.4074, 50.0)
- **默认速度**：10.0 m/s
- **默认航向**：90.0度（东）
- **话题**：发布GPS数据到 `/virtual_gps/fix` 话题

### 虚拟LiDAR配置

- **最大范围**：100.0米
- **点云数量**：360个点（每度一个点）
- **话题**：发布点云数据到 `/virtual_lidar/points` 话题

## 发布的话题

| 传感器类型 | 话题名称 | 消息类型 | 描述 |
|---------|---------|---------|------|
| USB相机 | `/usb_camera/image_raw` | `sensor_msgs/Image` | 原始图像数据 |
| 虚拟相机 | `/virtual_camera/image_raw` | `sensor_msgs/Image` | 虚拟原始图像数据 |
| 虚拟GPS | `/virtual_gps/fix` | `sensor_msgs/NavSatFix` | GPS定位数据 |
| 虚拟LiDAR | `/virtual_lidar/points` | `sensor_msgs/PointCloud2` | 3D点云数据 |

## 使用方法

要运行传感器节点，请使用统一的可执行文件并指定所需的传感器类型：

```bash
# 运行USB相机节点
ros2 run sensor_hub sensor_node usb_camera

# 运行虚拟相机节点
ros2 run sensor_hub sensor_node virtual_camera

# 运行虚拟GPS节点
ros2 run sensor_hub sensor_node virtual_gps

# 运行虚拟LiDAR节点
ros2 run sensor_hub sensor_node virtual_lidar
```
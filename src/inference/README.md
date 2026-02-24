# 推理节点 (Inference Node)

## 概述

推理节点是一个工业级的 ROS2 AI 推理节点，采用模块化架构设计，支持运行时模型切换。它为不同类型的 AI 模型（如目标检测、姿态估计）提供统一的接口，并允许在运行时切换模型而无需重启节点。

## 代码结构

### 目录结构

```
inference/
├── include/
│   └── inference/
│       ├── BaseModel.h           # 推理模型抽象基类
│       ├── InferResult.h          # 统一的推理结果结构体
│       ├── InferenceNode.h        # 主推理节点
│       ├── ModelFactory.h         # 创建模型实例的工厂
│       ├── Yolov26mPoseModel.h    # 姿态检测模型
│       └── YOLOv8DetModel.h       # 目标检测模型
├── src/
│   ├── InferenceNode.cpp         # InferenceNode 的实现
│   ├── Yolov26mPoseModel.cpp     # Yolov26mPoseModel 的实现
│   ├── YOLOv8DetModel.cpp        # YOLOv8DetModel 的实现
│   └── inference_main.cpp        # 主入口点
├── CMakeLists.txt                # 构建配置
├── package.xml                   # 包配置
└── README.md                     # 本文档
```

### 核心组件

1. **BaseModel** (`BaseModel.h`)
   - 所有推理模型的抽象基类
   - 定义模型加载、推理和卸载的统一接口
   - 确保模型切换对上层是透明的

2. **InferResult** (`InferResult.h`)
   - 统一的推理结果结构体
   - 所有结果类型的基类
   - 派生类：`PoseResult`（姿态估计）、`DetResult`（目标检测）

3. **ModelFactory** (`ModelFactory.h`)
   - 创建模型实例的工厂类
   - 根据模型类型字符串创建模型实例
   - 支持轻松扩展新模型

4. **InferenceNode** (`InferenceNode.h`/`InferenceNode.cpp`)
   - 主 ROS2 推理节点
   - 管理模型生命周期
   - 处理传感器数据订阅
   - 发布推理结果
   - 提供运行时模型切换功能

5. **模型实现**
   - `Yolov26mPoseModel`：姿态估计模型
   - `YOLOv8DetModel`：目标检测模型

## ROS2 话题

### 订阅的话题

- `/pipeline/main_perception_group/synced_bundle` (`system_interfaces::msg::SyncedSensorBundle`)
  - 包含相机图像的同步传感器数据
  - 可通过 `input_topic` 参数配置

### 发布的话题

- `/inference/result` (`vision_msgs::msg::Detection2DArray`)
  - 统一格式的推理结果
  - 可通过 `output_detections_topic` 参数配置

- `/inference/debug_image` (`sensor_msgs::msg::Image`)
  - 可视化推理结果的调试图像
  - 可通过 `output_debug_topic` 参数配置
  - 默认禁用，可通过 `enable_debug_output` 参数启用

## 运行时模型切换

推理节点通过 ROS2 服务支持运行时模型切换。服务定义如下：

### SwitchModel 服务

- 服务名称：`/inference/switch_model`
- 服务类型：`inference::srv::SwitchModel`
- 请求参数：
  - `model_type`：模型类型（例如 "yolov26m_pose"、"yolov8_det"）
  - `model_path`：模型文件路径
  - `device`：目标设备（例如 "CPU"、"GPU"、"TensorRT"）
- 响应：
  - `success`：模型切换是否成功
  - `message`：结果消息

### 使用示例

```bash
ros2 service call /inference/switch_model inference/srv/SwitchModel "{
  model_type: 'yolov8_det',
  model_path: '/path/to/model.onnx',
  device: 'GPU'
}"
```

## 配置

### 参数

| 参数 | 默认值 | 描述 |
|------|--------|------|
| `task_name` | "primary_object_detection" | 任务名称 |
| `input_topic` | "/pipeline/main_perception_group/synced_bundle" | 输入传感器数据话题 |
| `input_camera_id` | "cam_front" | 从同步数据中使用的相机 ID |
| `output_detections_topic` | "/inference/result" | 输出检测结果话题 |
| `output_debug_topic` | "/inference/debug_image" | 输出调试图像话题 |
| `enable_debug_output` | false | 启用调试图像输出 |
| `model.type` | "yolov26m_pose" | 默认模型类型 |
| `model.model_path` | "/opt/system/models/yolov26m_pose.engine" | 默认模型路径 |
| `model.device` | "GPU" | 默认设备 |
| `model.confidence_threshold` | 0.5 | 检测结果的置信度阈值 |

### 配置文件

配置文件位于 `config/` 目录。您可以创建自定义配置文件来覆盖默认参数。

## 依赖

### ROS2 包

- `rclcpp`
- `sensor_msgs`
- `vision_msgs`
- `system_interfaces`
- `cv_bridge`

### 外部库

- OpenCV
- CUDA（可选，用于 GPU 支持）
- TensorRT（可选，用于 TensorRT 支持）

## 构建和运行

### 构建

```bash
# 在工作空间根目录
colcon build --packages-select inference
```

### 运行

```bash
# 加载工作空间
source install/setup.bash

# 使用默认参数运行
ros2 run inference inference_main

# 使用自定义参数运行
ros2 run inference inference_main --ros-args \
  -p model.type:=yolov8_det \
  -p model.model_path:=/path/to/model.onnx \
  -p model.device:=CPU \
  -p enable_debug_output:=true
```

## 运行时模型切换示例

1. **启动默认模型的推理节点**：
   ```bash
   ros2 run inference inference_main --ros-args \
     -p model.type:=yolov26m_pose \
     -p model.model_path:=/path/to/yolov26m_pose.engine \
     -p model.device:=GPU
   ```

2. **切换到目标检测模型**：
   ```bash
   ros2 service call /inference/switch_model inference/srv/SwitchModel "{
     model_type: 'yolov8_det',
     model_path: '/path/to/yolov8_det.onnx',
     device: 'CPU'
   }"
   ```

3. **切换回姿态估计模型**：
   ```bash
   ros2 service call /inference/switch_model inference/srv/SwitchModel "{
     model_type: 'yolov26m_pose',
     model_path: '/path/to/yolov26m_pose.engine',
     device: 'GPU'
   }"
   ```

## 扩展节点

### 添加新模型

要添加新模型，请按照以下步骤操作：

1. **创建一个新的模型类**，继承自 `BaseModel`
2. **实现必要的方法**：`load()`、`infer()`、`unload()`、`get_model_type()`
3. **在 ModelFactory.h 中添加模型**：
   ```cpp
   static std::unique_ptr<BaseModel> create_model(const std::string& model_type) {
       if (model_type == "yolov26m_pose") {
           return std::make_unique<Yolov26mPoseModel>();
       } else if (model_type == "yolov8_det") {
           return std::make_unique<YOLOv8DetModel>();
       } else if (model_type == "new_model") {  // 在此处添加新模型
           return std::make_unique<NewModel>();
       } else {
           return nullptr;
       }
   }
   ```

### 添加新设备支持

要添加对新设备（如 NPU）的支持，请修改模型类中的 `load()` 方法以处理新的设备类型。

## 线程安全

推理节点是线程安全的，通过互斥锁保护模型切换和推理操作。这确保了模型切换不会干扰正在进行的推理操作。

## 资源管理

节点正确管理资源，包括：
- 切换前卸载模型以释放内存/GPU 内存
- 正确处理模型加载失败的情况
- 如果切换失败，回退到之前的模型

## 故障排除

### 常见问题

1. **模型加载失败**：
   - 检查模型路径
   - 确保设备受支持
   - 验证模型格式是否正确

2. **推理失败**：
   - 检查模型是否已加载
   - 验证输入图像格式
   - 检查设备内存可用性

3. **服务调用失败**：
   - 确保服务正在运行
   - 检查服务名称
   - 验证请求参数

## 许可证

Apache License 2.0

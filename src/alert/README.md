# Alert Rule Engine

告警规则引擎模块，用于基于检测结果和传感器状态生成告警。

## 功能特性

- 基于YAML配置文件的规则管理
- 支持目标检测、设备状态、同步状态等多种告警源
- ROI区域检测
- 重复告警抑制
- ROI可视化标记发布
- 运行时动态启用/禁用

## 快速开始

### 启动节点

```bash
# 使用默认配置启动
ros2 launch alert alert.launch.py

# 使用自定义配置文件
ros2 launch alert alert.launch.py config_file:=/path/to/custom_rules.yaml

# 禁用ROI可视化
ros2 launch alert alert.launch.py publish_roi_markers:=false
```

### Launch参数

| 参数名 | 默认值 | 说明 |
|--------|--------|------|
| `config_file` | `alert_rules.yaml` | 规则配置文件路径 |
| `enable_alert` | `true` | 是否启用告警生成 |
| `suppress_repeat_alert` | `true` | 是否抑制重复告警 |
| `repeat_alert_interval_s` | `60` | 重复告警抑制间隔(秒) |
| `publish_roi_markers` | `true` | 是否发布ROI可视化标记 |

## 添加告警规则

### 规则配置文件

告警规则定义在 `config/alert_rules.yaml` 文件中。

### 规则字段说明

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| `id` | string | ✅ | 规则唯一标识符 |
| `enabled` | bool | ✅ | 是否启用该规则 |
| `description` | string | ✅ | 规则描述 |
| `source_task` | string | ❌ | 来源任务名称（检测类规则必填） |
| `source_sensor` | string | ❌ | 来源传感器ID |
| `class_name` | string | ❌ | 目标类别名称 |
| `min_confidence` | float | ❌ | 最小置信度阈值 (0.0-1.0) |
| `roi` | [int, int, int, int] | ❌ | ROI区域 [x, y, width, height] |
| `min_target_count` | int | ❌ | 触发告警的最小目标数量 |
| `alert_level` | string | ✅ | 告警级别: INFO/WARNING/ERROR/CRITICAL |
| `alert_category` | string | ✅ | 告警类别 |
| `capture_evidence` | bool | ❌ | 是否捕获证据 |
| `alert_description` | string | ✅ | 告警详细描述 |

### 告警级别

| 级别 | 值 | 说明 |
|------|-----|------|
| `INFO` | 0 | 信息级别 |
| `WARNING` | 1 | 警告级别 |
| `ERROR` | 2 | 错误级别 |
| `CRITICAL` | 3 | 严重级别 |

### 示例规则

#### 1. 人员入侵检测（带ROI）

```yaml
- id: "rule_person_intrusion"
  enabled: true
  description: "检测到人员入侵警戒区域"
  source_task: "primary_object_detection"
  source_sensor: "cam_front"
  class_name: "person"
  min_confidence: 0.7
  roi: [200, 200, 1520, 680]  # x, y, width, height
  min_target_count: 1
  alert_level: "ERROR"
  alert_category: "INTRUSION"
  capture_evidence: true
  alert_description: "前端摄像头检测到人员进入警戒区域"
```

#### 2. 车辆检测（全画面）

```yaml
- id: "rule_car_detection"
  enabled: true
  description: "检测到车辆"
  source_task: "primary_object_detection"
  source_sensor: "cam_front"
  class_name: "car"
  min_confidence: 0.8
  min_target_count: 1
  alert_level: "INFO"
  alert_category: "VEHICLE"
  capture_evidence: false
  alert_description: "前端摄像头检测到车辆"
```

#### 3. 多人聚集检测

```yaml
- id: "rule_multi_person"
  enabled: true
  description: "检测到多人聚集"
  source_task: "primary_object_detection"
  source_sensor: "cam_front"
  class_name: "person"
  min_confidence: 0.6
  roi: [100, 100, 1720, 880]
  min_target_count: 3  # 3人以上触发
  alert_level: "WARNING"
  alert_category: "CROWD"
  capture_evidence: true
  alert_description: "前端摄像头检测到多人聚集，请注意"
```

#### 4. 设备离线告警（系统类规则）

```yaml
- id: "rule_camera_offline"
  enabled: true
  description: "摄像头设备离线"
  source_task: ""  # 系统类规则无需指定
  source_sensor: ""
  class_name: ""
  min_confidence: 0.0
  min_target_count: 0
  alert_level: "CRITICAL"
  alert_category: "DEVICE_FAULT"
  capture_evidence: false
  alert_description: "摄像头设备连接异常，已离线"
```

## ROI区域说明

ROI (Region of Interest) 用于限定检测区域：

- 格式: `[x, y, width, height]`
- `x, y`: 区域左上角坐标
- `width, height`: 区域宽高
- 目标边界框完全在ROI内才触发告警

### ROI可视化

启用 `publish_roi_markers:=true` 后，节点会发布ROI标记到 `/visualization/alert_rois` topic，可在RViz中可视化查看。

颜色对应告警级别：
- 🔴 CRITICAL: 红色
- 🟠 ERROR: 橙色
- 🟡 WARNING: 黄色
- 🟢 INFO: 绿色

## 订阅的Topic

| Topic | 消息类型 | 说明 |
|-------|----------|------|
| `/perception/primary_object_detection/detections` | `message/msg/InferenceResult` | 推理结果 |
| `/system/device_status` | `diagnostic_msgs/msg/DiagnosticArray` | 设备状态 |
| `/system/sync_status` | `std_msgs/msg/Bool` | 同步状态 |

## 发布的Topic

| Topic | 消息类型 | 说明 |
|-------|----------|------|
| `/system/alerts` | `message/msg/Alert` | 单条告警 |
| `/system/alerts_array` | `message/msg/AlertArray` | 告警数组 |
| `/visualization/alert_rois` | `visualization_msgs/msg/MarkerArray` | ROI可视化标记 |

## 服务

| 服务 | 类型 | 说明 |
|------|------|------|
| `~/enable` | `std_srvs/srv/SetBool` | 启用/禁用告警引擎 |

### 使用示例

```bash
# 禁用告警
ros2 service call /alert_rule_engine_node/enable std_srvs/srv/SetBool "{data: false}"

# 启用告警
ros2 service call /alert_rule_engine_node/enable std_srvs/srv/SetBool "{data: true}"
```

## 告警消息结构

```msg
# message/msg/Alert
std_msgs/Header header
string alert_id              # UUID
uint8 level                  # 告警级别
string source_node           # 来源节点
string source_sensor_id      # 来源传感器
string category              # 告警类别
string description           # 告警描述
float32 confidence           # 置信度
bool has_evidence            # 是否有证据
string evidence_path         # 证据路径
```

## 扩展规则类型

如需添加新的告警规则类型，需要修改以下文件：

1. `include/alert/alert_types.hpp` - 添加新的规则字段
2. `src/rule_manager.cpp` - 更新YAML解析逻辑
3. `src/alert_rule_engine_node.cpp` - 添加新的处理逻辑

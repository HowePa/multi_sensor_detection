# Startup 包 - 系统启动编排

本包是多传感器检测系统的启动编排层，负责统一管理系统启动和配置。

## 目录结构

```
startup/
├── launch/                          # 启动文件
│   ├── config_loader.py             # 配置加载模块
│   ├── full_system.launch.py        # 完整系统启动入口
│   ├── sensor_bringup.launch.py     # 传感器启动
│   ├── pipeline_bringup.launch.py   # 数据处理流水线启动
│   └── alert_audit_bringup.launch.py # 告警审计启动
└── config/                          # 配置文件
    ├── sensor_manifest.yaml         # 传感器配置
    ├── pipeline_manifest.yaml       # 流水线配置
    ├── alert_rules.yaml             # 告警规则配置
    └── audit_config.yaml            # 审计日志配置
```

## 快速启动

### 启动完整系统

```bash
ros2 launch startup full_system.launch.py
```

### 启动单个子系统

```bash
# 仅启动传感器
ros2 launch startup sensor_bringup.launch.py

# 仅启动数据处理流水线
ros2 launch startup pipeline_bringup.launch.py

# 仅启动告警和审计
ros2 launch startup alert_audit_bringup.launch.py
```

## 使用自定义配置文件

所有启动文件都支持通过命令行参数指定配置文件路径：

### 完整系统自定义配置

```bash
ros2 launch startup full_system.launch.py \
    sensor_config:=/path/to/custom_sensor.yaml \
    pipeline_config:=/path/to/custom_pipeline.yaml \
    alert_config:=/path/to/custom_alert.yaml \
    audit_config:=/path/to/custom_audit.yaml
```

### 单个子系统自定义配置

```bash
# 传感器自定义配置
ros2 launch startup sensor_bringup.launch.py \
    sensor_config:=/home/user/my_sensor.yaml

# 流水线自定义配置
ros2 launch startup pipeline_bringup.launch.py \
    pipeline_config:=/home/user/my_pipeline.yaml

# 告警审计自定义配置
ros2 launch startup alert_audit_bringup.launch.py \
    alert_config:=/home/user/my_alert.yaml \
    audit_config:=/home/user/my_audit.yaml
```

### 查看可用参数

```bash
ros2 launch startup full_system.launch.py --show-args
```

## 配置文件说明

### sensor_manifest.yaml - 传感器配置

定义系统中所有传感器的参数：

| 配置项 | 说明 |
|--------|------|
| `cameras` | 摄像头列表，包含设备路径、分辨率、帧率等 |
| `lidars` | 激光雷达列表，包含连接方式、IP地址等 |
| `gps` | GPS接收器列表，包含串口路径、波特率等 |

### pipeline_manifest.yaml - 流水线配置

定义数据处理流水线的参数：

| 配置项 | 说明 |
|--------|------|
| `sync_groups` | 同步组配置，用于多传感器时间对齐 |
| `inference_tasks` | AI推理任务配置，包含模型路径、阈值等 |
| `visualization` | 可视化渲染配置，包含检测框、标签等样式 |

### alert_rules.yaml - 告警规则配置

定义告警规则引擎的参数：

| 配置项 | 说明 |
|--------|------|
| `global` | 全局配置，如防抖、重复告警抑制 |
| `rules` | 告警规则列表，包含触发条件和告警级别 |

### audit_config.yaml - 审计日志配置

定义审计日志系统的参数：

| 配置项 | 说明 |
|--------|------|
| `storage` | 存储配置，如数据库路径、证据格式 |
| `rotation` | 日志轮转配置，如保留天数、最大空间 |
| `security` | 安全配置，如哈希校验、只读模式 |

## 系统架构

```
┌─────────────────────────────────────────────────────────────────┐
│                    full_system.launch.py                        │
└───────────────────────────────┬─────────────────────────────────┘
                                │
        ┌───────────────────────┼───────────────────────┐
        │                       │                       │
        ▼                       ▼                       ▼
┌───────────────┐     ┌─────────────────┐     ┌─────────────────┐
│ sensor_bringup│     │pipeline_bringup │     │alert_audit      │
│   .launch.py  │     │  .launch.py     │     │_bringup.launch.py│
└───────┬───────┘     └────────┬────────┘     └────────┬────────┘
        │                      │                       │
        ▼                      ▼                       ▼
┌───────────────┐     ┌─────────────────┐     ┌─────────────────┐
│  sensor_node  │     │coordinator_node │     │alert_rule_engine│
│               │────▶│inference_node   │────▶│_node            │
│               │     │render_node      │     │audit_logger_node│
└───────────────┘     └─────────────────┘     └─────────────────┘
```

## 话题说明

| 话题 | 类型 | 发布者 | 说明 |
|------|------|--------|------|
| `/sensors/{sensor_id}/image_raw` | sensor_msgs/Image | sensor_node | 原始摄像头图像 |
| `/sensors/{sensor_id}/points` | sensor_msgs/PointCloud2 | sensor_node | 激光雷达点云 |
| `/sensors/{sensor_id}/fix` | sensor_msgs/NavSatFix | sensor_node | GPS定位数据 |
| `/pipeline/{group}/synced_bundle` | SyncedSensorBundle | coordinator_node | 同步数据包 |
| `/perception/{task}/detections` | InferenceResult | inference_node | 检测结果 |
| `/visualization/rendered_image` | sensor_msgs/Image | render_node | 渲染后图像 |
| `/alerts` | Alert | alert_rule_engine_node | 告警消息 |

## 注意事项

1. **配置文件路径**: 默认配置文件位于 `config/` 目录，可通过命令行参数覆盖
2. **设备路径**: 确保传感器设备路径正确（如 `/dev/video0`、`/dev/ttyUSB0`）
3. **模型文件**: 确保 AI 模型文件存在于配置指定的路径
4. **存储目录**: 确保审计日志的存储目录存在且有写入权限

## 故障排查

### 传感器无法启动

```bash
# 检查设备是否存在
ls -la /dev/video*
ls -la /dev/ttyUSB*

# 检查设备权限
sudo chmod 666 /dev/video0
sudo chmod 666 /dev/ttyUSB0
```

### 配置文件加载失败

```bash
# 检查配置文件是否存在
ros2 launch startup sensor_bringup.launch.py --show-args

# 使用绝对路径指定配置文件
ros2 launch startup sensor_bringup.launch.py \
    sensor_config:=$(pwd)/src/startup/config/sensor_manifest.yaml
```

### 模型加载失败

```bash
# 检查模型文件是否存在
ls -la /opt/system/models/

# 如果模型不存在，需要先下载或转换模型
```

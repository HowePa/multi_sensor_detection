# Message Module

自定义 ROS2 消息定义。

## 消息列表

### Alert

告警消息，用于系统事件通知。

| 字段 | 类型 | 说明 |
|------|------|------|
| header | std_msgs/Header | 标准头信息 |
| alert_id | string | 告警唯一UUID |
| level | uint8 | 告警级别 |
| source_node | string | 来源节点 |
| source_sensor_id | string | 来源传感器ID |
| category | string | 告警类别 |
| description | string | 告警描述 |
| confidence | float32 | 置信度 |
| has_evidence | bool | 是否有证据 |
| evidence_path | string | 证据路径 |

**告警级别常量：**
- `LEVEL_INFO = 0` - 信息
- `LEVEL_WARNING = 1` - 警告
- `LEVEL_ERROR = 2` - 错误
- `LEVEL_CRITICAL = 3` - 严重

### AlertArray

告警数组消息，批量传输多个告警。

| 字段 | 类型 | 说明 |
|------|------|------|
| header | std_msgs/Header | 标准头信息 |
| alerts | Alert[] | 告警列表 |
| total_count | uint32 | 总数量 |

### Pose2D

2D姿态估计消息，用于人体关键点检测。

| 字段 | 类型 | 说明 |
|------|------|------|
| header | std_msgs/Header | 标准头信息 |
| person_id | int32 | 人体ID |
| confidence | float32 | 整体置信度 |
| keypoints_xy | float32[] | 关键点坐标 (x, y 交替存储) |
| keypoint_scores | float32[] | 关键点置信度 |

### InferenceResult

推理结果消息，包含目标检测和姿态估计结果。

| 字段 | 类型 | 说明 |
|------|------|------|
| header | std_msgs/Header | 标准头信息 |
| model_type | string | 模型类型 |
| task_name | string | 任务名称 |
| infer_time_ms | float64 | 推理耗时(ms) |
| detections | vision_msgs/Detection2DArray | 目标检测结果 |
| poses | Pose2D[] | 姿态估计结果 |
| source_camera_id | string | 来源相机ID |

### SyncedSensorBundle

同步传感器数据包，用于多传感器数据同步。

| 字段 | 类型 | 说明 |
|------|------|------|
| header | std_msgs/Header | 标准头信息 |
| sync_group_name | string | 同步组名称 |
| images | sensor_msgs/Image[] | 同步图像列表 |
| camera_ids | string[] | 相机ID列表 |
| lidar_pointcloud | sensor_msgs/PointCloud2 | 雷达点云 |
| lidar_id | string | 雷达ID |
| gps_fix | sensor_msgs/NavSatFix | GPS数据 |
| gps_id | string | GPS ID |

## 使用示例

```cpp
#include <message/msg/alert.hpp>
#include <message/msg/inference_result.hpp>
#include <message/msg/synced_sensor_bundle.hpp>

// 发布告警
auto alert_msg = message::msg::Alert();
alert_msg.alert_id = "alert_001";
alert_msg.level = message::msg::Alert::LEVEL_WARNING;
alert_msg.category = "intrusion";
alert_msg.description = "检测到入侵";
alert_pub_->publish(alert_msg);

// 接收推理结果
void callback(const message::msg::InferenceResult::SharedPtr msg)
{
    for (const auto& det : msg->detections.detections) {
        // 处理检测结果
    }
    for (const auto& pose : msg->poses) {
        // 处理姿态结果
    }
}
```

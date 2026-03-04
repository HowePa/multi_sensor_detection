# Audit Logger

审计日志模块，用于存储告警记录和证据图像，支持链式哈希验证。

## 功能特性

- SQLite数据库存储告警记录
- 证据图像自动保存
- SHA256链式哈希验证数据完整性
- 自动日志轮转和存储管理
- 多图像源支持
- 告警统计查询服务

## 快速开始

### 启动节点

```bash
# 使用默认配置启动
ros2 launch logger logger.launch.py

# 自定义数据库路径
ros2 launch logger logger.launch.py database_path:=/custom/path/audit.db

# 自定义证据存储路径
ros2 launch logger logger.launch.py evidence_path:=/custom/path/evidence/

# 禁用自动轮转
ros2 launch logger logger.launch.py enable_auto_rotation:=false
```

### Launch参数

| 参数名 | 默认值 | 说明 |
|--------|--------|------|
| `database_path` | `/opt/system/data/audit/audit_log.db` | SQLite数据库文件路径 |
| `evidence_path` | `/opt/system/data/audit/evidence/` | 证据存储目录 |
| `max_retention_days` | `30` | 日志保留天数 |
| `max_storage_size_mb` | `10240` | 最大存储空间(MB) |
| `enable_auto_rotation` | `true` | 是否启用自动轮转 |
| `image_sources` | `["/sensors/cam_front/image_raw"]` | 图像源列表 |

## 模块架构

```
┌─────────────────────────────────────────────────────────────┐
│                    AuditLoggerNode                          │
│  (ROS2节点 - 订阅告警，协调各管理器)                           │
└─────────────────────┬───────────────────────────────────────┘
                      │
        ┌─────────────┼─────────────┐
        │             │             │
        ▼             ▼             ▼
┌──────────────┐ ┌──────────────┐ ┌──────────────┐
│DatabaseManager│ │EvidenceManager│ │ LogRotator  │
│(数据库管理)    │ │(证据管理)      │ │(日志轮转)    │
└──────────────┘ └──────────────┘ └──────────────┘
```

### DatabaseManager

数据库管理类，负责：
- SQLite数据库初始化和表创建
- 告警记录的增删改查
- 链式哈希生成和验证
- 告警统计查询

### EvidenceManager

证据管理类，负责：
- 证据图像保存
- 文件哈希计算
- 图像缓存管理
- 证据文件清理

### LogRotator

日志轮转类，负责：
- 自动清理过期日志
- 存储空间监控
- 轮转策略执行

## 数据库结构

### alert_main 表

| 字段 | 类型 | 说明 |
|------|------|------|
| id | INTEGER | 主键 |
| alert_id | TEXT | 告警UUID |
| timestamp | DATETIME | 告警时间 |
| alert_level | INTEGER | 告警级别 |
| source_node | TEXT | 来源节点 |
| source_sensor_id | TEXT | 来源传感器 |
| category | TEXT | 告警类别 |
| description | TEXT | 告警描述 |
| confidence | REAL | 置信度 |
| has_evidence | INTEGER | 是否有证据 |
| evidence_path | TEXT | 证据路径 |
| data_hash | TEXT | 数据哈希 |
| prev_hash | TEXT | 前一记录哈希 |

### hash_chain 表

链式哈希表，用于验证数据完整性。

## 订阅的Topic

| Topic | 消息类型 | 说明 |
|-------|----------|------|
| `/system/alerts` | `message/msg/Alert` | 单条告警 |
| `/system/alerts_array` | `message/msg/AlertArray` | 告警数组 |
| `{image_sources}` | `sensor_msgs/msg/Image` | 图像源 |

## 发布的Topic

| Topic | 消息类型 | 说明 |
|-------|----------|------|
| `/system/audit_status` | `diagnostic_msgs/msg/DiagnosticArray` | 系统状态 |

## 服务

| 服务 | 类型 | 说明 |
|------|------|------|
| `~/query_stats` | `std_srvs/srv/Trigger` | 查询告警统计 |
| `~/export_data` | `std_srvs/srv/Trigger` | 导出数据 |
| `~/force_cleanup` | `std_srvs/srv/Trigger` | 强制清理 |

### 使用示例

```bash
# 查询最近24小时告警统计
ros2 service call /audit_logger_node/query_stats std_srvs/srv/Trigger

# 强制执行日志清理
ros2 service call /audit_logger_node/force_cleanup std_srvs/srv/Trigger
```

## 配置文件

配置文件位于 `config/logger.yaml`：

```yaml
storage:
  database_path: "/opt/system/data/audit/audit_log.db"
  evidence_root_path: "/opt/system/data/audit/evidence/"
  image_format: "jpg"
  image_quality: 85
  read_only_after_write: true
  enable_hash_check: true

rotation:
  enable_auto_rotation: true
  max_retention_days: 30
  max_storage_size_mb: 10240
  rotation_check_interval_s: 3600

level_config:
  min_storage_level: 1    # 最小存储级别 (WARNING及以上)
  min_evidence_level: 2   # 最小证据级别 (ERROR及以上)

image_sources:
  - "/sensors/cam_front/image_raw"
```

## 链式哈希验证

每个告警记录都会生成一个SHA256哈希，包含前一记录的哈希值，形成链式结构：

```
hash_n = SHA256(alert_id + timestamp + level + description + hash_{n-1})
```

这确保了：
1. 数据不可篡改
2. 可验证数据完整性
3. 可追溯历史记录

## 证据存储结构

```
evidence/
├── 2024-01-15/
│   ├── evidence_1705312800000_a1b2c3d4.jpg
│   └── evidence_1705312900000_e5f6g7h8.jpg
├── 2024-01-16/
│   └── evidence_1705399200000_i9j0k1l2.jpg
└── ...
```

## 存储级别配置

| 级别 | 值 | 存储行为 |
|------|-----|----------|
| INFO | 0 | 不存储 |
| WARNING | 1 | 存储记录，不保存证据 |
| ERROR | 2 | 存储记录，保存证据图像 |
| CRITICAL | 3 | 存储记录，保存证据图像 |

## 日志轮转策略

1. **时间轮转**: 超过 `max_retention_days` 天的记录自动删除
2. **空间轮转**: 当存储空间超过 `max_storage_size_mb` 时，删除最旧的证据文件
3. **检查间隔**: 每 `rotation_check_interval_s` 秒检查一次

## 文件结构

```
src/logger/
├── CMakeLists.txt
├── package.xml
├── config/
│   └── logger.yaml
├── launch/
│   └── logger.launch.py
├── include/logger/
│   ├── audit_logger_node.hpp
│   ├── database_manager.hpp
│   ├── evidence_manager.hpp
│   └── log_rotator.hpp
├── src/
│   ├── audit_logger_node.cpp
│   ├── database_manager.cpp
│   ├── evidence_manager.cpp
│   └── log_rotator.cpp
└── test/
    └── test_logger.cpp
```

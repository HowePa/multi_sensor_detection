# GUI节点控制设计方案

## 1. 项目分析

### 1.1 现有项目架构

项目是一个多传感器检测系统，包含以下主要组件：
- **sensor**: 传感器节点，负责采集数据
- **coordinator**: 协调器节点，负责同步多传感器数据
- **inference**: 推理节点，负责目标检测
- **gui**: 图形用户界面，提供系统监控和管理功能

### 1.2 现有GUI实现

现有GUI使用Qt框架实现，包含以下模块：
- **MainWindow**: 主窗口，包含导航菜单和内容区域
- **MonitorModule**: 监控模块
- **AlertModule**: 告警模块
- **AuditLogModule**: 日志模块
- **StatsModule**: 统计模块
- **SettingsModule**: 设置模块

### 1.3 现有节点启动方式

各节点通过launch文件启动，支持以下配置方式：
- **sensor_node**: 支持单传感器配置和多传感器配置（通过YAML文件）
- **coordinator_node**: 支持通过配置文件或命令行参数配置
- **inference_node**: 支持通过配置文件或命令行参数配置

## 2. 设计目标

设计一个通过GUI能够配置、启动各个node，实现对整个系统的控制的功能模块。

## 3. 设计方案

### 3.1 节点管理模块架构

#### 3.1.1 核心组件

- **NodeManager**: 节点管理器，负责管理所有节点的生命周期
- **NodeConfigManager**: 节点配置管理器，负责管理节点配置
- **ROSInterface**: ROS接口，负责与ROS系统通信
- **LaunchManager**: 启动管理器，负责启动和停止节点

#### 3.1.2 数据结构

```cpp
// 节点信息结构体
struct NodeInfo {
    QString name;           // 节点名称
    QString package;        // 包名
    QString executable;     // 可执行文件
    QString status;         // 状态：未启动、运行中、已停止、错误
    QMap<QString, QVariant> parameters; // 节点参数
    QString launchFile;     // 启动文件路径
};

// 节点配置结构体
struct NodeConfig {
    QString nodeType;       // 节点类型：sensor, coordinator, inference
    QString configName;     // 配置名称
    QMap<QString, QVariant> parameters; // 配置参数
    QString configFilePath; // 配置文件路径
};
```

### 3.2 节点配置界面

#### 3.2.1 界面布局

- **节点类型选择**: 下拉菜单，选择要配置的节点类型
- **配置文件管理**: 创建、编辑、删除配置文件
- **参数配置区域**: 根据节点类型动态生成参数配置表单
- **配置验证**: 实时验证配置参数的有效性
- **保存/加载配置**: 保存配置到文件或从文件加载配置

#### 3.2.2 节点类型配置选项

##### 3.2.2.1 Sensor节点配置

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| sensor_type | 下拉菜单 | usb_camera | 传感器类型：usb_camera, virtual_camera, virtual_lidar, virtual_gps |
| sensor_id | 文本框 | sensor_0 | 传感器ID |
| device_id | 数字输入 | 0 | USB摄像头设备ID |
| video_path | 文本框 | - | 虚拟摄像头视频文件路径 |
| frame_id | 文本框 | sensor_frame | 帧ID |
| topic_name | 文本框 | /sensors/{sensor_id}/data | 发布话题名称 |
| width | 数字输入 | 640 | 图像宽度 |
| height | 数字输入 | 480 | 图像高度 |
| fps | 数字输入 | 30 | 帧率 |
| auto_reconnect | 复选框 | true | 自动重连 |
| max_reconnect_attempts | 数字输入 | 5 | 最大重连次数 |
| reconnect_interval_ms | 数字输入 | 1000 | 重连间隔（毫秒） |

##### 3.2.2.2 Coordinator节点配置

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| sync_group_name | 文本框 | main_perception_group | 同步组名称 |
| master_sensor | 文本框 | cam_front | 主传感器 |
| sync_window_ms | 数字输入 | 50 | 同步窗口（毫秒） |
| max_drop_rate | 浮点数输入 | 0.1 | 最大丢包率 |
| camera_topic | 文本框 | /sensors/cam_front/image_raw | 相机话题 |
| lidar_topic | 文本框 | /sensors/lidar_main/points | 激光雷达话题 |
| gps_topic | 文本框 | /sensors/gps_primary/fix | GPS话题 |
| output_topic | 文本框 | /pipeline/main_perception_group/synced_bundle | 输出话题 |
| camera_id | 文本框 | cam_front | 相机ID |
| lidar_id | 文本框 | lidar_main | 激光雷达ID |
| gps_id | 文本框 | gps_primary | GPS ID |

##### 3.2.2.3 Inference节点配置

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| task_name | 文本框 | primary_object_detection | 推理任务名称 |
| input_topic | 文本框 | /pipeline/main_perception_group/synced_bundle | 输入话题 |
| input_camera_id | 文本框 | cam_front | 相机ID |
| output_detections_topic | 文本框 | /perception/primary_object_detection/detections | 输出检测结果话题 |
| output_debug_topic | 文本框 | /perception/primary_object_detection/debug_image | 输出调试图像话题 |
| enable_debug_output | 复选框 | false | 启用调试输出 |
| model_type | 下拉菜单 | yolov8_det | 模型类型 |
| model_path | 文本框 | /opt/system/models/yolov11s.engine | 模型路径 |
| device | 下拉菜单 | GPU | 推理设备：CPU, GPU, TensorRT |
| confidence_threshold | 浮点数输入 | 0.5 | 置信度阈值 |

### 3.3 节点启动/停止控制功能

#### 3.3.1 启动方式

- **单个节点启动**: 启动指定的单个节点
- **节点组启动**: 启动一组相关节点
- **系统启动**: 启动整个系统的所有节点

#### 3.3.2 状态监控

- **实时状态显示**: 显示节点的当前状态（未启动、运行中、已停止、错误）
- **日志输出**: 显示节点的日志输出
- **资源使用监控**: 显示节点的CPU、内存使用情况

#### 3.3.3 错误处理

- **启动失败处理**: 显示启动失败的原因
- **运行时错误处理**: 捕获并显示运行时错误
- **自动重连**: 对于失败的节点尝试自动重连

### 3.4 配置文件管理机制

#### 3.4.1 配置文件格式

使用YAML格式存储配置，示例：

```yaml
# sensor配置示例
sensors:
  - type: usb_camera
    id: cam_front
    device_id: 0
    frame_id: cam_front_frame
    topic_name: /sensors/cam_front/image_raw
    width: 640
    height: 480
    fps: 30
    auto_reconnect: true
    max_reconnect_attempts: 5
    reconnect_interval_ms: 1000
```

#### 3.4.2 配置文件存储位置

- **默认配置**: `src/{package}/config/`
- **用户配置**: `~/.multi_sensor_detection/config/`

#### 3.4.3 配置管理流程

1. **创建配置**: 用户通过GUI创建新配置
2. **保存配置**: 将配置保存到文件
3. **加载配置**: 从文件加载配置
4. **编辑配置**: 修改现有配置
5. **删除配置**: 删除不需要的配置

### 3.5 与ROS系统的集成

#### 3.5.1 ROS节点通信

- **ROS Master检测**: 检测ROS Master是否运行
- **节点状态监控**: 监控ROS节点的状态
- **话题订阅**: 订阅节点发布的话题
- **服务调用**: 调用节点提供的服务

#### 3.5.2 启动机制

- **使用ros2 launch**: 通过调用ros2 launch命令启动节点
- **进程管理**: 管理启动的进程
- **信号处理**: 处理进程的信号（如SIGINT, SIGTERM）

### 3.6 用户界面布局

#### 3.6.1 集成方式

在现有GUI的导航菜单中添加一个新的"节点管理"选项，点击后显示节点管理界面。

#### 3.6.2 界面布局

- **左侧**: 节点列表，显示所有可管理的节点
- **右侧**: 节点详情和控制区域
  - **配置标签页**: 节点配置表单
  - **状态标签页**: 节点状态和日志
  - **控制按钮**: 启动、停止、重启按钮

#### 3.6.3 交互流程

1. **选择节点**: 在左侧列表中选择要管理的节点
2. **配置节点**: 在配置标签页中设置节点参数
3. **启动节点**: 点击启动按钮启动节点
4. **监控状态**: 在状态标签页中查看节点状态和日志
5. **停止节点**: 点击停止按钮停止节点

## 4. 实现方案

### 4.1 核心类设计

#### 4.1.1 NodeManager

```cpp
class NodeManager : public QObject {
    Q_OBJECT
public:
    explicit NodeManager(QObject *parent = nullptr);
    ~NodeManager();
    
    // 节点管理
    bool startNode(const NodeInfo &nodeInfo);
    bool stopNode(const QString &nodeName);
    bool restartNode(const QString &nodeName);
    
    // 状态查询
    QString getNodeStatus(const QString &nodeName);
    QMap<QString, NodeInfo> getNodes();
    
signals:
    void nodeStatusChanged(const QString &nodeName, const QString &status);
    void nodeLogUpdated(const QString &nodeName, const QString &log);
    
private:
    QMap<QString, QProcess*> nodeProcesses;
    QMap<QString, NodeInfo> nodeInfos;
    ROSInterface *rosInterface;
};
```

#### 4.1.2 NodeConfigManager

```cpp
class NodeConfigManager : public QObject {
    Q_OBJECT
public:
    explicit NodeConfigManager(QObject *parent = nullptr);
    ~NodeConfigManager();
    
    // 配置管理
    bool saveConfig(const NodeConfig &config);
    NodeConfig loadConfig(const QString &configPath);
    QList<NodeConfig> getAvailableConfigs(const QString &nodeType);
    bool deleteConfig(const QString &configPath);
    
    // 配置验证
    bool validateConfig(const NodeConfig &config);
    
private:
    QString getConfigDirectory(const QString &nodeType);
};
```

#### 4.1.3 ROSInterface

```cpp
class ROSInterface : public QObject {
    Q_OBJECT
public:
    static ROSInterface* instance();
    ~ROSInterface();
    
    // ROS状态
    bool isROS MasterRunning();
    bool isNodeRunning(const QString &nodeName);
    
    // 话题和服务
    QStringList getTopics();
    QStringList getServices();
    
    // 节点信息
    QMap<QString, QString> getNodeInfo();
    
signals:
    void rosMasterStatusChanged(bool running);
    void nodeStatusChanged(const QString &nodeName, bool running);
    
private:
    ROSInterface(QObject *parent = nullptr);
    static ROSInterface *instance_;
    QTimer *statusTimer;
};
```

#### 4.1.4 LaunchManager

```cpp
class LaunchManager : public QObject {
    Q_OBJECT
public:
    explicit LaunchManager(QObject *parent = nullptr);
    ~LaunchManager();
    
    // 启动管理
    QProcess* launchNode(const NodeInfo &nodeInfo);
    void stopProcess(QProcess *process);
    
    // 启动文件生成
    QString generateLaunchFile(const NodeConfig &config);
    
private:
    QMap<QProcess*, QString> processNodeMap;
};
```

### 4.2 用户界面实现

#### 4.2.1 NodeManagementModule

```cpp
class NodeManagementModule : public QWidget {
    Q_OBJECT
public:
    explicit NodeManagementModule(QWidget *parent = nullptr);
    ~NodeManagementModule();
    
private slots:
    void onNodeSelected(const QModelIndex &index);
    void onStartButtonClicked();
    void onStopButtonClicked();
    void onRestartButtonClicked();
    void onSaveConfigButtonClicked();
    void onLoadConfigButtonClicked();
    void onNodeStatusChanged(const QString &nodeName, const QString &status);
    void onNodeLogUpdated(const QString &nodeName, const QString &log);
    
private:
    void setupUI();
    void setupNodeList();
    void setupConfigPanel();
    void setupStatusPanel();
    void updateNodeInfo(const NodeInfo &nodeInfo);
    
    QTreeView *nodeListView;
    QStandardItemModel *nodeListModel;
    QStackedWidget *contentStack;
    QWidget *configPage;
    QWidget *statusPage;
    QTextEdit *logTextEdit;
    QPushButton *startButton;
    QPushButton *stopButton;
    QPushButton *restartButton;
    
    NodeManager *nodeManager;
    NodeConfigManager *configManager;
    QString currentNodeName;
};
```

### 4.3 集成到现有GUI

1. **修改MainWindow.cpp**，在setupNavigation()方法中添加节点管理按钮
2. **修改MainWindow.cpp**，在setupContentArea()方法中添加NodeManagementModule
3. **更新导航连接**，添加节点管理按钮的点击事件处理

## 5. 技术要点

### 5.1 进程管理

- 使用QProcess管理ROS节点进程
- 捕获进程的标准输出和错误输出
- 处理进程的启动、停止和异常情况

### 5.2 配置文件处理

- 使用YAML库解析和生成配置文件
- 实现配置文件的验证和管理
- 支持默认配置和用户自定义配置

### 5.3 ROS集成

- 使用ROS 2的命令行工具管理节点
- 监控ROS Master的状态
- 订阅节点的状态和话题

### 5.4 用户界面设计

- 采用Qt的Model/View架构管理节点列表
- 使用QStackedWidget实现多标签页界面
- 实时更新节点状态和日志

## 6. 实施步骤

1. **创建核心类**：实现NodeManager、NodeConfigManager、ROSInterface和LaunchManager
2. **实现用户界面**：创建NodeManagementModule
3. **集成到现有GUI**：修改MainWindow添加节点管理功能
4. **测试功能**：测试节点的配置、启动、停止和监控
5. **优化和完善**：根据测试结果优化功能和界面

## 7. 预期效果

通过此设计方案，用户可以：
- 通过GUI直观地配置各个节点的参数
- 一键启动、停止和重启节点
- 实时监控节点的运行状态和日志
- 管理节点的配置文件
- 实现对整个系统的统一控制

## 8. 技术风险和应对措施

### 8.1 技术风险

1. **ROS Master依赖**：如果ROS Master未运行，无法启动节点
2. **进程管理复杂性**：需要处理进程的各种异常情况
3. **配置文件格式兼容性**：需要确保生成的配置文件与ROS节点兼容
4. **性能问题**：监控多个节点可能导致GUI响应缓慢

### 8.2 应对措施

1. **ROS Master检测**：在启动节点前检测ROS Master状态，提供明确的错误提示
2. **健壮的进程管理**：实现完善的进程监控和错误处理机制
3. **配置验证**：在保存配置前验证配置的有效性
4. **异步处理**：使用多线程或异步操作处理耗时任务，确保GUI响应流畅

## 9. 结论

本设计方案提供了一个完整的通过GUI配置和控制各个节点的解决方案，实现了对整个系统的统一管理。通过合理的架构设计和界面布局，用户可以方便地配置、启动和监控各个节点，提高系统的可管理性和易用性。
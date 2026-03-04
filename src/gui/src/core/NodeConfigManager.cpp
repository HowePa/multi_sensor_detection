#include "gui/core/NodeConfigManager.hpp"
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QTextStream>

NodeConfigManager::NodeConfigManager(QObject *parent) : QObject(parent)
{
}

NodeConfigManager::~NodeConfigManager()
{
}

bool NodeConfigManager::saveConfig(const NodeConfig &config)
{
    // 确保配置目录存在
    QString configDir = getConfigDirectory(config.nodeType);
    ensureConfigDirectoryExists(configDir);
    
    // 构建配置文件路径
    QString configPath;
    if (config.configFilePath.isEmpty()) {
        configPath = configDir + "/" + config.configName + ".yaml";
    } else {
        configPath = config.configFilePath;
    }
    
    // 写入配置文件
    QFile file(configPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "Failed to open config file for writing:" << configPath;
        return false;
    }
    
    QTextStream out(&file);
    
    // 写入配置内容
    if (config.nodeType == "sensor") {
        out << "sensors:\n";
        out << "  - type: " << config.parameters.value("sensor_type").toString() << "\n";
        out << "    id: " << config.parameters.value("sensor_id").toString() << "\n";
        out << "    device_id: " << config.parameters.value("device_id").toInt() << "\n";
        if (!config.parameters.value("video_path").toString().isEmpty()) {
            out << "    video_path: " << config.parameters.value("video_path").toString() << "\n";
        }
        out << "    frame_id: " << config.parameters.value("frame_id").toString() << "\n";
        out << "    topic_name: " << config.parameters.value("topic_name").toString() << "\n";
        out << "    width: " << config.parameters.value("width").toInt() << "\n";
        out << "    height: " << config.parameters.value("height").toInt() << "\n";
        out << "    fps: " << config.parameters.value("fps").toInt() << "\n";
        out << "    auto_reconnect: " << (config.parameters.value("auto_reconnect").toBool() ? "true" : "false") << "\n";
        out << "    max_reconnect_attempts: " << config.parameters.value("max_reconnect_attempts").toInt() << "\n";
        out << "    reconnect_interval_ms: " << config.parameters.value("reconnect_interval_ms").toInt() << "\n";
    } else if (config.nodeType == "coordinator") {
        out << "sync_group_name: " << config.parameters.value("sync_group_name").toString() << "\n";
        out << "master_sensor: " << config.parameters.value("master_sensor").toString() << "\n";
        out << "sync_sensors: [" << config.parameters.value("camera_id").toString() << ", " 
            << config.parameters.value("lidar_id").toString() << ", " 
            << config.parameters.value("gps_id").toString() << "]\n";
        out << "sync_window_ms: " << config.parameters.value("sync_window_ms").toInt() << "\n";
        out << "max_drop_rate: " << config.parameters.value("max_drop_rate").toDouble() << "\n";
        out << "camera_topic: " << config.parameters.value("camera_topic").toString() << "\n";
        out << "lidar_topic: " << config.parameters.value("lidar_topic").toString() << "\n";
        out << "gps_topic: " << config.parameters.value("gps_topic").toString() << "\n";
        out << "output_topic: " << config.parameters.value("output_topic").toString() << "\n";
        out << "camera_id: " << config.parameters.value("camera_id").toString() << "\n";
        out << "lidar_id: " << config.parameters.value("lidar_id").toString() << "\n";
        out << "gps_id: " << config.parameters.value("gps_id").toString() << "\n";
    } else if (config.nodeType == "inference") {
        out << "task_name: " << config.parameters.value("task_name").toString() << "\n";
        out << "input_topic: " << config.parameters.value("input_topic").toString() << "\n";
        out << "input_camera_id: " << config.parameters.value("input_camera_id").toString() << "\n";
        out << "output_detections_topic: " << config.parameters.value("output_detections_topic").toString() << "\n";
        out << "output_debug_topic: " << config.parameters.value("output_debug_topic").toString() << "\n";
        out << "enable_debug_output: " << (config.parameters.value("enable_debug_output").toBool() ? "true" : "false") << "\n";
        out << "model:\n";
        out << "  type: " << config.parameters.value("model_type").toString() << "\n";
        out << "  model_path: " << config.parameters.value("model_path").toString() << "\n";
        out << "  device: " << config.parameters.value("device").toString() << "\n";
        out << "  confidence_threshold: " << config.parameters.value("confidence_threshold").toDouble() << "\n";
    }
    
    file.close();
    qDebug() << "Config saved to:" << configPath;
    return true;
}

NodeConfig NodeConfigManager::loadConfig(const QString &configPath)
{
    NodeConfig config;
    config.configFilePath = configPath;
    
    // 读取配置文件
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Failed to open config file for reading:" << configPath;
        return config;
    }
    
    QTextStream in(&file);
    QString content = in.readAll();
    file.close();
    
    // 解析配置文件
    // 这里简化处理，实际项目中应该使用YAML库
    QStringList lines = content.split("\n");
    
    // 确定节点类型
    if (content.contains("sensors:")) {
        config.nodeType = "sensor";
        // 解析sensor配置
        for (const QString &line : lines) {
            QString trimmedLine = line.trimmed();
            if (trimmedLine.startsWith("type:")) {
                config.parameters["sensor_type"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("id:")) {
                config.parameters["sensor_id"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("device_id:")) {
                config.parameters["device_id"] = trimmedLine.section(":", 1).trimmed().toInt();
            } else if (trimmedLine.startsWith("video_path:")) {
                config.parameters["video_path"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("frame_id:")) {
                config.parameters["frame_id"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("topic_name:")) {
                config.parameters["topic_name"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("width:")) {
                config.parameters["width"] = trimmedLine.section(":", 1).trimmed().toInt();
            } else if (trimmedLine.startsWith("height:")) {
                config.parameters["height"] = trimmedLine.section(":", 1).trimmed().toInt();
            } else if (trimmedLine.startsWith("fps:")) {
                config.parameters["fps"] = trimmedLine.section(":", 1).trimmed().toInt();
            } else if (trimmedLine.startsWith("auto_reconnect:")) {
                config.parameters["auto_reconnect"] = (trimmedLine.section(":", 1).trimmed() == "true");
            } else if (trimmedLine.startsWith("max_reconnect_attempts:")) {
                config.parameters["max_reconnect_attempts"] = trimmedLine.section(":", 1).trimmed().toInt();
            } else if (trimmedLine.startsWith("reconnect_interval_ms:")) {
                config.parameters["reconnect_interval_ms"] = trimmedLine.section(":", 1).trimmed().toInt();
            }
        }
    } else if (content.contains("sync_group_name:")) {
        config.nodeType = "coordinator";
        // 解析coordinator配置
        for (const QString &line : lines) {
            QString trimmedLine = line.trimmed();
            if (trimmedLine.startsWith("sync_group_name:")) {
                config.parameters["sync_group_name"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("master_sensor:")) {
                config.parameters["master_sensor"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("sync_window_ms:")) {
                config.parameters["sync_window_ms"] = trimmedLine.section(":", 1).trimmed().toInt();
            } else if (trimmedLine.startsWith("max_drop_rate:")) {
                config.parameters["max_drop_rate"] = trimmedLine.section(":", 1).trimmed().toDouble();
            } else if (trimmedLine.startsWith("camera_topic:")) {
                config.parameters["camera_topic"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("lidar_topic:")) {
                config.parameters["lidar_topic"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("gps_topic:")) {
                config.parameters["gps_topic"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("output_topic:")) {
                config.parameters["output_topic"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("camera_id:")) {
                config.parameters["camera_id"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("lidar_id:")) {
                config.parameters["lidar_id"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("gps_id:")) {
                config.parameters["gps_id"] = trimmedLine.section(":", 1).trimmed();
            }
        }
    } else if (content.contains("task_name:")) {
        config.nodeType = "inference";
        // 解析inference配置
        for (const QString &line : lines) {
            QString trimmedLine = line.trimmed();
            if (trimmedLine.startsWith("task_name:")) {
                config.parameters["task_name"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("input_topic:")) {
                config.parameters["input_topic"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("input_camera_id:")) {
                config.parameters["input_camera_id"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("output_detections_topic:")) {
                config.parameters["output_detections_topic"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("output_debug_topic:")) {
                config.parameters["output_debug_topic"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.startsWith("enable_debug_output:")) {
                config.parameters["enable_debug_output"] = (trimmedLine.section(":", 1).trimmed() == "true");
            } else if (trimmedLine.mid(2).startsWith("type:")) {
                config.parameters["model_type"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.mid(2).startsWith("model_path:")) {
                config.parameters["model_path"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.mid(2).startsWith("device:")) {
                config.parameters["device"] = trimmedLine.section(":", 1).trimmed();
            } else if (trimmedLine.mid(2).startsWith("confidence_threshold:")) {
                config.parameters["confidence_threshold"] = trimmedLine.section(":", 1).trimmed().toDouble();
            }
        }
    }
    
    // 提取配置名称
    QFileInfo fileInfo(configPath);
    config.configName = fileInfo.baseName();
    
    qDebug() << "Config loaded from:" << configPath;
    return config;
}

QList<NodeConfig> NodeConfigManager::getAvailableConfigs(const QString &nodeType)
{
    QList<NodeConfig> configs;
    QString configDir = getConfigDirectory(nodeType);
    
    QDir dir(configDir);
    if (!dir.exists()) {
        return configs;
    }
    
    QStringList filters;
    filters << "*.yaml";
    dir.setNameFilters(filters);
    
    QFileInfoList fileInfos = dir.entryInfoList();
    for (const QFileInfo &fileInfo : fileInfos) {
        NodeConfig config = loadConfig(fileInfo.absoluteFilePath());
        if (!config.nodeType.isEmpty()) {
            configs.append(config);
        }
    }
    
    return configs;
}

bool NodeConfigManager::deleteConfig(const QString &configPath)
{
    QFile file(configPath);
    if (!file.exists()) {
        qDebug() << "Config file does not exist:" << configPath;
        return false;
    }
    
    if (file.remove()) {
        qDebug() << "Config file deleted:" << configPath;
        return true;
    } else {
        qDebug() << "Failed to delete config file:" << configPath;
        return false;
    }
}

bool NodeConfigManager::validateConfig(const NodeConfig &config)
{
    // 验证配置
    if (config.nodeType.isEmpty() || config.configName.isEmpty()) {
        return false;
    }
    
    // 根据节点类型验证必要参数
    if (config.nodeType == "sensor") {
        if (!config.parameters.contains("sensor_type") || 
            !config.parameters.contains("sensor_id") ||
            !config.parameters.contains("frame_id")) {
            return false;
        }
    } else if (config.nodeType == "coordinator") {
        if (!config.parameters.contains("sync_group_name") || 
            !config.parameters.contains("master_sensor") ||
            !config.parameters.contains("camera_id") ||
            !config.parameters.contains("lidar_id") ||
            !config.parameters.contains("gps_id")) {
            return false;
        }
    } else if (config.nodeType == "inference") {
        if (!config.parameters.contains("task_name") || 
            !config.parameters.contains("input_topic") ||
            !config.parameters.contains("model_type") ||
            !config.parameters.contains("model_path")) {
            return false;
        }
    }
    
    return true;
}

QString NodeConfigManager::getConfigDirectory(const QString &nodeType)
{
    QString homeDir = QDir::home().absolutePath();
    QString configDir = homeDir + "/.multi_sensor_detection/config/" + nodeType;
    return configDir;
}

void NodeConfigManager::ensureConfigDirectoryExists(const QString &directory)
{
    QDir dir(directory);
    if (!dir.exists()) {
        if (dir.mkpath(".")) {
            qDebug() << "Created config directory:" << directory;
        } else {
            qDebug() << "Failed to create config directory:" << directory;
        }
    }
}
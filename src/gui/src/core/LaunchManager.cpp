#include "gui/core/LaunchManager.hpp"
#include "gui/core/NodeManager.hpp"
#include "gui/core/NodeConfigManager.hpp"
#include <QDebug>
#include <QFile>
#include <QDir>

LaunchManager::LaunchManager(QObject *parent) : QObject(parent)
{
}

LaunchManager::~LaunchManager()
{
    // 停止所有进程
    for (auto it = processNodeMap.begin(); it != processNodeMap.end(); ++it) {
        QProcess *process = it.key();
        if (process && process->state() == QProcess::Running) {
            process->terminate();
            if (!process->waitForFinished(2000)) {
                process->kill();
            }
            delete process;
        }
    }
    processNodeMap.clear();
}

QProcess* LaunchManager::launchNode(const NodeInfo &nodeInfo)
{
    QProcess *process = new QProcess(this);
    
    // 构建启动命令
    QStringList arguments;
    if (!nodeInfo.launchFile.isEmpty()) {
        // 使用launch文件启动
        arguments << "launch" << nodeInfo.launchFile;
    } else {
        // 直接启动可执行文件
        arguments << "run" << nodeInfo.package << nodeInfo.executable;
        
        // 添加参数
        for (auto it = nodeInfo.parameters.begin(); it != nodeInfo.parameters.end(); ++it) {
            arguments << "--ros-args" << "-p" << QString("%1:=%2").arg(it.key()).arg(it.value().toString());
        }
    }
    
    qDebug() << "Launching node" << nodeInfo.name << "with command: ros2" << arguments.join(" ");
    
    // 启动进程
    process->start("ros2", arguments);
    
    // 保存进程和节点的映射
    processNodeMap[process] = nodeInfo.name;
    
    return process;
}

void LaunchManager::stopProcess(QProcess *process)
{
    if (process && process->state() == QProcess::Running) {
        process->terminate();
        if (!process->waitForFinished(2000)) {
            process->kill();
        }
    }
    
    // 清理映射
    processNodeMap.remove(process);
    process->deleteLater();
}

QString LaunchManager::generateLaunchFile(const NodeConfig &config)
{
    // 生成临时launch文件
    QString tempDir = QDir::tempPath() + "/multi_sensor_detection/launch";
    QDir dir(tempDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    QString launchFilePath = tempDir + "/" + config.configName + ".launch.py";
    
    QFile file(launchFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "Failed to create launch file:" << launchFilePath;
        return "";
    }
    
    QTextStream out(&file);
    
    // 写入launch文件内容
    out << "from launch import LaunchDescription\n";
    out << "from launch_ros.actions import Node\n";
    out << "\n";
    out << "def generate_launch_description():\n";
    out << "    return LaunchDescription([\n";
    
    if (config.nodeType == "sensor") {
        out << "        Node(\n";
        out << "            package='sensor',\n";
        out << "            executable='sensor_node',\n";
        out << "            name='" << config.parameters.value("sensor_id").toString() << "',\n";
        out << "            parameters=[{\n";
        out << "                'type': '" << config.parameters.value("sensor_type").toString() << "',\n";
        out << "                'id': '" << config.parameters.value("sensor_id").toString() << "',\n";
        out << "                'device_id': " << config.parameters.value("device_id").toInt() << ",\n";
        if (!config.parameters.value("video_path").toString().isEmpty()) {
            out << "                'video_path': '" << config.parameters.value("video_path").toString() << "',\n";
        }
        out << "                'frame_id': '" << config.parameters.value("frame_id").toString() << "',\n";
        out << "                'topic_name': '" << config.parameters.value("topic_name").toString() << "',\n";
        out << "                'width': " << config.parameters.value("width").toInt() << ",\n";
        out << "                'height': " << config.parameters.value("height").toInt() << ",\n";
        out << "                'fps': " << config.parameters.value("fps").toInt() << ",\n";
        out << "                'auto_reconnect': " << (config.parameters.value("auto_reconnect").toBool() ? "True" : "False") << ",\n";
        out << "                'max_reconnect_attempts': " << config.parameters.value("max_reconnect_attempts").toInt() << ",\n";
        out << "                'reconnect_interval_ms': " << config.parameters.value("reconnect_interval_ms").toInt() << "\n";
        out << "            }],\n";
        out << "            output='screen'\n";
        out << "        )\n";
    } else if (config.nodeType == "coordinator") {
        out << "        Node(\n";
        out << "            package='coordinator',\n";
        out << "            executable='coordinator_node',\n";
        out << "            name='coordinator_node',\n";
        out << "            parameters=[{\n";
        out << "                'sync_group_name': '" << config.parameters.value("sync_group_name").toString() << "',\n";
        out << "                'master_sensor': '" << config.parameters.value("master_sensor").toString() << "',\n";
        out << "                'sync_sensors': ['" << config.parameters.value("camera_id").toString() << "', '" 
            << config.parameters.value("lidar_id").toString() << "', '" 
            << config.parameters.value("gps_id").toString() << "'],\n";
        out << "                'sync_window_ms': " << config.parameters.value("sync_window_ms").toInt() << ",\n";
        out << "                'max_drop_rate': " << config.parameters.value("max_drop_rate").toDouble() << ",\n";
        out << "                'camera_topic': '" << config.parameters.value("camera_topic").toString() << "',\n";
        out << "                'lidar_topic': '" << config.parameters.value("lidar_topic").toString() << "',\n";
        out << "                'gps_topic': '" << config.parameters.value("gps_topic").toString() << "',\n";
        out << "                'output_topic': '" << config.parameters.value("output_topic").toString() << "',\n";
        out << "                'camera_id': '" << config.parameters.value("camera_id").toString() << "',\n";
        out << "                'lidar_id': '" << config.parameters.value("lidar_id").toString() << "',\n";
        out << "                'gps_id': '" << config.parameters.value("gps_id").toString() << "'\n";
        out << "            }],\n";
        out << "            output='screen'\n";
        out << "        )\n";
    } else if (config.nodeType == "inference") {
        out << "        Node(\n";
        out << "            package='inference',\n";
        out << "            executable='inference_main',\n";
        out << "            name='inference_node',\n";
        out << "            parameters=[{\n";
        out << "                'task_name': '" << config.parameters.value("task_name").toString() << "',\n";
        out << "                'input_topic': '" << config.parameters.value("input_topic").toString() << "',\n";
        out << "                'input_camera_id': '" << config.parameters.value("input_camera_id").toString() << "',\n";
        out << "                'output_detections_topic': '" << config.parameters.value("output_detections_topic").toString() << "',\n";
        out << "                'output_debug_topic': '" << config.parameters.value("output_debug_topic").toString() << "',\n";
        out << "                'enable_debug_output': " << (config.parameters.value("enable_debug_output").toBool() ? "True" : "False") << ",\n";
        out << "                'model.type': '" << config.parameters.value("model_type").toString() << "',\n";
        out << "                'model.model_path': '" << config.parameters.value("model_path").toString() << "',\n";
        out << "                'model.device': '" << config.parameters.value("device").toString() << "',\n";
        out << "                'model.confidence_threshold': " << config.parameters.value("confidence_threshold").toDouble() << "\n";
        out << "            }],\n";
        out << "            output='screen'\n";
        out << "        )\n";
    }
    
    out << "    ])\n";
    
    file.close();
    qDebug() << "Generated launch file:" << launchFilePath;
    return launchFilePath;
}
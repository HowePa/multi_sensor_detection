#include "gui/core/NodeManager.hpp"
#include <QDebug>
#include <QDateTime>

NodeManager::NodeManager(QObject *parent) : QObject(parent)
{
}

NodeManager::~NodeManager()
{
    // 停止所有运行中的节点
    for (auto it = nodeProcesses.begin(); it != nodeProcesses.end(); ++it) {
        if (it.value() && it.value()->state() == QProcess::Running) {
            it.value()->terminate();
            if (!it.value()->waitForFinished(2000)) {
                it.value()->kill();
            }
            delete it.value();
        }
    }
    nodeProcesses.clear();
    nodeInfos.clear();
    processNodeMap.clear();
}

bool NodeManager::startNode(const NodeInfo &nodeInfo)
{
    // 检查节点是否已经在运行
    if (nodeProcesses.contains(nodeInfo.name)) {
        if (nodeProcesses[nodeInfo.name]->state() == QProcess::Running) {
            qDebug() << "Node" << nodeInfo.name << "is already running";
            return false;
        }
    }
    
    // 创建新的进程
    QProcess *process = new QProcess(this);
    
    // 连接信号槽
    connect(process, &QProcess::started, this, &NodeManager::onProcessStarted);
    connect(process, &QProcess::finished, this, &NodeManager::onProcessFinished);
    connect(process, &QProcess::errorOccurred, this, &NodeManager::onProcessError);
    connect(process, &QProcess::readyReadStandardOutput, this, &NodeManager::onProcessReadyReadStandardOutput);
    connect(process, &QProcess::readyReadStandardError, this, &NodeManager::onProcessReadyReadStandardError);
    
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
    
    qDebug() << "Starting node" << nodeInfo.name << "with command: ros2" << arguments.join(" ");
    
    // 启动进程
    process->start("ros2", arguments);
    
    // 保存节点信息
    NodeInfo info = nodeInfo;
    info.status = "启动中";
    nodeInfos[nodeInfo.name] = info;
    nodeProcesses[nodeInfo.name] = process;
    processNodeMap[process] = nodeInfo.name;
    
    emit nodeStatusChanged(nodeInfo.name, "启动中");
    
    return true;
}

bool NodeManager::stopNode(const QString &nodeName)
{
    if (!nodeProcesses.contains(nodeName)) {
        qDebug() << "Node" << nodeName << "is not running";
        return false;
    }
    
    QProcess *process = nodeProcesses[nodeName];
    if (process->state() == QProcess::Running) {
        qDebug() << "Stopping node" << nodeName;
        process->terminate();
        if (!process->waitForFinished(2000)) {
            process->kill();
        }
    }
    
    // 更新状态
    if (nodeInfos.contains(nodeName)) {
        nodeInfos[nodeName].status = "已停止";
        emit nodeStatusChanged(nodeName, "已停止");
    }
    
    // 清理资源
    delete process;
    nodeProcesses.remove(nodeName);
    processNodeMap.remove(process);
    
    return true;
}

bool NodeManager::restartNode(const QString &nodeName)
{
    if (!nodeInfos.contains(nodeName)) {
        qDebug() << "Node" << nodeName << "does not exist";
        return false;
    }
    
    // 停止节点
    stopNode(nodeName);
    
    // 启动节点
    return startNode(nodeInfos[nodeName]);
}

QString NodeManager::getNodeStatus(const QString &nodeName)
{
    if (nodeInfos.contains(nodeName)) {
        return nodeInfos[nodeName].status;
    }
    return "未启动";
}

QMap<QString, NodeInfo> NodeManager::getNodes()
{
    return nodeInfos;
}

void NodeManager::onProcessStarted()
{
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (process && processNodeMap.contains(process)) {
        QString nodeName = processNodeMap[process];
        if (nodeInfos.contains(nodeName)) {
            nodeInfos[nodeName].status = "运行中";
            emit nodeStatusChanged(nodeName, "运行中");
            qDebug() << "Node" << nodeName << "started successfully";
        }
    }
}

void NodeManager::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (process && processNodeMap.contains(process)) {
        QString nodeName = processNodeMap[process];
        
        QString status = exitStatus == QProcess::NormalExit && exitCode == 0 ? "已停止" : "错误";
        if (nodeInfos.contains(nodeName)) {
            nodeInfos[nodeName].status = status;
            emit nodeStatusChanged(nodeName, status);
            qDebug() << "Node" << nodeName << "finished with exit code" << exitCode;
        }
        
        // 清理资源
        nodeProcesses.remove(nodeName);
        processNodeMap.remove(process);
        process->deleteLater();
    }
}

void NodeManager::onProcessError(QProcess::ProcessError error)
{
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (process && processNodeMap.contains(process)) {
        QString nodeName = processNodeMap[process];
        
        QString errorString;
        switch (error) {
        case QProcess::FailedToStart:
            errorString = "启动失败";
            break;
        case QProcess::Crashed:
            errorString = "崩溃";
            break;
        case QProcess::Timedout:
            errorString = "超时";
            break;
        case QProcess::ReadError:
            errorString = "读取错误";
            break;
        case QProcess::WriteError:
            errorString = "写入错误";
            break;
        case QProcess::UnknownError:
        default:
            errorString = "未知错误";
            break;
        }
        
        if (nodeInfos.contains(nodeName)) {
            nodeInfos[nodeName].status = "错误: " + errorString;
            emit nodeStatusChanged(nodeName, "错误: " + errorString);
            qDebug() << "Node" << nodeName << "error:" << errorString;
        }
        
        // 清理资源
        nodeProcesses.remove(nodeName);
        processNodeMap.remove(process);
        process->deleteLater();
    }
}

void NodeManager::onProcessReadyReadStandardOutput()
{
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (process && processNodeMap.contains(process)) {
        QString nodeName = processNodeMap[process];
        QString output = process->readAllStandardOutput();
        emit nodeLogUpdated(nodeName, output);
    }
}

void NodeManager::onProcessReadyReadStandardError()
{
    QProcess *process = qobject_cast<QProcess*>(sender());
    if (process && processNodeMap.contains(process)) {
        QString nodeName = processNodeMap[process];
        QString output = process->readAllStandardError();
        emit nodeLogUpdated(nodeName, output);
    }
}
#include "gui/core/ROSInterface.hpp"
#include <QProcess>
#include <QDebug>

ROSInterface* ROSInterface::instance_ = nullptr;

ROSInterface::ROSInterface(QObject *parent) : QObject(parent), rosMasterRunning_(false)
{
    statusTimer = new QTimer(this);
    connect(statusTimer, &QTimer::timeout, this, &ROSInterface::checkROSMasterStatus);
    statusTimer->start(2000); // 每2秒检查一次ROS Master状态
    
    // 初始检查
    checkROSMasterStatus();
}

ROSInterface::~ROSInterface()
{
    if (statusTimer) {
        statusTimer->stop();
        delete statusTimer;
    }
}

ROSInterface* ROSInterface::instance()
{
    if (!instance_) {
        instance_ = new ROSInterface();
    }
    return instance_;
}

bool ROSInterface::isROSMasterRunning()
{
    return rosMasterRunning_;
}

bool ROSInterface::isNodeRunning(const QString &nodeName)
{
    QString output;
    if (!executeROSCommand("ros2 node list", output)) {
        return false;
    }
    
    return output.contains(nodeName);
}

QStringList ROSInterface::getTopics()
{
    QString output;
    QStringList topics;
    
    if (executeROSCommand("ros2 topic list", output)) {
        topics = output.split("\n", Qt::SkipEmptyParts);
    }
    
    return topics;
}

QStringList ROSInterface::getServices()
{
    QString output;
    QStringList services;
    
    if (executeROSCommand("ros2 service list", output)) {
        services = output.split("\n", Qt::SkipEmptyParts);
    }
    
    return services;
}

QMap<QString, QString> ROSInterface::getNodeInfo()
{
    QString output;
    QMap<QString, QString> nodeInfo;
    
    if (executeROSCommand("ros2 node list", output)) {
        QStringList nodes = output.split("\n", Qt::SkipEmptyParts);
        for (const QString &node : nodes) {
            QString nodeDetails;
            executeROSCommand(QString("ros2 node info %1").arg(node), nodeDetails);
            nodeInfo[node] = nodeDetails;
        }
    }
    
    return nodeInfo;
}

void ROSInterface::checkROSMasterStatus()
{
    QString output;
    bool running = executeROSCommand("ros2 node list", output);
    
    if (running != rosMasterRunning_) {
        rosMasterRunning_ = running;
        emit rosMasterStatusChanged(running);
        qDebug() << "ROS Master status changed:" << (running ? "running" : "not running");
    }
}

bool ROSInterface::executeROSCommand(const QString &command, QString &output)
{
    QProcess process;
    process.start("bash", QStringList() << "-c" << command);
    
    if (!process.waitForFinished(1000)) {
        return false;
    }
    
    output = process.readAllStandardOutput();
    QString error = process.readAllStandardError();
    
    if (process.exitCode() != 0) {
        return false;
    }
    
    return true;
}
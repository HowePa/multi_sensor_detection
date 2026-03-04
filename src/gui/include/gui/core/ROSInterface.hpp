#ifndef ROSINTERFACE_HPP
#define ROSINTERFACE_HPP

#include <QObject>
#include <QTimer>
#include <QStringList>
#include <QMap>

class ROSInterface : public QObject {
    Q_OBJECT
public:
    static ROSInterface* instance();
    ~ROSInterface();
    
    // ROS状态
    bool isROSMasterRunning();
    bool isNodeRunning(const QString &nodeName);
    
    // 话题和服务
    QStringList getTopics();
    QStringList getServices();
    
    // 节点信息
    QMap<QString, QString> getNodeInfo();
    
signals:
    void rosMasterStatusChanged(bool running);
    void nodeStatusChanged(const QString &nodeName, bool running);
    
private slots:
    void checkROSMasterStatus();
    
private:
    ROSInterface(QObject *parent = nullptr);
    static ROSInterface *instance_;
    QTimer *statusTimer;
    bool rosMasterRunning_;
    
    bool executeROSCommand(const QString &command, QString &output);
};

#endif // ROSINTERFACE_HPP
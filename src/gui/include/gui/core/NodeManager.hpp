#ifndef NODEMANAGER_HPP
#define NODEMANAGER_HPP

#include <QObject>
#include <QProcess>
#include <QMap>
#include <QString>
#include <QVariant>

struct NodeInfo {
    QString name;           // 节点名称
    QString package;        // 包名
    QString executable;     // 可执行文件
    QString status;         // 状态：未启动、运行中、已停止、错误
    QMap<QString, QVariant> parameters; // 节点参数
    QString launchFile;     // 启动文件路径
};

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
    
private slots:
    void onProcessStarted();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessError(QProcess::ProcessError error);
    void onProcessReadyReadStandardOutput();
    void onProcessReadyReadStandardError();
    
private:
    QMap<QString, QProcess*> nodeProcesses;
    QMap<QString, NodeInfo> nodeInfos;
    QMap<QProcess*, QString> processNodeMap;
};

#endif // NODEMANAGER_HPP
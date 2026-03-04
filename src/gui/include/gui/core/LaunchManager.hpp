#ifndef LAUNCHMANAGER_HPP
#define LAUNCHMANAGER_HPP

#include <QObject>
#include <QProcess>
#include <QMap>
#include <QString>

struct NodeInfo;
struct NodeConfig;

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

#endif // LAUNCHMANAGER_HPP
#ifndef NODECONFIGMANAGER_HPP
#define NODECONFIGMANAGER_HPP

#include <QObject>
#include <QMap>
#include <QString>
#include <QVariant>
#include <QList>

struct NodeConfig {
    QString nodeType;       // 节点类型：sensor, coordinator, inference
    QString configName;     // 配置名称
    QMap<QString, QVariant> parameters; // 配置参数
    QString configFilePath; // 配置文件路径
};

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
    void ensureConfigDirectoryExists(const QString &directory);
};

#endif // NODECONFIGMANAGER_HPP
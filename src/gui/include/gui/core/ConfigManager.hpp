#ifndef GUI__CORE__CONFIG_MANAGER_HPP_
#define GUI__CORE__CONFIG_MANAGER_HPP_

#include <QObject>
#include <QString>
#include <QVariant>
#include <QMap>
#include <QSettings>
#include <yaml-cpp/yaml.h>
#include <memory>

class ConfigManager : public QObject
{
    Q_OBJECT

public:
    static ConfigManager* instance();
    
    bool loadConfig(const QString& configPath);
    bool saveConfig(const QString& configPath);
    
    QVariant getValue(const QString& key, const QVariant& defaultValue = QVariant()) const;
    void setValue(const QString& key, const QVariant& value);
    
    bool hasKey(const QString& key) const;
    void removeKey(const QString& key);
    
    QString getConfigPath() const { return configPath_; }
    
    void setDefaultConfig();
    
    struct SystemConfig {
        QString systemName = "RTDetection System";
        QString language = "zh-CN";
        int refreshInterval = 30;
        QString alertSound = "default";
        QString theme = "dark";
    };
    
    struct SensorConfig {
        QString id;
        QString type;
        QString devicePath;
        int width = 1920;
        int height = 1080;
        int fps = 30;
        QString frameId;
        bool enabled = true;
    };
    
    struct ModelConfig {
        QString type = "yolov8_det";
        QString path = "/opt/system/models/yolov11s.engine";
        QString device = "GPU";
        QString precision = "FP16";
        int batchSize = 1;
        double confidenceThreshold = 0.5;
    };
    
    struct AlertConfig {
        bool enabled = true;
        int antiShakeWindowMs = 500;
        bool suppressRepeat = true;
        int repeatIntervalSec = 60;
    };
    
    struct StorageConfig {
        QString databasePath = "/opt/system/data/audit/audit_log.db";
        QString evidencePath = "/opt/system/data/audit/evidence/";
        int maxRetentionDays = 30;
        int64_t maxStorageMb = 10240;
        bool autoCleanup = true;
    };
    
    SystemConfig getSystemConfig() const;
    void setSystemConfig(const SystemConfig& config);
    
    QList<SensorConfig> getSensorConfigs() const;
    void setSensorConfigs(const QList<SensorConfig>& configs);
    
    ModelConfig getModelConfig() const;
    void setModelConfig(const ModelConfig& config);
    
    AlertConfig getAlertConfig() const;
    void setAlertConfig(const AlertConfig& config);
    
    StorageConfig getStorageConfig() const;
    void setStorageConfig(const StorageConfig& config);

signals:
    void configChanged(QString key);
    void configSaved();
    void configLoaded();

private:
    ConfigManager();
    ~ConfigManager() = default;
    
    void parseYamlNode(const YAML::Node& node, const QString& prefix);
    void setYamlNode(YAML::Node& node, const QString& key, const QVariant& value);
    
    static ConfigManager* instance_;
    
    QString configPath_;
    QMap<QString, QVariant> configValues_;
    
    SystemConfig systemConfig_;
    QList<SensorConfig> sensorConfigs_;
    ModelConfig modelConfig_;
    AlertConfig alertConfig_;
    StorageConfig storageConfig_;
};

#endif

#include "gui/core/ConfigManager.hpp"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <fstream>

ConfigManager *ConfigManager::instance_ = nullptr;

ConfigManager::ConfigManager() { setDefaultConfig(); }

ConfigManager *ConfigManager::instance() {
  if (!instance_) {
    instance_ = new ConfigManager();
  }
  return instance_;
}

void ConfigManager::setDefaultConfig() {
  systemConfig_ = SystemConfig();
  sensorConfigs_.clear();

  SensorConfig camFront;
  camFront.id = "cam_front";
  camFront.type = "usb_camera";
  camFront.devicePath = "/dev/video0";
  camFront.width = 1920;
  camFront.height = 1080;
  camFront.fps = 30;
  camFront.frameId = "camera_front_optical_frame";
  camFront.enabled = true;
  sensorConfigs_.append(camFront);

  SensorConfig camBack;
  camBack.id = "cam_back";
  camBack.type = "usb_camera";
  camBack.devicePath = "/dev/video2";
  camBack.width = 1280;
  camBack.height = 720;
  camBack.fps = 15;
  camBack.frameId = "camera_back_optical_frame";
  camBack.enabled = true;
  sensorConfigs_.append(camBack);

  SensorConfig lidar;
  lidar.id = "lidar_main";
  lidar.type = "virtual_lidar";
  lidar.frameId = "lidar_base_link";
  lidar.enabled = true;
  sensorConfigs_.append(lidar);

  SensorConfig gps;
  gps.id = "gps_primary";
  gps.type = "virtual_gps";
  gps.devicePath = "/dev/ttyUSB0";
  gps.frameId = "gps_antenna_link";
  gps.enabled = true;
  sensorConfigs_.append(gps);

  modelConfig_ = ModelConfig();
  alertConfig_ = AlertConfig();
  storageConfig_ = StorageConfig();
}

bool ConfigManager::loadConfig(const QString &configPath) {
  configPath_ = configPath;

  QFile file(configPath);
  if (!file.exists()) {
    qWarning() << "Config file not found:" << configPath;
    return false;
  }

  try {
    YAML::Node config = YAML::LoadFile(configPath.toStdString());

    configValues_.clear();
    parseYamlNode(config, "");

    if (config["system"]) {
      auto sys = config["system"];
      if (sys["name"])
        systemConfig_.systemName =
            QString::fromStdString(sys["name"].as<std::string>());
      if (sys["language"])
        systemConfig_.language =
            QString::fromStdString(sys["language"].as<std::string>());
      if (sys["refresh_interval"])
        systemConfig_.refreshInterval = sys["refresh_interval"].as<int>();
      if (sys["alert_sound"])
        systemConfig_.alertSound =
            QString::fromStdString(sys["alert_sound"].as<std::string>());
      if (sys["theme"])
        systemConfig_.theme =
            QString::fromStdString(sys["theme"].as<std::string>());
    }

    if (config["model"]) {
      auto model = config["model"];
      if (model["type"])
        modelConfig_.type =
            QString::fromStdString(model["type"].as<std::string>());
      if (model["path"])
        modelConfig_.path =
            QString::fromStdString(model["path"].as<std::string>());
      if (model["device"])
        modelConfig_.device =
            QString::fromStdString(model["device"].as<std::string>());
      if (model["precision"])
        modelConfig_.precision =
            QString::fromStdString(model["precision"].as<std::string>());
      if (model["batch_size"])
        modelConfig_.batchSize = model["batch_size"].as<int>();
      if (model["confidence_threshold"])
        modelConfig_.confidenceThreshold =
            model["confidence_threshold"].as<double>();
    }

    if (config["alert"]) {
      auto alert = config["alert"];
      if (alert["enabled"])
        alertConfig_.enabled = alert["enabled"].as<bool>();
      if (alert["anti_shake_window_ms"])
        alertConfig_.antiShakeWindowMs =
            alert["anti_shake_window_ms"].as<int>();
      if (alert["suppress_repeat"])
        alertConfig_.suppressRepeat = alert["suppress_repeat"].as<bool>();
      if (alert["repeat_interval_sec"])
        alertConfig_.repeatIntervalSec = alert["repeat_interval_sec"].as<int>();
    }

    if (config["storage"]) {
      auto storage = config["storage"];
      if (storage["database_path"])
        storageConfig_.databasePath =
            QString::fromStdString(storage["database_path"].as<std::string>());
      if (storage["evidence_path"])
        storageConfig_.evidencePath =
            QString::fromStdString(storage["evidence_path"].as<std::string>());
      if (storage["max_retention_days"])
        storageConfig_.maxRetentionDays =
            storage["max_retention_days"].as<int>();
      if (storage["max_storage_mb"])
        storageConfig_.maxStorageMb = storage["max_storage_mb"].as<int64_t>();
      if (storage["auto_cleanup"])
        storageConfig_.autoCleanup = storage["auto_cleanup"].as<bool>();
    }

    emit configLoaded();
    return true;

  } catch (const YAML::Exception &e) {
    qCritical() << "YAML parsing error:" << e.what();
    return false;
  }
}

bool ConfigManager::saveConfig(const QString &configPath) {
  QString path = configPath.isEmpty() ? configPath_ : configPath;

  if (path.isEmpty()) {
    qWarning() << "No config path specified";
    return false;
  }

  try {
    YAML::Emitter out;
    out << YAML::BeginMap;

    out << YAML::Key << "system" << YAML::Value << YAML::BeginMap;
    out << YAML::Key << "name" << YAML::Value
        << systemConfig_.systemName.toStdString();
    out << YAML::Key << "language" << YAML::Value
        << systemConfig_.language.toStdString();
    out << YAML::Key << "refresh_interval" << YAML::Value
        << systemConfig_.refreshInterval;
    out << YAML::Key << "alert_sound" << YAML::Value
        << systemConfig_.alertSound.toStdString();
    out << YAML::Key << "theme" << YAML::Value
        << systemConfig_.theme.toStdString();
    out << YAML::EndMap;

    out << YAML::Key << "model" << YAML::Value << YAML::BeginMap;
    out << YAML::Key << "type" << YAML::Value
        << modelConfig_.type.toStdString();
    out << YAML::Key << "path" << YAML::Value
        << modelConfig_.path.toStdString();
    out << YAML::Key << "device" << YAML::Value
        << modelConfig_.device.toStdString();
    out << YAML::Key << "precision" << YAML::Value
        << modelConfig_.precision.toStdString();
    out << YAML::Key << "batch_size" << YAML::Value << modelConfig_.batchSize;
    out << YAML::Key << "confidence_threshold" << YAML::Value
        << modelConfig_.confidenceThreshold;
    out << YAML::EndMap;

    out << YAML::Key << "alert" << YAML::Value << YAML::BeginMap;
    out << YAML::Key << "enabled" << YAML::Value << alertConfig_.enabled;
    out << YAML::Key << "anti_shake_window_ms" << YAML::Value
        << alertConfig_.antiShakeWindowMs;
    out << YAML::Key << "suppress_repeat" << YAML::Value
        << alertConfig_.suppressRepeat;
    out << YAML::Key << "repeat_interval_sec" << YAML::Value
        << alertConfig_.repeatIntervalSec;
    out << YAML::EndMap;

    out << YAML::Key << "storage" << YAML::Value << YAML::BeginMap;
    out << YAML::Key << "database_path" << YAML::Value
        << storageConfig_.databasePath.toStdString();
    out << YAML::Key << "evidence_path" << YAML::Value
        << storageConfig_.evidencePath.toStdString();
    out << YAML::Key << "max_retention_days" << YAML::Value
        << storageConfig_.maxRetentionDays;
    out << YAML::Key << "max_storage_mb" << YAML::Value
        << storageConfig_.maxStorageMb;
    out << YAML::Key << "auto_cleanup" << YAML::Value
        << storageConfig_.autoCleanup;
    out << YAML::EndMap;

    out << YAML::EndMap;

    QDir dir = QFileInfo(path).dir();
    if (!dir.exists()) {
      dir.mkpath(".");
    }

    std::ofstream fout(path.toStdString());
    fout << out.c_str();
    fout.close();

    emit configSaved();
    return true;

  } catch (const YAML::Exception &e) {
    qCritical() << "YAML emit error:" << e.what();
    return false;
  }
}

void ConfigManager::parseYamlNode(const YAML::Node &node,
                                  const QString &prefix) {
  if (node.IsMap()) {
    for (auto it = node.begin(); it != node.end(); ++it) {
      QString key =
          prefix.isEmpty()
              ? QString::fromStdString(it->first.as<std::string>())
              : prefix + "." +
                    QString::fromStdString(it->first.as<std::string>());
      parseYamlNode(it->second, key);
    }
  } else if (node.IsScalar()) {
    configValues_[prefix] = QString::fromStdString(node.as<std::string>());
  } else if (node.IsSequence()) {
    QStringList list;
    for (size_t i = 0; i < node.size(); ++i) {
      list.append(QString::fromStdString(node[i].as<std::string>()));
    }
    configValues_[prefix] = list;
  }
}

QVariant ConfigManager::getValue(const QString &key,
                                 const QVariant &defaultValue) const {
  return configValues_.value(key, defaultValue);
}

void ConfigManager::setValue(const QString &key, const QVariant &value) {
  configValues_[key] = value;
  emit configChanged(key);
}

bool ConfigManager::hasKey(const QString &key) const {
  return configValues_.contains(key);
}

void ConfigManager::removeKey(const QString &key) { configValues_.remove(key); }

ConfigManager::SystemConfig ConfigManager::getSystemConfig() const {
  return systemConfig_;
}

void ConfigManager::setSystemConfig(const SystemConfig &config) {
  systemConfig_ = config;
}

QList<ConfigManager::SensorConfig> ConfigManager::getSensorConfigs() const {
  return sensorConfigs_;
}

void ConfigManager::setSensorConfigs(const QList<SensorConfig> &configs) {
  sensorConfigs_ = configs;
}

ConfigManager::ModelConfig ConfigManager::getModelConfig() const {
  return modelConfig_;
}

void ConfigManager::setModelConfig(const ModelConfig &config) {
  modelConfig_ = config;
}

ConfigManager::AlertConfig ConfigManager::getAlertConfig() const {
  return alertConfig_;
}

void ConfigManager::setAlertConfig(const AlertConfig &config) {
  alertConfig_ = config;
}

ConfigManager::StorageConfig ConfigManager::getStorageConfig() const {
  return storageConfig_;
}

void ConfigManager::setStorageConfig(const StorageConfig &config) {
  storageConfig_ = config;
}

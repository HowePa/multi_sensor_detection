#include "gui/modules/MonitorModule.hpp"
#include "gui/core/ConfigManager.hpp"
#include <QButtonGroup>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <yaml-cpp/yaml.h>

MonitorModule::MonitorModule(QWidget *parent)
    : QWidget(parent), currentViewMode_(0), isRecording_(false),
      currentLat_(0.0), currentLon_(0.0), currentAlt_(0.0), syncStatus_(true) {
  loadVideoChannelConfigs();
  setupUI();
  setupROSConnections();
}

MonitorModule::~MonitorModule() {}

void MonitorModule::loadVideoChannelConfigs() {
  QString configPath = ConfigManager::instance()->getConfigPath();

  if (configPath.isEmpty() || !QFile::exists(configPath)) {
    qWarning() << "GUI config file not found, using default channels";
    channelConfigs_ = {{"cam_front", "前置摄像头", "1080p", 30,
                        "/visualization/cam_front/rendered",
                        "/perception/cam_front/detections", true},
                       {"cam_virtual_1", "虚拟摄像头1", "720p", 30,
                        "/visualization/cam_virtual_1/rendered",
                        "/perception/cam_virtual_1/detections", true},
                       {"cam_virtual_2", "虚拟摄像头2", "720p", 30,
                        "/visualization/cam_virtual_2/rendered",
                        "/perception/cam_virtual_2/detections", true}};
    return;
  }

  try {
    YAML::Node config = YAML::LoadFile(configPath.toStdString());

    if (config["video_channels"]) {
      for (const auto &channel : config["video_channels"]) {
        VideoChannelConfig cfg;
        cfg.cameraId =
            QString::fromStdString(channel["camera_id"].as<std::string>());
        cfg.name = QString::fromStdString(channel["name"].as<std::string>());
        cfg.resolution =
            QString::fromStdString(channel["resolution"].as<std::string>());
        cfg.fps = channel["fps"].as<int>();
        cfg.renderedTopic =
            QString::fromStdString(channel["rendered_topic"].as<std::string>());
        cfg.inferenceTopic = QString::fromStdString(
            channel["inference_topic"].as<std::string>());
        cfg.enabled = channel["enabled"] ? channel["enabled"].as<bool>() : true;

        channelConfigs_.append(cfg);
      }
    }

    qDebug() << "Loaded" << channelConfigs_.size()
             << "video channel configs from" << configPath;

  } catch (const YAML::Exception &e) {
    qWarning() << "Failed to load video channel configs:" << e.what();
    channelConfigs_ = {{"cam_front", "前置摄像头", "1080p", 30,
                        "/visualization/cam_front/rendered",
                        "/perception/cam_front/detections", true},
                       {"cam_virtual_1", "虚拟摄像头1", "720p", 30,
                        "/visualization/cam_virtual_1/rendered",
                        "/perception/cam_virtual_1/detections", true},
                       {"cam_virtual_2", "虚拟摄像头2", "720p", 30,
                        "/visualization/cam_virtual_2/rendered",
                        "/perception/cam_virtual_2/detections", true}};
  }
}

void MonitorModule::setupUI() {
  mainLayout_ = new QVBoxLayout(this);
  mainLayout_->setContentsMargins(20, 20, 20, 20);
  mainLayout_->setSpacing(15);

  setupControls();

  splitter_ = new QSplitter(Qt::Horizontal, this);
  splitter_->setHandleWidth(10);
  splitter_->setStyleSheet("QSplitter::handle { background-color: #2d3748; }");

  videoContainer_ = new QWidget();
  videoGrid_ = new QGridLayout(videoContainer_);
  videoGrid_->setContentsMargins(0, 0, 0, 0);
  videoGrid_->setSpacing(10);

  setupVideoGrid();

  splitter_->addWidget(videoContainer_);

  infoPanel_ = new QWidget();
  infoPanel_->setMinimumWidth(280);
  infoPanel_->setMaximumWidth(350);

  setupInfoPanel();

  splitter_->addWidget(infoPanel_);
  splitter_->setStretchFactor(0, 3);
  splitter_->setStretchFactor(1, 1);

  mainLayout_->addWidget(splitter_, 1);
}

void MonitorModule::setupControls() {
  controlsLayout_ = new QHBoxLayout();
  controlsLayout_->setSpacing(10);

  QButtonGroup *viewGroup = new QButtonGroup(this);
  viewGroup->setExclusive(true);

  panoramaViewBtn_ = new QPushButton("全景", this);
  panoramaViewBtn_->setCheckable(true);
  panoramaViewBtn_->setChecked(true);
  panoramaViewBtn_->setObjectName("viewBtn");
  viewGroup->addButton(panoramaViewBtn_, 0);
  controlsLayout_->addWidget(panoramaViewBtn_);

  closeViewBtn_ = new QPushButton("近景", this);
  closeViewBtn_->setCheckable(true);
  closeViewBtn_->setObjectName("viewBtn");
  viewGroup->addButton(closeViewBtn_, 1);
  controlsLayout_->addWidget(closeViewBtn_);

  middleViewBtn_ = new QPushButton("中景", this);
  middleViewBtn_->setCheckable(true);
  middleViewBtn_->setObjectName("viewBtn");
  viewGroup->addButton(middleViewBtn_, 2);
  controlsLayout_->addWidget(middleViewBtn_);

  farViewBtn_ = new QPushButton("远景", this);
  farViewBtn_->setCheckable(true);
  farViewBtn_->setObjectName("viewBtn");
  viewGroup->addButton(farViewBtn_, 3);
  controlsLayout_->addWidget(farViewBtn_);

  controlsLayout_->addSpacing(20);

  fullscreenBtn_ = new QPushButton("全屏", this);
  fullscreenBtn_->setObjectName("secondaryBtn");
  controlsLayout_->addWidget(fullscreenBtn_);

  snapshotBtn_ = new QPushButton("截图", this);
  snapshotBtn_->setObjectName("secondaryBtn");
  controlsLayout_->addWidget(snapshotBtn_);

  recordBtn_ = new QPushButton("录制", this);
  recordBtn_->setObjectName("secondaryBtn");
  recordBtn_->setCheckable(true);
  controlsLayout_->addWidget(recordBtn_);

  controlsLayout_->addStretch();

  refreshBtn_ = new QPushButton("刷新", this);
  refreshBtn_->setObjectName("secondaryBtn");
  controlsLayout_->addWidget(refreshBtn_);

  mainLayout_->addLayout(controlsLayout_);

  connect(panoramaViewBtn_, &QPushButton::clicked, this,
          &MonitorModule::onPanoramaViewClicked);
  connect(closeViewBtn_, &QPushButton::clicked,
          [this]() { onSingleViewClicked(0); });
  connect(middleViewBtn_, &QPushButton::clicked,
          [this]() { onSingleViewClicked(1); });
  connect(farViewBtn_, &QPushButton::clicked,
          [this]() { onSingleViewClicked(2); });
  connect(refreshBtn_, &QPushButton::clicked, this,
          &MonitorModule::onRefreshClicked);
  connect(fullscreenBtn_, &QPushButton::clicked, this,
          &MonitorModule::onFullscreenRequested);
  connect(snapshotBtn_, &QPushButton::clicked, this,
          &MonitorModule::onSnapshotRequested);
  connect(recordBtn_, &QPushButton::toggled, this,
          &MonitorModule::onRecordToggled);
}

void MonitorModule::setupVideoGrid() {
  for (int i = 0; i < channelConfigs_.size(); ++i) {
    const auto &cfg = channelConfigs_[i];

    if (!cfg.enabled) {
      continue;
    }

    VideoWidget *widget = new VideoWidget(this);
    widget->setSensorId(cfg.cameraId);
    widget->setResolution(cfg.resolution);
    widget->setFrameRate(cfg.fps);

    connect(widget, &VideoWidget::fullscreenRequested, this,
            &MonitorModule::onFullscreenRequested);
    connect(widget, &VideoWidget::snapshotRequested, this,
            &MonitorModule::onSnapshotRequested);
    connect(widget, &VideoWidget::recordToggled, this,
            &MonitorModule::onRecordToggled);

    videoWidgets_[cfg.cameraId] = widget;

    int row = i / 2;
    int col = i % 2;
    videoGrid_->addWidget(widget, row, col);
  }
}

void MonitorModule::setupInfoPanel() {
  QVBoxLayout *layout = new QVBoxLayout(infoPanel_);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(10);

  detectionPanel_ = new DetectionPanel(this);
  layout->addWidget(detectionPanel_, 1);

  QWidget *statusWidget = new QWidget();
  statusWidget->setStyleSheet("QWidget { background-color: #1e293b; "
                              "border-radius: 8px; padding: 10px; }");

  QVBoxLayout *statusLayout = new QVBoxLayout(statusWidget);
  statusLayout->setSpacing(8);

  gpsLabel_ = new QLabel("GPS: --°N, --°E");
  gpsLabel_->setStyleSheet("color: #a0a0a0; font-size: 12px;");
  statusLayout->addWidget(gpsLabel_);

  syncStatusLabel_ = new QLabel("同步状态: ● 正常");
  syncStatusLabel_->setStyleSheet("color: #4ade80; font-size: 12px;");
  statusLayout->addWidget(syncStatusLabel_);

  fpsLabel_ = new QLabel("帧率: -- fps");
  fpsLabel_->setStyleSheet("color: #a0a0a0; font-size: 12px;");
  statusLayout->addWidget(fpsLabel_);

  layout->addWidget(statusWidget);
}

void MonitorModule::setupROSConnections() {
  RosBridge *ros = RosBridge::instance();

  if (ros->isInitialized()) {
    for (const auto &cfg : channelConfigs_) {
      if (!cfg.enabled) {
        continue;
      }

      ros->subscribeRenderedImage(cfg.renderedTopic, cfg.cameraId);
      ros->subscribeInferenceResult(cfg.inferenceTopic);
    }

    ros->subscribeSyncStatus("/system/sync_status");
    ros->subscribeGPS("/sensors/gps_virtual/fix");

    connect(ros, &RosBridge::renderedImageReceived, this,
            &MonitorModule::onRenderedImageReceived, Qt::QueuedConnection);
    connect(ros, &RosBridge::inferenceReceived, this,
            &MonitorModule::onInferenceReceived, Qt::QueuedConnection);
    connect(ros, &RosBridge::syncStatusChanged, this,
            &MonitorModule::onSyncStatusChanged, Qt::QueuedConnection);
    connect(ros, &RosBridge::gpsUpdated, this, &MonitorModule::onGpsUpdated,
            Qt::QueuedConnection);
  }
}

void MonitorModule::onImageReceived(QString sensorId, QImage image,
                                    qint64 timestamp) {
  if (videoWidgets_.contains(sensorId)) {
    videoWidgets_[sensorId]->updateFrame(image);
  }
}

void MonitorModule::onRenderedImageReceived(QString cameraId, QImage image,
                                            qint64 timestamp) {
  if (videoWidgets_.contains(cameraId)) {
    videoWidgets_[cameraId]->updateFrame(image);
  }
}

void MonitorModule::onInferenceReceived(QString cameraId,
                                        message::msg::InferenceResult result) {
  Q_UNUSED(cameraId);

  if (detectionPanel_) {
    detectionPanel_->updateInferenceResult(result);
  }

  fpsLabel_->setText(QString("帧率: %1 fps | 延迟: %2 ms")
                         .arg(1000.0 / result.infer_time_ms, 0, 'f', 1)
                         .arg(result.infer_time_ms, 0, 'f', 1));
}

void MonitorModule::onSyncStatusChanged(bool isSyncing) {
  syncStatus_ = isSyncing;
  updateSyncStatusDisplay(isSyncing);
}

void MonitorModule::onGpsUpdated(double lat, double lon, double alt,
                                 double speed, double heading) {
  Q_UNUSED(speed);
  Q_UNUSED(heading);

  currentLat_ = lat;
  currentLon_ = lon;
  currentAlt_ = alt;

  updateGpsDisplay(lat, lon, alt);
}

void MonitorModule::onPanoramaViewClicked() {
  currentViewMode_ = 0;
  updateLayout(0);
}

void MonitorModule::onSingleViewClicked(int index) {
  currentViewMode_ = index + 1;
  updateLayout(index + 1);
}

void MonitorModule::onRefreshClicked() {
  for (auto widget : videoWidgets_) {
    widget->hideAlertBadge();
  }

  if (detectionPanel_) {
    detectionPanel_->clear();
  }
}

void MonitorModule::onFullscreenRequested() {
  QString sensorId = videoWidgets_.isEmpty() ? "" : videoWidgets_.firstKey();

  if (videoWidgets_.contains(sensorId)) {
    VideoWidget *widget = videoWidgets_[sensorId];
    if (widget) {
      widget->setWindowState(Qt::WindowFullScreen);
      widget->show();
    }
  }
}

void MonitorModule::onSnapshotRequested() {}

void MonitorModule::onRecordToggled(bool recording) {
  isRecording_ = recording;
  recordBtn_->setText(recording ? "停止录制" : "录制");
  recordBtn_->setStyleSheet(
      recording ? "background-color: #ef4444; color: white;" : "");
}

void MonitorModule::updateLayout(int viewMode) {
  QList<VideoWidget *> widgets = videoWidgets_.values();

  for (int i = 0; i < widgets.size(); ++i) {
    VideoWidget *widget = widgets[i];

    if (viewMode == 0) {
      int row = i / 2;
      int col = i % 2;
      videoGrid_->addWidget(widget, row, col);
      widget->show();
    } else if (viewMode - 1 == i) {
      videoGrid_->addWidget(widget, 0, 0, 1, 2);
      widget->show();
    } else {
      widget->hide();
    }
  }
}

void MonitorModule::updateGpsDisplay(double lat, double lon, double alt) {
  QString latDir = lat >= 0 ? "N" : "S";
  QString lonDir = lon >= 0 ? "E" : "W";

  gpsLabel_->setText(QString("GPS: %1°%2, %3°%4 | 海拔: %5m")
                         .arg(qAbs(lat), 0, 'f', 4)
                         .arg(latDir)
                         .arg(qAbs(lon), 0, 'f', 4)
                         .arg(lonDir)
                         .arg(alt, 0, 'f', 1));
}

void MonitorModule::updateSyncStatusDisplay(bool isSyncing) {
  if (isSyncing) {
    syncStatusLabel_->setText("同步状态: ● 正常");
    syncStatusLabel_->setStyleSheet("color: #4ade80; font-size: 12px;");
  } else {
    syncStatusLabel_->setText("同步状态: ○ 异常");
    syncStatusLabel_->setStyleSheet("color: #ef4444; font-size: 12px;");
  }
}

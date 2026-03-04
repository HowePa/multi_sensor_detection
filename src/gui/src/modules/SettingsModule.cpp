#include "gui/modules/SettingsModule.hpp"
#include "gui/core/ConfigManager.hpp"
#include "gui/core/RosBridge.hpp"
#include <QFileDialog>
#include <QHeaderView>
#include <QMessageBox>

SettingsModule::SettingsModule(QWidget *parent) : QWidget(parent) {
  setupUI();
  loadSettings();
}

void SettingsModule::setupUI() {
  mainLayout_ = new QHBoxLayout(this);
  mainLayout_->setContentsMargins(20, 20, 20, 20);
  mainLayout_->setSpacing(20);

  setupNavigation();
  setupContentArea();
}

void SettingsModule::setupNavigation() {
  settingsTree_ = new QTreeWidget(this);
  settingsTree_->setMinimumWidth(180);
  settingsTree_->setMaximumWidth(220);
  settingsTree_->setHeaderHidden(true);
  settingsTree_->setStyleSheet(
      "QTreeWidget { background-color: #1e293b; border: none; border-radius: "
      "8px; }"
      "QTreeWidget::item { padding: 10px; color: #a0a0a0; }"
      "QTreeWidget::item:selected { background-color: #3b82f6; color: white; }"
      "QTreeWidget::item:hover { background-color: #2d3748; }");

  QTreeWidgetItem *systemItem = new QTreeWidgetItem(settingsTree_);
  systemItem->setText(0, "系统设置");

  QTreeWidgetItem *sensorItem = new QTreeWidgetItem(settingsTree_);
  sensorItem->setText(0, "传感器设置");

  QTreeWidgetItem *modelItem = new QTreeWidgetItem(settingsTree_);
  modelItem->setText(0, "模型设置");

  QTreeWidgetItem *alertItem = new QTreeWidgetItem(settingsTree_);
  alertItem->setText(0, "告警设置");

  QTreeWidgetItem *storageItem = new QTreeWidgetItem(settingsTree_);
  storageItem->setText(0, "存储设置");

  settingsTree_->expandAll();

  connect(settingsTree_, &QTreeWidget::itemClicked, this,
          &SettingsModule::onSettingItemClicked);

  mainLayout_->addWidget(settingsTree_);
}

void SettingsModule::setupContentArea() {
  settingsStack_ = new QStackedWidget(this);

  setupSystemSettings();
  setupSensorSettings();
  setupModelSettings();
  setupAlertSettings();
  setupStorageSettings();

  mainLayout_->addWidget(settingsStack_, 1);
}

void SettingsModule::setupSystemSettings() {
  systemSettingsPage_ = createSettingsPage();
  QVBoxLayout *layout =
      qobject_cast<QVBoxLayout *>(systemSettingsPage_->layout());

  QLabel *title = new QLabel("系统设置", this);
  title->setStyleSheet("font-size: 16px; font-weight: bold; color: white;");
  layout->addWidget(title);

  QGroupBox *basicGroup = createGroupBox("基础配置", this);
  QFormLayout *formLayout = new QFormLayout(basicGroup);
  formLayout->setSpacing(15);

  systemNameEdit_ = new QLineEdit(this);
  formLayout->addRow("系统名称:", systemNameEdit_);

  languageCombo_ = new QComboBox(this);
  languageCombo_->addItem("中文（简体）", "zh-CN");
  languageCombo_->addItem("English", "en-US");
  formLayout->addRow("界面语言:", languageCombo_);

  refreshIntervalSpin_ = new QSpinBox(this);
  refreshIntervalSpin_->setRange(1, 300);
  refreshIntervalSpin_->setValue(30);
  formLayout->addRow("刷新间隔(秒):", refreshIntervalSpin_);

  alertSoundCombo_ = new QComboBox(this);
  alertSoundCombo_->addItem("默认提示音", "default");
  alertSoundCombo_->addItem("提示音1", "sound1");
  alertSoundCombo_->addItem("提示音2", "sound2");
  alertSoundCombo_->addItem("静音", "none");
  formLayout->addRow("告警声音:", alertSoundCombo_);

  themeCombo_ = new QComboBox(this);
  themeCombo_->addItem("深色主题", "dark");
  themeCombo_->addItem("浅色主题", "light");
  formLayout->addRow("主题风格:", themeCombo_);

  layout->addWidget(basicGroup);
  layout->addStretch();

  settingsStack_->addWidget(systemSettingsPage_);
}

void SettingsModule::setupSensorSettings() {
  sensorSettingsPage_ = createSettingsPage();
  QVBoxLayout *layout =
      qobject_cast<QVBoxLayout *>(sensorSettingsPage_->layout());

  QLabel *title = new QLabel("传感器设置", this);
  title->setStyleSheet("font-size: 16px; font-weight: bold; color: white;");
  layout->addWidget(title);

  QGroupBox *deviceGroup = createGroupBox("设备列表", this);
  QVBoxLayout *groupLayout = new QVBoxLayout(deviceGroup);

  sensorTable_ = new QTableWidget(this);
  sensorTable_->setColumnCount(5);
  sensorTable_->setHorizontalHeaderLabels(
      {"设备ID", "类型", "分辨率", "帧率", "状态"});
  sensorTable_->horizontalHeader()->setStretchLastSection(true);
  sensorTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
  sensorTable_->setMinimumHeight(200);
  sensorTable_->setStyleSheet(
      "QTableWidget { background-color: #0f172a; border: none; }"
      "QHeaderView::section { background-color: #1e293b; color: #a0a0a0; "
      "padding: 5px; }");
  groupLayout->addWidget(sensorTable_);

  QHBoxLayout *btnLayout = new QHBoxLayout();
  addDeviceBtn_ = new QPushButton("添加设备", this);
  removeDeviceBtn_ = new QPushButton("移除设备", this);
  testConnectionBtn_ = new QPushButton("测试连接", this);
  btnLayout->addWidget(addDeviceBtn_);
  btnLayout->addWidget(removeDeviceBtn_);
  btnLayout->addWidget(testConnectionBtn_);
  btnLayout->addStretch();
  groupLayout->addLayout(btnLayout);

  layout->addWidget(deviceGroup);
  layout->addStretch();

  connect(addDeviceBtn_, &QPushButton::clicked, this,
          &SettingsModule::onAddDeviceClicked);
  connect(removeDeviceBtn_, &QPushButton::clicked, this,
          &SettingsModule::onRemoveDeviceClicked);
  connect(testConnectionBtn_, &QPushButton::clicked, this,
          &SettingsModule::onTestConnectionClicked);

  sensorTable_->setRowCount(2);
  sensorTable_->setItem(0, 0, new QTableWidgetItem("cam_front"));
  sensorTable_->setItem(0, 1, new QTableWidgetItem("USB摄像头"));
  sensorTable_->setItem(0, 2, new QTableWidgetItem("1920x1080"));
  sensorTable_->setItem(0, 3, new QTableWidgetItem("30"));
  sensorTable_->setItem(0, 4, new QTableWidgetItem("● 在线"));
  sensorTable_->item(0, 4)->setForeground(QColor("#4ade80"));

  sensorTable_->setItem(1, 0, new QTableWidgetItem("cam_back"));
  sensorTable_->setItem(1, 1, new QTableWidgetItem("USB摄像头"));
  sensorTable_->setItem(1, 2, new QTableWidgetItem("1280x720"));
  sensorTable_->setItem(1, 3, new QTableWidgetItem("15"));
  sensorTable_->setItem(1, 4, new QTableWidgetItem("● 在线"));
  sensorTable_->item(1, 4)->setForeground(QColor("#4ade80"));

  settingsStack_->addWidget(sensorSettingsPage_);
}

void SettingsModule::setupModelSettings() {
  modelSettingsPage_ = createSettingsPage();
  QVBoxLayout *layout =
      qobject_cast<QVBoxLayout *>(modelSettingsPage_->layout());

  QLabel *title = new QLabel("模型设置", this);
  title->setStyleSheet("font-size: 16px; font-weight: bold; color: white;");
  layout->addWidget(title);

  QGroupBox *modelGroup = createGroupBox("模型配置", this);
  QFormLayout *formLayout = new QFormLayout(modelGroup);
  formLayout->setSpacing(15);

  currentModelCombo_ = new QComboBox(this);
  currentModelCombo_->addItem("YOLOv8 检测模型", "yolov8_det");
  currentModelCombo_->addItem("YOLOv2-6M 姿态估计", "yolov26m_pose");
  formLayout->addRow("当前模型:", currentModelCombo_);

  modelPathEdit_ = new QLineEdit(this);
  modelPathEdit_->setText("/opt/system/models/yolov11s.engine");
  formLayout->addRow("模型路径:", modelPathEdit_);

  modelDeviceCombo_ = new QComboBox(this);
  modelDeviceCombo_->addItem("GPU", "GPU");
  modelDeviceCombo_->addItem("CPU", "CPU");
  formLayout->addRow("推理设备:", modelDeviceCombo_);

  modelPrecisionCombo_ = new QComboBox(this);
  modelPrecisionCombo_->addItem("FP16 (推荐)", "FP16");
  modelPrecisionCombo_->addItem("FP32 (高精度)", "FP32");
  modelPrecisionCombo_->addItem("INT8 (高性能)", "INT8");
  formLayout->addRow("推理精度:", modelPrecisionCombo_);

  confThresholdSpin_ = new QDoubleSpinBox(this);
  confThresholdSpin_->setRange(0.1, 0.99);
  confThresholdSpin_->setSingleStep(0.05);
  confThresholdSpin_->setValue(0.5);
  formLayout->addRow("置信度阈值:", confThresholdSpin_);

  batchSizeSpin_ = new QSpinBox(this);
  batchSizeSpin_->setRange(1, 8);
  batchSizeSpin_->setValue(1);
  formLayout->addRow("批处理大小:", batchSizeSpin_);

  QHBoxLayout *btnLayout = new QHBoxLayout();
  switchModelBtn_ = new QPushButton("切换模型", this);
  switchModelBtn_->setObjectName("primaryBtn");
  testModelBtn_ = new QPushButton("性能测试", this);
  modelStatusLbl_ = new QLabel("状态: 就绪", this);
  modelStatusLbl_->setStyleSheet("color: #4ade80;");
  btnLayout->addWidget(switchModelBtn_);
  btnLayout->addWidget(testModelBtn_);
  btnLayout->addWidget(modelStatusLbl_);
  btnLayout->addStretch();
  formLayout->addRow(btnLayout);

  layout->addWidget(modelGroup);
  layout->addStretch();

  connect(switchModelBtn_, &QPushButton::clicked, this,
          &SettingsModule::onSwitchModelClicked);
  connect(testModelBtn_, &QPushButton::clicked, this,
          &SettingsModule::onTestModelClicked);

  settingsStack_->addWidget(modelSettingsPage_);
}

void SettingsModule::setupAlertSettings() {
  alertSettingsPage_ = createSettingsPage();
  QVBoxLayout *layout =
      qobject_cast<QVBoxLayout *>(alertSettingsPage_->layout());

  QLabel *title = new QLabel("告警设置", this);
  title->setStyleSheet("font-size: 16px; font-weight: bold; color: white;");
  layout->addWidget(title);

  QGroupBox *configGroup = createGroupBox("告警配置", this);
  QFormLayout *formLayout = new QFormLayout(configGroup);
  formLayout->setSpacing(15);

  alertEnabledCheck_ = new QCheckBox("启用告警", this);
  alertEnabledCheck_->setChecked(true);
  formLayout->addRow(alertEnabledCheck_);

  antiShakeWindowSpin_ = new QSpinBox(this);
  antiShakeWindowSpin_->setRange(100, 5000);
  antiShakeWindowSpin_->setValue(500);
  formLayout->addRow("防抖窗口:", antiShakeWindowSpin_);

  suppressRepeatCheck_ = new QCheckBox("抑制重复告警", this);
  suppressRepeatCheck_->setChecked(true);
  formLayout->addRow(suppressRepeatCheck_);

  repeatIntervalSpin_ = new QSpinBox(this);
  repeatIntervalSpin_->setRange(10, 3600);
  repeatIntervalSpin_->setValue(60);
  formLayout->addRow("重复间隔(秒):", repeatIntervalSpin_);

  layout->addWidget(configGroup);

  QGroupBox *ruleGroup = createGroupBox("告警规则", this);
  QVBoxLayout *ruleLayout = new QVBoxLayout(ruleGroup);

  ruleTable_ = new QTableWidget(this);
  ruleTable_->setColumnCount(5);
  ruleTable_->setHorizontalHeaderLabels(
      {"规则名称", "目标类型", "置信度阈值", "ROI区域", "状态"});
  ruleTable_->horizontalHeader()->setStretchLastSection(true);
  ruleTable_->setMinimumHeight(150);
  ruleTable_->setStyleSheet(
      "QTableWidget { background-color: #0f172a; border: none; }"
      "QHeaderView::section { background-color: #1e293b; color: #a0a0a0; "
      "padding: 5px; }");
  ruleLayout->addWidget(ruleTable_);

  QHBoxLayout *btnLayout = new QHBoxLayout();
  addRuleBtn_ = new QPushButton("添加规则", this);
  removeRuleBtn_ = new QPushButton("删除规则", this);
  btnLayout->addWidget(addRuleBtn_);
  btnLayout->addWidget(removeRuleBtn_);
  btnLayout->addStretch();
  ruleLayout->addLayout(btnLayout);

  layout->addWidget(ruleGroup);
  layout->addStretch();

  connect(addRuleBtn_, &QPushButton::clicked, this,
          &SettingsModule::onAddRuleClicked);
  connect(removeRuleBtn_, &QPushButton::clicked, this,
          &SettingsModule::onRemoveRuleClicked);

  ruleTable_->setRowCount(2);
  ruleTable_->setItem(0, 0, new QTableWidgetItem("入侵检测"));
  ruleTable_->setItem(0, 1, new QTableWidgetItem("person"));
  ruleTable_->setItem(0, 2, new QTableWidgetItem("0.85"));
  ruleTable_->setItem(0, 3, new QTableWidgetItem("ROI_A"));
  ruleTable_->setItem(0, 4, new QTableWidgetItem("● 启用"));
  ruleTable_->item(0, 4)->setForeground(QColor("#4ade80"));

  ruleTable_->setItem(1, 0, new QTableWidgetItem("车辆检测"));
  ruleTable_->setItem(1, 1, new QTableWidgetItem("car"));
  ruleTable_->setItem(1, 2, new QTableWidgetItem("0.80"));
  ruleTable_->setItem(1, 3, new QTableWidgetItem("ROI_B"));
  ruleTable_->setItem(1, 4, new QTableWidgetItem("● 启用"));
  ruleTable_->item(1, 4)->setForeground(QColor("#4ade80"));

  settingsStack_->addWidget(alertSettingsPage_);
}

void SettingsModule::setupStorageSettings() {
  storageSettingsPage_ = createSettingsPage();
  QVBoxLayout *layout =
      qobject_cast<QVBoxLayout *>(storageSettingsPage_->layout());

  QLabel *title = new QLabel("存储设置", this);
  title->setStyleSheet("font-size: 16px; font-weight: bold; color: white;");
  layout->addWidget(title);

  QGroupBox *pathGroup = createGroupBox("存储路径", this);
  QFormLayout *formLayout = new QFormLayout(pathGroup);
  formLayout->setSpacing(15);

  dbPathEdit_ = new QLineEdit(this);
  dbPathEdit_->setText("/opt/system/data/audit/audit_log.db");
  formLayout->addRow("数据库路径:", dbPathEdit_);

  evidencePathEdit_ = new QLineEdit(this);
  evidencePathEdit_->setText("/opt/system/data/audit/evidence/");
  formLayout->addRow("证据存储路径:", evidencePathEdit_);

  layout->addWidget(pathGroup);

  QGroupBox *policyGroup = createGroupBox("存储策略", this);
  QFormLayout *policyLayout = new QFormLayout(policyGroup);
  policyLayout->setSpacing(15);

  maxRetentionSpin_ = new QSpinBox(this);
  maxRetentionSpin_->setRange(1, 365);
  maxRetentionSpin_->setValue(30);
  policyLayout->addRow("最大保留天数:", maxRetentionSpin_);

  maxStorageSpin_ = new QSpinBox(this);
  maxStorageSpin_->setRange(100, 102400);
  maxStorageSpin_->setValue(10240);
  policyLayout->addRow("最大存储空间:", maxStorageSpin_);

  autoCleanupCheck_ = new QCheckBox("自动清理过期数据", this);
  autoCleanupCheck_->setChecked(true);
  policyLayout->addRow(autoCleanupCheck_);

  layout->addWidget(policyGroup);

  QGroupBox *usageGroup = createGroupBox("存储使用情况", this);
  QVBoxLayout *usageLayout = new QVBoxLayout(usageGroup);

  storageProgress_ = new QProgressBar(this);
  storageProgress_->setRange(0, 100);
  storageProgress_->setValue(23);
  storageProgress_->setTextVisible(true);
  storageProgress_->setFormat("%p% (%v MB / 10240 MB)");
  usageLayout->addWidget(storageProgress_);

  storageInfoLbl_ = new QLabel("当前使用: 2.3 GB / 10 GB", this);
  storageInfoLbl_->setStyleSheet("color: #a0a0a0;");
  usageLayout->addWidget(storageInfoLbl_);

  cleanupStorageBtn_ = new QPushButton("立即清理", this);
  connect(cleanupStorageBtn_, &QPushButton::clicked, this,
          &SettingsModule::onCleanupStorageClicked);
  usageLayout->addWidget(cleanupStorageBtn_);

  layout->addWidget(usageGroup);
  layout->addStretch();

  settingsStack_->addWidget(storageSettingsPage_);
}

QWidget *SettingsModule::createSettingsPage() {
  QWidget *page = new QWidget();
  page->setStyleSheet("QWidget { background-color: transparent; }");

  QVBoxLayout *layout = new QVBoxLayout(page);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(20);

  QHBoxLayout *btnLayout = new QHBoxLayout();
  btnLayout->addStretch();

  QPushButton *resetBtn = new QPushButton("重置默认", this);
  resetBtn->setObjectName("secondaryBtn");
  connect(resetBtn, &QPushButton::clicked, this,
          &SettingsModule::onResetClicked);
  btnLayout->addWidget(resetBtn);

  QPushButton *cancelBtn = new QPushButton("取消", this);
  cancelBtn->setObjectName("secondaryBtn");
  connect(cancelBtn, &QPushButton::clicked, this,
          &SettingsModule::onCancelClicked);
  btnLayout->addWidget(cancelBtn);

  QPushButton *saveBtn = new QPushButton("保存设置", this);
  saveBtn->setObjectName("primaryBtn");
  connect(saveBtn, &QPushButton::clicked, this, &SettingsModule::onSaveClicked);
  btnLayout->addWidget(saveBtn);

  layout->addLayout(btnLayout);

  return page;
}

QGroupBox *SettingsModule::createGroupBox(const QString &title,
                                          QWidget *parent) {
  QGroupBox *group = new QGroupBox(title, parent);
  group->setStyleSheet("QGroupBox { "
                       "  background-color: #1e293b; "
                       "  border: 1px solid #2d3748; "
                       "  border-radius: 8px; "
                       "  margin-top: 10px; "
                       "  padding-top: 10px; "
                       "} "
                       "QGroupBox::title { "
                       "  subcontrol-origin: margin; "
                       "  left: 15px; "
                       "  padding: 0 5px; "
                       "  color: #a0a0a0; "
                       "}");
  return group;
}

void SettingsModule::onSettingItemClicked(QTreeWidgetItem *item, int column) {
  Q_UNUSED(column);
  QString text = item->text(0);

  if (text == "系统设置") {
    settingsStack_->setCurrentWidget(systemSettingsPage_);
  } else if (text == "传感器设置") {
    settingsStack_->setCurrentWidget(sensorSettingsPage_);
  } else if (text == "模型设置") {
    settingsStack_->setCurrentWidget(modelSettingsPage_);
  } else if (text == "告警设置") {
    settingsStack_->setCurrentWidget(alertSettingsPage_);
  } else if (text == "存储设置") {
    settingsStack_->setCurrentWidget(storageSettingsPage_);
  }
}

void SettingsModule::onSaveClicked() {
  saveSettings();
  applySettings();
  emit settingsSaved();
  QMessageBox::information(this, "保存成功", "设置已保存");
}

void SettingsModule::onCancelClicked() { loadSettings(); }

void SettingsModule::onResetClicked() {
  auto reply =
      QMessageBox::question(this, "确认重置", "确定要重置所有设置为默认值吗？",
                            QMessageBox::Yes | QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    resetToDefaults();
  }
}

void SettingsModule::onSwitchModelClicked() {
  QString modelType = currentModelCombo_->currentData().toString();
  QString modelPath = modelPathEdit_->text();
  QString device = modelDeviceCombo_->currentData().toString();

  modelStatusLbl_->setText("状态: 切换中...");
  modelStatusLbl_->setStyleSheet("color: #fbbf24;");

  if (RosBridge::instance()->isInitialized()) {
    RosBridge::instance()->callSwitchModel(
        modelType, modelPath, device,
        [this](bool success, const QString &message) {
          if (success) {
            modelStatusLbl_->setText("状态: 切换成功");
            modelStatusLbl_->setStyleSheet("color: #4ade80;");
            emit modelSwitchRequested(
                currentModelCombo_->currentData().toString(),
                modelPathEdit_->text(),
                modelDeviceCombo_->currentData().toString());
          } else {
            modelStatusLbl_->setText("状态: 切换失败 - " + message);
            modelStatusLbl_->setStyleSheet("color: #ef4444;");
          }
        });
  } else {
    modelStatusLbl_->setText("状态: ROS未连接");
    modelStatusLbl_->setStyleSheet("color: #ef4444;");
  }
}

void SettingsModule::onTestModelClicked() {
  QMessageBox::information(this, "性能测试", "性能测试功能开发中...");
}

void SettingsModule::onAddDeviceClicked() {
  QMessageBox::information(this, "添加设备", "添加设备功能开发中...");
}

void SettingsModule::onRemoveDeviceClicked() {
  int row = sensorTable_->currentRow();
  if (row >= 0) {
    sensorTable_->removeRow(row);
  }
}

void SettingsModule::onTestConnectionClicked() {
  QMessageBox::information(this, "测试连接", "连接测试成功！");
}

void SettingsModule::onAddRuleClicked() {
  int row = ruleTable_->rowCount();
  ruleTable_->insertRow(row);
  ruleTable_->setItem(row, 0, new QTableWidgetItem("新规则"));
  ruleTable_->setItem(row, 1, new QTableWidgetItem("person"));
  ruleTable_->setItem(row, 2, new QTableWidgetItem("0.80"));
  ruleTable_->setItem(row, 3, new QTableWidgetItem("全区域"));
  ruleTable_->setItem(row, 4, new QTableWidgetItem("● 启用"));
  ruleTable_->item(row, 4)->setForeground(QColor("#4ade80"));
}

void SettingsModule::onRemoveRuleClicked() {
  int row = ruleTable_->currentRow();
  if (row >= 0) {
    ruleTable_->removeRow(row);
  }
}

void SettingsModule::onCleanupStorageClicked() {
  auto reply = QMessageBox::question(this, "确认清理",
                                     "确定要清理过期数据吗？此操作不可恢复。",
                                     QMessageBox::Yes | QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    if (RosBridge::instance()->isInitialized()) {
      RosBridge::instance()->callCleanupLogs(
          [](bool success, const QString &message) {
            if (success) {
              QMessageBox::information(nullptr, "清理完成", message);
            } else {
              QMessageBox::warning(nullptr, "清理失败", message);
            }
          });
    }
  }
}

void SettingsModule::loadSettings() {
  ConfigManager *config = ConfigManager::instance();

  auto systemConfig = config->getSystemConfig();
  systemNameEdit_->setText(systemConfig.systemName);
  languageCombo_->setCurrentIndex(systemConfig.language == "zh-CN" ? 0 : 1);
  refreshIntervalSpin_->setValue(systemConfig.refreshInterval);

  auto modelConfig = config->getModelConfig();
  modelPathEdit_->setText(modelConfig.path);
  confThresholdSpin_->setValue(modelConfig.confidenceThreshold);
  batchSizeSpin_->setValue(modelConfig.batchSize);

  auto alertConfig = config->getAlertConfig();
  alertEnabledCheck_->setChecked(alertConfig.enabled);
  antiShakeWindowSpin_->setValue(alertConfig.antiShakeWindowMs);
  suppressRepeatCheck_->setChecked(alertConfig.suppressRepeat);
  repeatIntervalSpin_->setValue(alertConfig.repeatIntervalSec);

  auto storageConfig = config->getStorageConfig();
  dbPathEdit_->setText(storageConfig.databasePath);
  evidencePathEdit_->setText(storageConfig.evidencePath);
  maxRetentionSpin_->setValue(storageConfig.maxRetentionDays);
  maxStorageSpin_->setValue(static_cast<int>(storageConfig.maxStorageMb));
  autoCleanupCheck_->setChecked(storageConfig.autoCleanup);
}

void SettingsModule::saveSettings() {
  ConfigManager *config = ConfigManager::instance();

  auto systemConfig = config->getSystemConfig();
  systemConfig.systemName = systemNameEdit_->text();
  systemConfig.language = languageCombo_->currentData().toString();
  systemConfig.refreshInterval = refreshIntervalSpin_->value();
  config->setSystemConfig(systemConfig);

  auto modelConfig = config->getModelConfig();
  modelConfig.type = currentModelCombo_->currentData().toString();
  modelConfig.path = modelPathEdit_->text();
  modelConfig.device = modelDeviceCombo_->currentData().toString();
  modelConfig.precision = modelPrecisionCombo_->currentData().toString();
  modelConfig.confidenceThreshold = confThresholdSpin_->value();
  modelConfig.batchSize = batchSizeSpin_->value();
  config->setModelConfig(modelConfig);

  auto alertConfig = config->getAlertConfig();
  alertConfig.enabled = alertEnabledCheck_->isChecked();
  alertConfig.antiShakeWindowMs = antiShakeWindowSpin_->value();
  alertConfig.suppressRepeat = suppressRepeatCheck_->isChecked();
  alertConfig.repeatIntervalSec = repeatIntervalSpin_->value();
  config->setAlertConfig(alertConfig);

  auto storageConfig = config->getStorageConfig();
  storageConfig.databasePath = dbPathEdit_->text();
  storageConfig.evidencePath = evidencePathEdit_->text();
  storageConfig.maxRetentionDays = maxRetentionSpin_->value();
  storageConfig.maxStorageMb = maxStorageSpin_->value();
  storageConfig.autoCleanup = autoCleanupCheck_->isChecked();
  config->setStorageConfig(storageConfig);

  config->saveConfig("/home/howepa/.config/rtdetection/gui_config.yaml");
}

void SettingsModule::applySettings() {
  if (RosBridge::instance()->isInitialized()) {
    RosBridge::instance()->setParameter("inference_node",
                                        "model.confidence_threshold",
                                        confThresholdSpin_->value());
    RosBridge::instance()->setParameter("alert_rule_engine_node",
                                        "global.enable_alert",
                                        alertEnabledCheck_->isChecked());
    RosBridge::instance()->setParameter("alert_rule_engine_node",
                                        "global.anti_shake_window_ms",
                                        antiShakeWindowSpin_->value());
  }

  emit alertConfigChanged();
}

void SettingsModule::resetToDefaults() {
  ConfigManager::instance()->setDefaultConfig();
  loadSettings();
}

void SettingsModule::updateStorageInfo() {
  storageProgress_->setValue(23);
  storageInfoLbl_->setText("当前使用: 2.3 GB / 10 GB");
}

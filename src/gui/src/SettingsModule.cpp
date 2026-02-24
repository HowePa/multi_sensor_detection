#include "gui/SettingsModule.hpp"
#include <QDebug>
#include <QVariant>

SettingsModule::SettingsModule(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    setupNavigation();
    setupContentArea();
    setupBasicSettings();
    setupDeviceSettings();
    setupModelSettings();
    setupLogSettings();
}

SettingsModule::~SettingsModule()
{
}

void SettingsModule::setupUI()
{
    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);
}

void SettingsModule::setupNavigation()
{
    // Create settings tree
    settingsTree = new QTreeWidget(this);
    settingsTree->setMinimumWidth(200);
    settingsTree->setMaximumWidth(200);
    settingsTree->setHeaderHidden(true);
    settingsTree->setProperty("class", QVariant("settings-tree"));
    
    // Create settings items
    QTreeWidgetItem *basicItem = new QTreeWidgetItem(settingsTree);
    basicItem->setText(0, "基础设置");
    
    QTreeWidgetItem *deviceItem = new QTreeWidgetItem(settingsTree);
    deviceItem->setText(0, "设备设置");
    
    QTreeWidgetItem *modelItem = new QTreeWidgetItem(settingsTree);
    modelItem->setText(0, "模型设置");
    
    QTreeWidgetItem *logItem = new QTreeWidgetItem(settingsTree);
    logItem->setText(0, "日志设置");
    
    settingsTree->expandAll();
    
    connect(settingsTree, &QTreeWidget::itemClicked, this, &SettingsModule::onSettingItemClicked);
    
    mainLayout->addWidget(settingsTree);
}

void SettingsModule::setupContentArea()
{
    // Create settings stack
    settingsStack = new QStackedWidget(this);
    settingsStack->setProperty("class", QVariant("settings-stack"));
    
    mainLayout->addWidget(settingsStack);
}

void SettingsModule::setupBasicSettings()
{
    // Create basic settings page
    basicSettingsPage = new QWidget(this);
    QVBoxLayout *pageLayout = new QVBoxLayout(basicSettingsPage);
    pageLayout->setContentsMargins(20, 20, 20, 20);
    pageLayout->setSpacing(20);
    
    // Create title
    QLabel *titleLabel = new QLabel("基础设置", basicSettingsPage);
    titleLabel->setProperty("class", QVariant("settings-title"));
    pageLayout->addWidget(titleLabel);
    
    // Create form layout
    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(15);
    
    // System name
    QLabel *systemNameLabel = new QLabel("系统名称", basicSettingsPage);
    systemNameEdit = new QLineEdit("RTDetection", basicSettingsPage);
    formLayout->addRow(systemNameLabel, systemNameEdit);
    
    // Language
    QLabel *languageLabel = new QLabel("界面语言", basicSettingsPage);
    languageComboBox = new QComboBox(basicSettingsPage);
    languageComboBox->addItem("中文（简体）", "zh-CN");
    languageComboBox->addItem("英文", "en-US");
    languageComboBox->setCurrentIndex(0);

    formLayout->addRow(languageLabel, languageComboBox);
    
    // Refresh interval
    QLabel *refreshIntervalLabel = new QLabel("画面刷新间隔（秒）", basicSettingsPage);
    refreshIntervalSpinBox = new QSpinBox(basicSettingsPage);
    refreshIntervalSpinBox->setMinimum(10);
    refreshIntervalSpinBox->setMaximum(300);
    refreshIntervalSpinBox->setValue(30);

    formLayout->addRow(refreshIntervalLabel, refreshIntervalSpinBox);
    
    // Alert sound
    QLabel *alertSoundLabel = new QLabel("告警声音", basicSettingsPage);
    alertSoundComboBox = new QComboBox(basicSettingsPage);
    alertSoundComboBox->addItem("默认提示音", "default");
    alertSoundComboBox->addItem("提示音1", "sound1");
    alertSoundComboBox->addItem("提示音2", "sound2");
    alertSoundComboBox->addItem("关闭声音", "none");
    alertSoundComboBox->setCurrentIndex(0);

    formLayout->addRow(alertSoundLabel, alertSoundComboBox);
    
    pageLayout->addLayout(formLayout);
    
    // Create button layout
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);
    buttonLayout->addStretch();
    
    // Cancel button
    QPushButton *cancelBtn = new QPushButton("取消", basicSettingsPage);
    cancelBtn->setProperty("class", QVariant("secondary"));
    connect(cancelBtn, &QPushButton::clicked, this, &SettingsModule::onCancelClicked);
    buttonLayout->addWidget(cancelBtn);
    
    // Save button
    QPushButton *saveBtn = new QPushButton("保存设置", basicSettingsPage);
    saveBtn->setProperty("class", QVariant("primary"));
    connect(saveBtn, &QPushButton::clicked, this, &SettingsModule::onSaveClicked);
    buttonLayout->addWidget(saveBtn);
    
    pageLayout->addLayout(buttonLayout);
    
    // Add to stack
    settingsStack->addWidget(basicSettingsPage);
}

void SettingsModule::setupDeviceSettings()
{
    // Create device settings page
    deviceSettingsPage = new QWidget(this);
    QVBoxLayout *pageLayout = new QVBoxLayout(deviceSettingsPage);
    pageLayout->setContentsMargins(20, 20, 20, 20);
    pageLayout->setSpacing(20);
    
    // Create title
    QLabel *titleLabel = new QLabel("设备设置", deviceSettingsPage);
    titleLabel->setProperty("class", QVariant("settings-title"));
    pageLayout->addWidget(titleLabel);
    
    // Create form layout
    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(15);
    
    // Device group
    QLabel *deviceGroupLabel = new QLabel("设备组", deviceSettingsPage);
    deviceGroupComboBox = new QComboBox(deviceSettingsPage);
    deviceGroupComboBox->addItem("默认设备组", "group1");
    deviceGroupComboBox->setCurrentIndex(0);

    formLayout->addRow(deviceGroupLabel, deviceGroupComboBox);
    
    // Device ID
    QLabel *deviceIdLabel = new QLabel("设备ID", deviceSettingsPage);
    deviceIdComboBox = new QComboBox(deviceSettingsPage);
    deviceIdComboBox->addItem("device-01（CSI摄像头）", "device-01");
    deviceIdComboBox->addItem("device-02（USB摄像头）", "device-02");
    deviceIdComboBox->addItem("device-03（RTSP流）", "device-03");
    deviceIdComboBox->addItem("device-04（CSI摄像头）", "device-04");
    deviceIdComboBox->setCurrentIndex(0);

    formLayout->addRow(deviceIdLabel, deviceIdComboBox);
    
    // Resolution
    QLabel *resolutionLabel = new QLabel("分辨率", deviceSettingsPage);
    resolutionComboBox = new QComboBox(deviceSettingsPage);
    resolutionComboBox->addItem("720p (1280x720)", "720p");
    resolutionComboBox->addItem("1080p (1920x1080)", "1080p");
    resolutionComboBox->addItem("480p (854x480)", "480p");
    resolutionComboBox->setCurrentIndex(0);

    formLayout->addRow(resolutionLabel, resolutionComboBox);
    
    // FPS
    QLabel *fpsLabel = new QLabel("帧率（fps）", deviceSettingsPage);
    fpsSpinBox = new QSpinBox(deviceSettingsPage);
    fpsSpinBox->setMinimum(10);
    fpsSpinBox->setMaximum(60);
    fpsSpinBox->setValue(30);

    formLayout->addRow(fpsLabel, fpsSpinBox);
    
    pageLayout->addLayout(formLayout);
    
    // Create button layout
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);
    buttonLayout->addStretch();
    
    // Cancel button
    QPushButton *cancelBtn = new QPushButton("取消", deviceSettingsPage);
    cancelBtn->setProperty("class", QVariant("secondary"));
    connect(cancelBtn, &QPushButton::clicked, this, &SettingsModule::onCancelClicked);
    buttonLayout->addWidget(cancelBtn);
    
    // Save button
    QPushButton *saveBtn = new QPushButton("保存设置", deviceSettingsPage);
    saveBtn->setProperty("class", QVariant("primary"));
    connect(saveBtn, &QPushButton::clicked, this, &SettingsModule::onSaveClicked);
    buttonLayout->addWidget(saveBtn);
    
    pageLayout->addLayout(buttonLayout);
    
    // Add to stack
    settingsStack->addWidget(deviceSettingsPage);
}

void SettingsModule::setupModelSettings()
{
    // Create model settings page
    modelSettingsPage = new QWidget(this);
    QVBoxLayout *pageLayout = new QVBoxLayout(modelSettingsPage);
    pageLayout->setContentsMargins(20, 20, 20, 20);
    pageLayout->setSpacing(20);
    
    // Create title
    QLabel *titleLabel = new QLabel("模型设置", modelSettingsPage);
    titleLabel->setProperty("class", QVariant("settings-title"));
    pageLayout->addWidget(titleLabel);
    
    // Create form layout
    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(15);
    
    // Model path
    QLabel *modelPathLabel = new QLabel("模型路径", modelSettingsPage);
    modelPathEdit = new QLineEdit("./models/yolov5s.torchscript", modelSettingsPage);
    formLayout->addRow(modelPathLabel, modelPathEdit);
    
    // Model precision
    QLabel *modelPrecisionLabel = new QLabel("推理精度", modelSettingsPage);
    modelPrecisionComboBox = new QComboBox(modelSettingsPage);
    modelPrecisionComboBox->addItem("FP16（推荐）", "fp16");
    modelPrecisionComboBox->addItem("FP32（高精度）", "fp32");
    modelPrecisionComboBox->addItem("INT8（高性能）", "int8");
    modelPrecisionComboBox->setCurrentIndex(0);

    formLayout->addRow(modelPrecisionLabel, modelPrecisionComboBox);
    
    // Batch size
    QLabel *batchSizeLabel = new QLabel("批处理大小", modelSettingsPage);
    batchSizeSpinBox = new QSpinBox(modelSettingsPage);
    batchSizeSpinBox->setMinimum(1);
    batchSizeSpinBox->setMaximum(4);
    batchSizeSpinBox->setValue(2);

    formLayout->addRow(batchSizeLabel, batchSizeSpinBox);
    
    // Confidence threshold
    QLabel *confThresholdLabel = new QLabel("置信度阈值", modelSettingsPage);
    confThresholdSpinBox = new QDoubleSpinBox(modelSettingsPage);
    confThresholdSpinBox->setMinimum(0.1);
    confThresholdSpinBox->setMaximum(0.99);
    confThresholdSpinBox->setSingleStep(0.01);
    confThresholdSpinBox->setValue(0.5);

    formLayout->addRow(confThresholdLabel, confThresholdSpinBox);
    
    pageLayout->addLayout(formLayout);
    
    // Create button layout
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);
    buttonLayout->addStretch();
    
    // Cancel button
    QPushButton *cancelBtn = new QPushButton("取消", modelSettingsPage);
    cancelBtn->setProperty("class", QVariant("secondary"));
    connect(cancelBtn, &QPushButton::clicked, this, &SettingsModule::onCancelClicked);
    buttonLayout->addWidget(cancelBtn);
    
    // Save button
    QPushButton *saveBtn = new QPushButton("保存设置", modelSettingsPage);
    saveBtn->setProperty("class", QVariant("primary"));
    connect(saveBtn, &QPushButton::clicked, this, &SettingsModule::onSaveClicked);
    buttonLayout->addWidget(saveBtn);
    
    pageLayout->addLayout(buttonLayout);
    
    // Add to stack
    settingsStack->addWidget(modelSettingsPage);
}

void SettingsModule::setupLogSettings()
{
    // Create log settings page
    logSettingsPage = new QWidget(this);
    QVBoxLayout *pageLayout = new QVBoxLayout(logSettingsPage);
    pageLayout->setContentsMargins(20, 20, 20, 20);
    pageLayout->setSpacing(20);
    
    // Create title
    QLabel *titleLabel = new QLabel("日志设置", logSettingsPage);
    titleLabel->setProperty("class", QVariant("settings-title"));
    pageLayout->addWidget(titleLabel);
    
    // Create form layout
    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(15);
    
    // Log path
    QLabel *logPathLabel = new QLabel("日志存储路径", logSettingsPage);
    logPathEdit = new QLineEdit("./logs", logSettingsPage);
    formLayout->addRow(logPathLabel, logPathEdit);
    
    // Log level
    QLabel *logLevelLabel = new QLabel("日志级别", logSettingsPage);
    logLevelComboBox = new QComboBox(logSettingsPage);
    logLevelComboBox->addItem("信息（info）", "info");
    logLevelComboBox->addItem("警告（warning）", "warning");
    logLevelComboBox->addItem("错误（error）", "error");
    logLevelComboBox->addItem("调试（debug）", "debug");
    logLevelComboBox->setCurrentIndex(0);

    formLayout->addRow(logLevelLabel, logLevelComboBox);
    
    // Log retention
    QLabel *logRetentionLabel = new QLabel("日志保留天数", logSettingsPage);
    logRetentionSpinBox = new QSpinBox(logSettingsPage);
    logRetentionSpinBox->setMinimum(7);
    logRetentionSpinBox->setMaximum(90);
    logRetentionSpinBox->setValue(30);

    formLayout->addRow(logRetentionLabel, logRetentionSpinBox);
    
    // Log compression
    QLabel *logCompressionLabel = new QLabel("日志压缩", logSettingsPage);
    logCompressionComboBox = new QComboBox(logSettingsPage);
    logCompressionComboBox->addItem("Zstandard（推荐）", "zstd");
    logCompressionComboBox->addItem("Gzip", "gzip");
    logCompressionComboBox->addItem("不压缩", "none");
    logCompressionComboBox->setCurrentIndex(0);

    formLayout->addRow(logCompressionLabel, logCompressionComboBox);
    
    pageLayout->addLayout(formLayout);
    
    // Create button layout
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);
    buttonLayout->addStretch();
    
    // Cancel button
    QPushButton *cancelBtn = new QPushButton("取消", logSettingsPage);
    cancelBtn->setProperty("class", QVariant("secondary"));
    connect(cancelBtn, &QPushButton::clicked, this, &SettingsModule::onCancelClicked);
    buttonLayout->addWidget(cancelBtn);
    
    // Save button
    QPushButton *saveBtn = new QPushButton("保存设置", logSettingsPage);
    saveBtn->setProperty("class", QVariant("primary"));
    connect(saveBtn, &QPushButton::clicked, this, &SettingsModule::onSaveClicked);
    buttonLayout->addWidget(saveBtn);
    
    pageLayout->addLayout(buttonLayout);
    
    // Add to stack
    settingsStack->addWidget(logSettingsPage);
}

void SettingsModule::onSettingItemClicked(QTreeWidgetItem *item, int column)
{
    // Get item text
    QString text = item->text(column);
    
    // Switch to corresponding settings page
    if (text == "基础设置") {
        settingsStack->setCurrentWidget(basicSettingsPage);
    } else if (text == "设备设置") {
        settingsStack->setCurrentWidget(deviceSettingsPage);
    } else if (text == "模型设置") {
        settingsStack->setCurrentWidget(modelSettingsPage);
    } else if (text == "日志设置") {
        settingsStack->setCurrentWidget(logSettingsPage);
    }
}

void SettingsModule::onSaveClicked()
{
    // Save settings (implementation would depend on how settings are stored)
    // For demonstration purposes, we'll just print a message
    qDebug() << "Settings saved";
}

void SettingsModule::onCancelClicked()
{
    // Cancel settings changes (implementation would depend on how settings are managed)
    // For demonstration purposes, we'll just print a message
    qDebug() << "Settings cancelled";
}
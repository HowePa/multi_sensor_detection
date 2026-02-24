#include "gui/LogsModule.hpp"
#include <QVariant>

LogsModule::LogsModule(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    setupSearchBar();
    setupLogTable();
    populateLogTable();
}

LogsModule::~LogsModule()
{
}

void LogsModule::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);
}

void LogsModule::setupSearchBar()
{
    // Create search layout
    searchLayout = new QHBoxLayout();
    searchLayout->setSpacing(10);
    
    // Create search input
    searchInput = new QLineEdit(this);
    searchInput->setPlaceholderText("输入关键词搜索日志...");
    
    // Create search button
    searchBtn = new QPushButton("搜索", this);
    searchBtn->setProperty("class", QVariant("primary"));
    
    // Create clear button
    clearBtn = new QPushButton("清空", this);
    clearBtn->setProperty("class", QVariant("secondary"));
    
    // Add widgets to layout
    searchLayout->addWidget(searchInput);
    searchLayout->addWidget(searchBtn);
    searchLayout->addWidget(clearBtn);
    
    // Add search layout to main layout
    mainLayout->addLayout(searchLayout);
    
    // Connect signals
    connect(searchBtn, &QPushButton::clicked, this, &LogsModule::onSearchClicked);
    connect(clearBtn, &QPushButton::clicked, this, &LogsModule::onClearClicked);
}

void LogsModule::setupLogTable()
{
    // Create log table
    logTable = new QTableWidget(this);
    logTable->setRowCount(0);
    logTable->setColumnCount(4);
    logTable->setHorizontalHeaderLabels({"时间", "日志类型", "设备ID", "日志内容"});
    
    // Set column widths
    logTable->setColumnWidth(0, 150);
    logTable->setColumnWidth(1, 100);
    logTable->setColumnWidth(2, 100);
    logTable->horizontalHeader()->setStretchLastSection(true);
    
    // Add table to main layout
    mainLayout->addWidget(logTable);
}

void LogsModule::populateLogTable()
{
    // Create log data
    struct LogData {
        QString time;
        QString level;
        QString levelStyle;
        QString deviceId;
        QString content;
    };
    
    std::vector<LogData> logData = {
        {"2024-10-01 09:58:23", "告警", "log-warning", "device-01", "检测到异常人员，置信度0.92，触发告警"},
        {"2024-10-01 09:55:10", "信息", "log-info", "device-02", "设备正常采集，帧率30fps，无异常"},
        {"2024-10-01 09:50:05", "信息", "log-info", "system", "模型热更新完成，当前模型：yolov5s.torchscript"},
        {"2024-10-01 09:45:32", "错误", "log-error", "device-03", "RTSP流短暂中断，已自动重连成功"},
        {"2024-10-01 09:40:18", "信息", "log-info", "system", "系统启动完成，所有节点正常运行"}
    };
    
    // Populate table
    for (int i = 0; i < logData.size(); i++) {
        logTable->insertRow(i);
        
        // Time
        QTableWidgetItem *timeItem = new QTableWidgetItem(logData[i].time);
        timeItem->setFlags(Qt::ItemIsEnabled);
        logTable->setItem(i, 0, timeItem);
        
        // Level
        QTableWidgetItem *levelItem = new QTableWidgetItem(logData[i].level);
        levelItem->setFlags(Qt::ItemIsEnabled);
        if (logData[i].levelStyle == "log-info") {
            levelItem->setBackgroundColor(QColor(232, 244, 248));
            levelItem->setForeground(QColor(66, 153, 225));
        } else if (logData[i].levelStyle == "log-warning") {
            levelItem->setBackgroundColor(QColor(254, 247, 251));
            levelItem->setForeground(QColor(237, 137, 54));
        } else if (logData[i].levelStyle == "log-error") {
            levelItem->setBackgroundColor(QColor(253, 242, 248));
            levelItem->setForeground(QColor(229, 62, 62));
        }
        logTable->setItem(i, 1, levelItem);
        
        // Device ID
        QTableWidgetItem *deviceItem = new QTableWidgetItem(logData[i].deviceId);
        deviceItem->setFlags(Qt::ItemIsEnabled);
        logTable->setItem(i, 2, deviceItem);
        
        // Content
        QTableWidgetItem *contentItem = new QTableWidgetItem(logData[i].content);
        contentItem->setFlags(Qt::ItemIsEnabled);
        logTable->setItem(i, 3, contentItem);
    }
}

void LogsModule::onSearchClicked()
{
    // Get search keyword
    QString keyword = searchInput->text().trimmed().toLower();
    
    // Filter log entries
    for (int i = 0; i < logTable->rowCount(); i++) {
        bool match = false;
        
        for (int j = 0; j < logTable->columnCount(); j++) {
            QTableWidgetItem *item = logTable->item(i, j);
            if (item && item->text().toLower().contains(keyword)) {
                match = true;
                break;
            }
        }
        
        logTable->setRowHidden(i, !match);
    }
}

void LogsModule::onClearClicked()
{
    // Clear search input
    searchInput->clear();
    
    // Show all log entries
    for (int i = 0; i < logTable->rowCount(); i++) {
        logTable->setRowHidden(i, false);
    }
}
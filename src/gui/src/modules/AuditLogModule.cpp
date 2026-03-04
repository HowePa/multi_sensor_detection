#include "gui/modules/AuditLogModule.hpp"
#include "gui/core/RosBridge.hpp"
#include <QFileDialog>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QTextStream>

AuditLogModule::AuditLogModule(QWidget* parent)
    : QWidget(parent)
    , selectedRow_(-1)
{
    setupUI();
    loadSampleData();
    
    if (RosBridge::instance()->isInitialized()) {
        connect(RosBridge::instance(), &RosBridge::alertReceived,
                this, &AuditLogModule::onAlertReceived, Qt::QueuedConnection);
    }
}

void AuditLogModule::setupUI()
{
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(20, 20, 20, 20);
    mainLayout_->setSpacing(15);
    
    setupSearchBar();
    
    splitter_ = new QSplitter(Qt::Horizontal, this);
    splitter_->setHandleWidth(10);
    splitter_->setStyleSheet("QSplitter::handle { background-color: #2d3748; }");
    
    leftPanel_ = new QWidget();
    leftLayout_ = new QVBoxLayout(leftPanel_);
    leftLayout_->setContentsMargins(0, 0, 0, 0);
    leftLayout_->setSpacing(10);
    
    setupLogTable();
    
    rightPanel_ = new QWidget();
    rightPanel_->setMinimumWidth(300);
    rightPanel_->setMaximumWidth(400);
    rightLayout_ = new QVBoxLayout(rightPanel_);
    rightLayout_->setContentsMargins(10, 10, 10, 10);
    rightLayout_->setSpacing(10);
    
    setupDetailPanel();
    
    splitter_->addWidget(leftPanel_);
    splitter_->addWidget(rightPanel_);
    splitter_->setStretchFactor(0, 2);
    splitter_->setStretchFactor(1, 1);
    
    mainLayout_->addWidget(splitter_, 1);
    
    setupActionBar();
}

void AuditLogModule::setupSearchBar()
{
    searchLayout_ = new QHBoxLayout();
    searchLayout_->setSpacing(10);
    
    QLabel* startLabel = new QLabel("开始时间:", this);
    startLabel->setStyleSheet("color: #a0a0a0;");
    searchLayout_->addWidget(startLabel);
    
    startTimeEdit_ = new QDateTimeEdit(this);
    startTimeEdit_->setCalendarPopup(true);
    startTimeEdit_->setDateTime(QDateTime::currentDateTime().addDays(-1));
    startTimeEdit_->setDisplayFormat("yyyy-MM-dd HH:mm");
    searchLayout_->addWidget(startTimeEdit_);
    
    QLabel* endLabel = new QLabel("结束时间:", this);
    endLabel->setStyleSheet("color: #a0a0a0;");
    searchLayout_->addWidget(endLabel);
    
    endTimeEdit_ = new QDateTimeEdit(this);
    endTimeEdit_->setCalendarPopup(true);
    endTimeEdit_->setDateTime(QDateTime::currentDateTime());
    endTimeEdit_->setDisplayFormat("yyyy-MM-dd HH:mm");
    searchLayout_->addWidget(endTimeEdit_);
    
    searchLayout_->addSpacing(20);
    
    QLabel* levelLabel = new QLabel("级别:", this);
    levelLabel->setStyleSheet("color: #a0a0a0;");
    searchLayout_->addWidget(levelLabel);
    
    levelFilterCombo_ = new QComboBox(this);
    levelFilterCombo_->addItem("全部", -1);
    levelFilterCombo_->addItem("INFO", 0);
    levelFilterCombo_->addItem("WARNING", 1);
    levelFilterCombo_->addItem("ERROR", 2);
    levelFilterCombo_->addItem("CRITICAL", 3);
    searchLayout_->addWidget(levelFilterCombo_);
    
    QLabel* sourceLabel = new QLabel("来源:", this);
    sourceLabel->setStyleSheet("color: #a0a0a0;");
    searchLayout_->addWidget(sourceLabel);
    
    sourceFilterCombo_ = new QComboBox(this);
    sourceFilterCombo_->addItem("全部", QString());
    sourceFilterCombo_->addItem("cam_front", "cam_front");
    sourceFilterCombo_->addItem("cam_back", "cam_back");
    sourceFilterCombo_->addItem("coordinator_node", "coordinator_node");
    sourceFilterCombo_->addItem("inference_node", "inference_node");
    searchLayout_->addWidget(sourceFilterCombo_);
    
    searchLayout_->addSpacing(20);
    
    searchInput_ = new QLineEdit(this);
    searchInput_->setPlaceholderText("输入关键词搜索...");
    connect(searchInput_, &QLineEdit::textChanged, this, &AuditLogModule::onSearchTextChanged);
    searchLayout_->addWidget(searchInput_, 1);
    
    searchBtn_ = new QPushButton("搜索", this);
    searchBtn_->setObjectName("primaryBtn");
    connect(searchBtn_, &QPushButton::clicked, this, &AuditLogModule::onSearchClicked);
    searchLayout_->addWidget(searchBtn_);
    
    clearBtn_ = new QPushButton("清空", this);
    clearBtn_->setObjectName("secondaryBtn");
    connect(clearBtn_, &QPushButton::clicked, this, &AuditLogModule::clearLogs);
    searchLayout_->addWidget(clearBtn_);
    
    mainLayout_->addLayout(searchLayout_);
    
    connect(startTimeEdit_, &QDateTimeEdit::dateTimeChanged, this, &AuditLogModule::onFilterChanged);
    connect(endTimeEdit_, &QDateTimeEdit::dateTimeChanged, this, &AuditLogModule::onFilterChanged);
    connect(levelFilterCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &AuditLogModule::onFilterChanged);
    connect(sourceFilterCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &AuditLogModule::onFilterChanged);
}

void AuditLogModule::setupLogTable()
{
    logTable_ = new QTableWidget(this);
    logTable_->setColumnCount(5);
    logTable_->setHorizontalHeaderLabels({"时间", "级别", "来源", "类别", "描述"});
    logTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    logTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    logTable_->setAlternatingRowColors(true);
    logTable_->verticalHeader()->setVisible(false);
    logTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    logTable_->setStyleSheet(
        "QTableWidget { background-color: #1e293b; border: none; gridline-color: #2d3748; }"
        "QTableWidget::item { padding: 8px; }"
        "QTableWidget::item:selected { background-color: #3b82f6; }"
        "QHeaderView::section { background-color: #2d3748; color: #a0a0a0; padding: 8px; border: none; }"
    );
    
    logTable_->setColumnWidth(0, 150);
    logTable_->setColumnWidth(1, 80);
    logTable_->setColumnWidth(2, 120);
    logTable_->setColumnWidth(3, 120);
    logTable_->horizontalHeader()->setStretchLastSection(true);
    
    connect(logTable_, &QTableWidget::cellClicked, this, &AuditLogModule::onLogItemClicked);
    connect(logTable_, &QTableWidget::cellDoubleClicked, this, &AuditLogModule::onLogItemDoubleClicked);
    
    leftLayout_->addWidget(logTable_);
}

void AuditLogModule::setupDetailPanel()
{
    rightPanel_->setStyleSheet(
        "QWidget { background-color: #1e293b; border-radius: 8px; }"
    );
    
    detailTitle_ = new QLabel("日志详情", this);
    detailTitle_->setStyleSheet("font-size: 14px; font-weight: bold; color: white;");
    rightLayout_->addWidget(detailTitle_);
    
    QFrame* separator = new QFrame();
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("background-color: #2d3748;");
    rightLayout_->addWidget(separator);
    
    auto addDetailItem = [this](const QString& label, QLabel*& valueLabel) {
        QWidget* item = new QWidget();
        QVBoxLayout* layout = new QVBoxLayout(item);
        layout->setContentsMargins(0, 5, 0, 5);
        layout->setSpacing(3);
        
        QLabel* titleLabel = new QLabel(label, this);
        titleLabel->setStyleSheet("color: #808080; font-size: 11px;");
        layout->addWidget(titleLabel);
        
        valueLabel = new QLabel("-", this);
        valueLabel->setStyleSheet("color: white; font-size: 12px;");
        valueLabel->setWordWrap(true);
        layout->addWidget(valueLabel);
        
        rightLayout_->addWidget(item);
        return item;
    };
    
    addDetailItem("告警ID", detailId_);
    addDetailItem("时间", detailTime_);
    addDetailItem("级别", detailLevel_);
    addDetailItem("来源节点", detailSource_);
    addDetailItem("告警类别", detailCategory_);
    addDetailItem("描述", detailDescription_);
    addDetailItem("置信度", detailConfidence_);
    addDetailItem("证据路径", detailEvidencePath_);
    
    rightLayout_->addSpacing(10);
    
    QLabel* evidenceTitle = new QLabel("证据预览", this);
    evidenceTitle->setStyleSheet("color: #808080; font-size: 11px;");
    rightLayout_->addWidget(evidenceTitle);
    
    evidencePreview_ = new QLabel(this);
    evidencePreview_->setMinimumHeight(150);
    evidencePreview_->setAlignment(Qt::AlignCenter);
    evidencePreview_->setStyleSheet(
        "background-color: #0f172a; border-radius: 4px; color: #606060;"
    );
    evidencePreview_->setText("无证据图片");
    rightLayout_->addWidget(evidencePreview_);
    
    rightLayout_->addStretch();
}

void AuditLogModule::setupActionBar()
{
    QHBoxLayout* actionLayout = new QHBoxLayout();
    actionLayout->setSpacing(10);
    
    actionLayout->addStretch();
    
    exportCsvBtn_ = new QPushButton("导出CSV", this);
    exportCsvBtn_->setObjectName("secondaryBtn");
    connect(exportCsvBtn_, &QPushButton::clicked, this, &AuditLogModule::onExportCsvClicked);
    actionLayout->addWidget(exportCsvBtn_);
    
    exportJsonBtn_ = new QPushButton("导出JSON", this);
    exportJsonBtn_->setObjectName("secondaryBtn");
    connect(exportJsonBtn_, &QPushButton::clicked, this, &AuditLogModule::onExportJsonClicked);
    actionLayout->addWidget(exportJsonBtn_);
    
    exportPdfBtn_ = new QPushButton("导出PDF报告", this);
    exportPdfBtn_->setObjectName("secondaryBtn");
    connect(exportPdfBtn_, &QPushButton::clicked, this, &AuditLogModule::onExportPdfClicked);
    actionLayout->addWidget(exportPdfBtn_);
    
    cleanupBtn_ = new QPushButton("清理过期日志", this);
    cleanupBtn_->setObjectName("secondaryBtn");
    connect(cleanupBtn_, &QPushButton::clicked, this, &AuditLogModule::onCleanupClicked);
    actionLayout->addWidget(cleanupBtn_);
    
    mainLayout_->addLayout(actionLayout);
}

void AuditLogModule::loadSampleData()
{
    allLogs_.clear();
    
    LogEntry entry;
    entry.id = "alert-001";
    entry.timestamp = QDateTime::currentDateTime().addSecs(-300);
    entry.level = 3;
    entry.source = "cam_front";
    entry.category = "intrusion_detection";
    entry.description = "检测到入侵人员，置信度0.92，位于ROI_A区域";
    entry.confidence = 0.92f;
    entry.evidencePath = "/opt/system/data/audit/evidence/alert_001.jpg";
    allLogs_.append(entry);
    
    entry.id = "alert-002";
    entry.timestamp = QDateTime::currentDateTime().addSecs(-600);
    entry.level = 1;
    entry.source = "cam_front";
    entry.category = "vehicle_detection";
    entry.description = "检测到可疑车辆，置信度0.78";
    entry.confidence = 0.78f;
    entry.evidencePath = "";
    allLogs_.append(entry);
    
    entry.id = "alert-003";
    entry.timestamp = QDateTime::currentDateTime().addSecs(-900);
    entry.level = 0;
    entry.source = "coordinator_node";
    entry.category = "system_status";
    entry.description = "系统同步恢复正常";
    entry.confidence = 1.0f;
    entry.evidencePath = "";
    allLogs_.append(entry);
    
    entry.id = "alert-004";
    entry.timestamp = QDateTime::currentDateTime().addSecs(-1200);
    entry.level = 2;
    entry.source = "sensor_node";
    entry.category = "device_error";
    entry.description = "GPS信号丢失，正在重连";
    entry.confidence = 1.0f;
    entry.evidencePath = "";
    allLogs_.append(entry);
    
    filterLogs();
}

void AuditLogModule::filterLogs()
{
    logTable_->setRowCount(0);
    
    QDateTime start = startTimeEdit_->dateTime();
    QDateTime end = endTimeEdit_->dateTime();
    int levelFilter = levelFilterCombo_->currentData().toInt();
    QString sourceFilter = sourceFilterCombo_->currentData().toString();
    QString keyword = searchInput_->text().toLower();
    
    for (const LogEntry& entry : allLogs_) {
        if (entry.timestamp < start || entry.timestamp > end) continue;
        if (levelFilter >= 0 && entry.level != levelFilter) continue;
        if (!sourceFilter.isEmpty() && entry.source != sourceFilter) continue;
        if (!keyword.isEmpty()) {
            QString searchText = QString("%1 %2 %3")
                .arg(entry.description, entry.source, entry.category).toLower();
            if (!searchText.contains(keyword)) continue;
        }
        
        int row = logTable_->rowCount();
        logTable_->insertRow(row);
        
        QTableWidgetItem* timeItem = new QTableWidgetItem(entry.timestamp.toString("yyyy-MM-dd HH:mm:ss"));
        timeItem->setData(Qt::UserRole, entry.id);
        logTable_->setItem(row, 0, timeItem);
        
        QTableWidgetItem* levelItem = new QTableWidgetItem(levelToString(entry.level));
        levelItem->setBackground(levelToColor(entry.level));
        logTable_->setItem(row, 1, levelItem);
        
        logTable_->setItem(row, 2, new QTableWidgetItem(entry.source));
        logTable_->setItem(row, 3, new QTableWidgetItem(entry.category));
        logTable_->setItem(row, 4, new QTableWidgetItem(entry.description));
    }
}

void AuditLogModule::onSearchClicked()
{
    filterLogs();
}

void AuditLogModule::onSearchTextChanged(const QString& text)
{
    Q_UNUSED(text);
    filterLogs();
}

void AuditLogModule::onFilterChanged()
{
    filterLogs();
}

void AuditLogModule::onLogItemClicked(int row, int column)
{
    Q_UNUSED(column);
    showLogDetail(row);
}

void AuditLogModule::onLogItemDoubleClicked(int row, int column)
{
    Q_UNUSED(column);
    showLogDetail(row);
}

void AuditLogModule::showLogDetail(int row)
{
    selectedRow_ = row;
    QTableWidgetItem* idItem = logTable_->item(row, 0);
    if (!idItem) return;
    
    QString id = idItem->data(Qt::UserRole).toString();
    
    for (const LogEntry& entry : allLogs_) {
        if (entry.id == id) {
            detailId_->setText(entry.id);
            detailTime_->setText(entry.timestamp.toString("yyyy-MM-dd HH:mm:ss.zzz"));
            detailLevel_->setText(levelToString(entry.level));
            detailLevel_->setStyleSheet(QString("color: %1;").arg(levelToColor(entry.level).name()));
            detailSource_->setText(entry.source);
            detailCategory_->setText(entry.category);
            detailDescription_->setText(entry.description);
            detailConfidence_->setText(QString("%1%").arg(entry.confidence * 100, 0, 'f', 0));
            detailEvidencePath_->setText(entry.evidencePath.isEmpty() ? "无" : entry.evidencePath);
            
            if (!entry.evidencePath.isEmpty()) {
                QImage image(entry.evidencePath);
                if (!image.isNull()) {
                    evidencePreview_->setPixmap(QPixmap::fromImage(image).scaled(
                        evidencePreview_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
                } else {
                    evidencePreview_->setText("无法加载图片");
                }
            } else {
                evidencePreview_->setText("无证据图片");
                evidencePreview_->setPixmap(QPixmap());
            }
            break;
        }
    }
}

void AuditLogModule::clearDetailPanel()
{
    detailId_->setText("-");
    detailTime_->setText("-");
    detailLevel_->setText("-");
    detailSource_->setText("-");
    detailCategory_->setText("-");
    detailDescription_->setText("-");
    detailConfidence_->setText("-");
    detailEvidencePath_->setText("-");
    evidencePreview_->setText("无证据图片");
    evidencePreview_->setPixmap(QPixmap());
}

void AuditLogModule::onExportCsvClicked()
{
    QString path = QFileDialog::getSaveFileName(this, "导出CSV", "", "CSV Files (*.csv)");
    if (path.isEmpty()) return;
    
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "时间,级别,来源,类别,描述\n";
        
        for (int row = 0; row < logTable_->rowCount(); ++row) {
            QStringList rowData;
            for (int col = 0; col < logTable_->columnCount(); ++col) {
                rowData << logTable_->item(row, col)->text();
            }
            out << rowData.join(",") << "\n";
        }
        
        file.close();
        QMessageBox::information(this, "导出成功", QString("日志已导出到:\n%1").arg(path));
    }
}

void AuditLogModule::onExportJsonClicked()
{
    QString path = QFileDialog::getSaveFileName(this, "导出JSON", "", "JSON Files (*.json)");
    if (path.isEmpty()) return;
    
    QJsonArray jsonArray;
    
    for (const LogEntry& entry : allLogs_) {
        QJsonObject obj;
        obj["id"] = entry.id;
        obj["timestamp"] = entry.timestamp.toString(Qt::ISODate);
        obj["level"] = entry.level;
        obj["source"] = entry.source;
        obj["category"] = entry.category;
        obj["description"] = entry.description;
        obj["confidence"] = entry.confidence;
        obj["evidence_path"] = entry.evidencePath;
        jsonArray.append(obj);
    }
    
    QJsonDocument doc(jsonArray);
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
        QMessageBox::information(this, "导出成功", QString("日志已导出到:\n%1").arg(path));
    }
}

void AuditLogModule::onExportPdfClicked()
{
    QString path = QFileDialog::getSaveFileName(this, "导出PDF", "", "PDF Files (*.pdf)");
    if (path.isEmpty()) return;
    
    QMessageBox::information(this, "提示", "PDF导出功能开发中...");
}

void AuditLogModule::onCleanupClicked()
{
    auto reply = QMessageBox::question(this, "确认清理", 
        "确定要清理过期日志吗？此操作不可恢复。",
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        if (RosBridge::instance()->isInitialized()) {
            RosBridge::instance()->callCleanupLogs([](bool success, const QString& message) {
                if (success) {
                    QMessageBox::information(nullptr, "清理完成", message);
                } else {
                    QMessageBox::warning(nullptr, "清理失败", message);
                }
            });
        }
    }
}

void AuditLogModule::onAlertReceived(const message::msg::Alert& alert)
{
    LogEntry entry;
    entry.id = QString::fromStdString(alert.alert_id);
    entry.timestamp = QDateTime::fromMSecsSinceEpoch(
        alert.header.stamp.sec * 1000LL + alert.header.stamp.nanosec / 1000000LL);
    entry.level = alert.level;
    entry.source = QString::fromStdString(alert.source_sensor_id);
    entry.category = QString::fromStdString(alert.category);
    entry.description = QString::fromStdString(alert.description);
    entry.confidence = alert.confidence;
    entry.evidencePath = QString::fromStdString(alert.evidence_path);
    
    allLogs_.prepend(entry);
    filterLogs();
}

void AuditLogModule::refreshLogs()
{
    filterLogs();
}

void AuditLogModule::clearLogs()
{
    searchInput_->clear();
    levelFilterCombo_->setCurrentIndex(0);
    sourceFilterCombo_->setCurrentIndex(0);
    startTimeEdit_->setDateTime(QDateTime::currentDateTime().addDays(-1));
    endTimeEdit_->setDateTime(QDateTime::currentDateTime());
    clearDetailPanel();
    filterLogs();
}

QString AuditLogModule::levelToString(uint8_t level) const
{
    switch (level) {
        case 0: return "INFO";
        case 1: return "WARNING";
        case 2: return "ERROR";
        case 3: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

QColor AuditLogModule::levelToColor(uint8_t level) const
{
    switch (level) {
        case 0: return QColor(59, 130, 246);
        case 1: return QColor(251, 191, 36);
        case 2: return QColor(239, 68, 68);
        case 3: return QColor(220, 38, 38);
        default: return QColor(128, 128, 128);
    }
}

#include "gui/modules/AlertModule.hpp"
#include "gui/core/RosBridge.hpp"
#include "gui/core/SoundPlayer.hpp"
#include <QButtonGroup>

AlertModule::AlertModule(QWidget* parent)
    : QWidget(parent)
    , currentFilter_(0)
    , pendingCount_(0)
    , confirmedCount_(0)
    , ignoredCount_(0)
    , alertEnabled_(true)
    , soundEnabled_(true)
{
    setupUI();
    
    statsTimer_ = new QTimer(this);
    connect(statsTimer_, &QTimer::timeout, this, &AlertModule::updateStatistics);
    statsTimer_->start(5000);
    
    if (RosBridge::instance()->isInitialized()) {
        RosBridge::instance()->subscribeAlert("/alerts");
        RosBridge::instance()->subscribeAlertArray("/alerts_array");
        
        connect(RosBridge::instance(), &RosBridge::alertReceived,
                this, &AlertModule::onAlertReceived, Qt::QueuedConnection);
        connect(RosBridge::instance(), &RosBridge::alertArrayReceived,
                this, &AlertModule::onAlertArrayReceived, Qt::QueuedConnection);
    }
}

AlertModule::~AlertModule()
{
    if (statsTimer_) {
        statsTimer_->stop();
    }
    
    qDeleteAll(alertWidgets_);
    alertWidgets_.clear();
}

void AlertModule::setupUI()
{
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(20, 20, 20, 20);
    mainLayout_->setSpacing(15);
    
    setupFilterBar();
    setupAlertList();
    setupStatistics();
}

void AlertModule::setupFilterBar()
{
    filterLayout_ = new QHBoxLayout();
    filterLayout_->setSpacing(10);
    
    QButtonGroup* filterGroup = new QButtonGroup(this);
    filterGroup->setExclusive(true);
    
    allFilterBtn_ = new QPushButton("全部", this);
    allFilterBtn_->setCheckable(true);
    allFilterBtn_->setChecked(true);
    allFilterBtn_->setObjectName("filterBtn");
    filterGroup->addButton(allFilterBtn_, 0);
    filterLayout_->addWidget(allFilterBtn_);
    
    pendingFilterBtn_ = new QPushButton("待处理", this);
    pendingFilterBtn_->setCheckable(true);
    pendingFilterBtn_->setObjectName("filterBtn");
    filterGroup->addButton(pendingFilterBtn_, 1);
    filterLayout_->addWidget(pendingFilterBtn_);
    
    confirmedFilterBtn_ = new QPushButton("已确认", this);
    confirmedFilterBtn_->setCheckable(true);
    confirmedFilterBtn_->setObjectName("filterBtn");
    filterGroup->addButton(confirmedFilterBtn_, 2);
    filterLayout_->addWidget(confirmedFilterBtn_);
    
    ignoredFilterBtn_ = new QPushButton("已忽略", this);
    ignoredFilterBtn_->setCheckable(true);
    ignoredFilterBtn_->setObjectName("filterBtn");
    filterGroup->addButton(ignoredFilterBtn_, 3);
    filterLayout_->addWidget(ignoredFilterBtn_);
    
    filterLayout_->addStretch();
    
    enableAlertBtn_ = new QPushButton("启用告警", this);
    enableAlertBtn_->setCheckable(true);
    enableAlertBtn_->setChecked(true);
    enableAlertBtn_->setObjectName("toggleBtn");
    connect(enableAlertBtn_, &QPushButton::toggled, this, &AlertModule::setAlertEnabled);
    filterLayout_->addWidget(enableAlertBtn_);
    
    soundBtn_ = new QPushButton("静音", this);
    soundBtn_->setCheckable(true);
    soundBtn_->setChecked(false);
    soundBtn_->setObjectName("toggleBtn");
    connect(soundBtn_, &QPushButton::toggled, this, &AlertModule::setSoundEnabled);
    filterLayout_->addWidget(soundBtn_);
    
    clearBtn_ = new QPushButton("清空已处理", this);
    clearBtn_->setObjectName("secondaryBtn");
    connect(clearBtn_, &QPushButton::clicked, this, &AlertModule::clearProcessedAlerts);
    filterLayout_->addWidget(clearBtn_);
    
    mainLayout_->addLayout(filterLayout_);
    
    connect(filterGroup, QOverload<int>::of(&QButtonGroup::idClicked),
            this, &AlertModule::onFilterChanged);
}

void AlertModule::setupAlertList()
{
    scrollArea_ = new QScrollArea(this);
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea_->setStyleSheet(
        "QScrollArea { border: none; background-color: transparent; }"
        "QScrollBar:vertical { width: 8px; background-color: #1a1a2e; }"
        "QScrollBar::handle:vertical { background-color: #3a3a5e; border-radius: 4px; }"
    );
    
    alertListWidget_ = new QWidget();
    alertListLayout_ = new QVBoxLayout(alertListWidget_);
    alertListLayout_->setContentsMargins(0, 0, 0, 0);
    alertListLayout_->setSpacing(10);
    alertListLayout_->addStretch();
    
    scrollArea_->setWidget(alertListWidget_);
    mainLayout_->addWidget(scrollArea_, 1);
}

void AlertModule::setupStatistics()
{
    statsWidget_ = new QWidget(this);
    statsWidget_->setStyleSheet(
        "QWidget { background-color: #1e293b; border-radius: 8px; }"
    );
    
    QHBoxLayout* statsLayout = new QHBoxLayout(statsWidget_);
    statsLayout->setContentsMargins(20, 15, 20, 15);
    statsLayout->setSpacing(30);
    
    auto createStatItem = [this, &statsLayout](const QString& label, QLabel*& valueLabel) {
        QWidget* item = new QWidget();
        QVBoxLayout* layout = new QVBoxLayout(item);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(5);
        
        QLabel* titleLabel = new QLabel(label, this);
        titleLabel->setStyleSheet("color: #808080; font-size: 12px;");
        layout->addWidget(titleLabel);
        
        valueLabel = new QLabel("0", this);
        valueLabel->setStyleSheet("color: white; font-size: 24px; font-weight: bold;");
        layout->addWidget(valueLabel);
        
        statsLayout->addWidget(item);
        return item;
    };
    
    createStatItem("今日告警", totalLabel_);
    createStatItem("待处理", pendingLabel_);
    createStatItem("已确认", confirmedLabel_);
    
    QWidget* trendItem = new QWidget();
    QVBoxLayout* trendLayout = new QVBoxLayout(trendItem);
    trendLayout->setContentsMargins(0, 0, 0, 0);
    trendLayout->setSpacing(5);
    
    QLabel* trendTitle = new QLabel("告警趋势", this);
    trendTitle->setStyleSheet("color: #808080; font-size: 12px;");
    trendLayout->addWidget(trendTitle);
    
    trendLabel_ = new QLabel("📊 查看图表", this);
    trendLabel_->setStyleSheet("color: #60a0ff; font-size: 12px;");
    trendLabel_->setCursor(Qt::PointingHandCursor);
    trendLayout->addWidget(trendLabel_);
    
    statsLayout->addWidget(trendItem);
    statsLayout->addStretch();
    
    mainLayout_->addWidget(statsWidget_);
}

void AlertModule::onAlertReceived(const message::msg::Alert& alert)
{
    addAlert(alert);
    
    if (soundEnabled_) {
        SoundPlayer::instance()->onAlertReceived(alert.level);
    }
}

void AlertModule::onAlertArrayReceived(const message::msg::AlertArray& alerts)
{
    addAlerts(alerts);
}

void AlertModule::addAlert(const message::msg::Alert& alert)
{
    QString alertId = QString::fromStdString(alert.alert_id);
    
    if (alertWidgets_.contains(alertId)) {
        return;
    }
    
    AlertItemWidget* widget = new AlertItemWidget(this);
    widget->setAlert(alert);
    widget->setStatus(AlertItemWidget::Status::Pending);
    
    connect(widget, &AlertItemWidget::viewEvidenceRequested,
            this, &AlertModule::onViewEvidenceRequested);
    connect(widget, &AlertItemWidget::confirmRequested,
            this, &AlertModule::onConfirmRequested);
    connect(widget, &AlertItemWidget::ignoreRequested,
            this, &AlertModule::onIgnoreRequested);
    
    alertWidgets_[alertId] = widget;
    pendingCount_++;
    
    alertListLayout_->insertWidget(0, widget);
    
    updateAlertList();
    emit alertCountChanged(totalAlerts(), pendingCount_);
}

void AlertModule::addAlerts(const message::msg::AlertArray& alerts)
{
    for (const auto& alert : alerts.alerts) {
        addAlert(alert);
    }
}

void AlertModule::onFilterChanged(int filter)
{
    currentFilter_ = filter;
    updateAlertList();
}

void AlertModule::onViewEvidenceRequested(QString alertId)
{
    AlertItemWidget* widget = findAlertWidget(alertId);
    if (widget) {
        emit viewEvidenceRequested(alertId, widget->evidencePath());
    }
}

void AlertModule::onConfirmRequested(QString alertId)
{
    AlertItemWidget* widget = findAlertWidget(alertId);
    if (widget && widget->status() == AlertItemWidget::Status::Pending) {
        pendingCount_--;
        confirmedCount_++;
        emit alertCountChanged(totalAlerts(), pendingCount_);
    }
}

void AlertModule::onIgnoreRequested(QString alertId)
{
    AlertItemWidget* widget = findAlertWidget(alertId);
    if (widget && widget->status() == AlertItemWidget::Status::Pending) {
        pendingCount_--;
        ignoredCount_++;
        emit alertCountChanged(totalAlerts(), pendingCount_);
    }
}

void AlertModule::updateAlertList()
{
    for (auto it = alertWidgets_.constBegin(); it != alertWidgets_.constEnd(); ++it) {
        AlertItemWidget* widget = it.value();
        bool visible = true;
        
        switch (currentFilter_) {
            case 1:
                visible = (widget->status() == AlertItemWidget::Status::Pending);
                break;
            case 2:
                visible = (widget->status() == AlertItemWidget::Status::Confirmed);
                break;
            case 3:
                visible = (widget->status() == AlertItemWidget::Status::Ignored);
                break;
            default:
                visible = true;
                break;
        }
        
        widget->setVisible(visible);
    }
}

void AlertModule::removeAlert(const QString& alertId)
{
    auto it = alertWidgets_.find(alertId);
    if (it != alertWidgets_.end()) {
        AlertItemWidget* widget = it.value();
        
        switch (widget->status()) {
            case AlertItemWidget::Status::Pending:
                pendingCount_--;
                break;
            case AlertItemWidget::Status::Confirmed:
                confirmedCount_--;
                break;
            case AlertItemWidget::Status::Ignored:
                ignoredCount_--;
                break;
        }
        
        alertListLayout_->removeWidget(widget);
        alertWidgets_.erase(it);
        delete widget;
        
        emit alertCountChanged(totalAlerts(), pendingCount_);
    }
}

AlertItemWidget* AlertModule::findAlertWidget(const QString& alertId)
{
    return alertWidgets_.value(alertId, nullptr);
}

void AlertModule::clearAllAlerts()
{
    qDeleteAll(alertWidgets_);
    alertWidgets_.clear();
    pendingCount_ = 0;
    confirmedCount_ = 0;
    ignoredCount_ = 0;
    
    emit alertCountChanged(0, 0);
}

void AlertModule::clearProcessedAlerts()
{
    QStringList toRemove;
    
    for (auto it = alertWidgets_.constBegin(); it != alertWidgets_.constEnd(); ++it) {
        if (it.value()->status() != AlertItemWidget::Status::Pending) {
            toRemove.append(it.key());
        }
    }
    
    for (const QString& alertId : toRemove) {
        removeAlert(alertId);
    }
}

void AlertModule::setAlertEnabled(bool enabled)
{
    alertEnabled_ = enabled;
    enableAlertBtn_->setText(enabled ? "启用告警" : "禁用告警");
    
    if (RosBridge::instance()->isInitialized()) {
        RosBridge::instance()->publishAlertEnable(enabled);
    }
}

void AlertModule::setSoundEnabled(bool enabled)
{
    soundEnabled_ = enabled;
    soundBtn_->setText(enabled ? "静音" : "开启声音");
    SoundPlayer::instance()->setEnabled(!enabled);
}

void AlertModule::updateStatistics()
{
    totalLabel_->setText(QString::number(totalAlerts()));
    pendingLabel_->setText(QString::number(pendingCount_));
    confirmedLabel_->setText(QString::number(confirmedCount_));
}

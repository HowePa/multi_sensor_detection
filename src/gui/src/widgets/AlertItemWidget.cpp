#include "gui/widgets/AlertItemWidget.hpp"
#include <QDateTime>
#include <QMouseEvent>

AlertItemWidget::AlertItemWidget(QWidget* parent)
    : QFrame(parent)
    , status_(Status::Pending)
{
    setupUI();
}

void AlertItemWidget::setupUI()
{
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(15, 10, 15, 10);
    mainLayout_->setSpacing(8);
    
    headerLayout_ = new QHBoxLayout();
    headerLayout_->setSpacing(10);
    
    levelIcon_ = new QLabel(this);
    levelIcon_->setFixedSize(20, 20);
    levelIcon_->setAlignment(Qt::AlignCenter);
    headerLayout_->addWidget(levelIcon_);
    
    levelLabel_ = new QLabel(this);
    levelLabel_->setObjectName("alertLevelLabel");
    QFont levelFont = levelLabel_->font();
    levelFont.setBold(true);
    levelLabel_->setFont(levelFont);
    headerLayout_->addWidget(levelLabel_);
    
    headerLayout_->addStretch();
    
    timeLabel_ = new QLabel(this);
    timeLabel_->setObjectName("alertTimeLabel");
    timeLabel_->setStyleSheet("color: #808080;");
    headerLayout_->addWidget(timeLabel_);
    
    mainLayout_->addLayout(headerLayout_);
    
    contentLayout_ = new QHBoxLayout();
    contentLayout_->setSpacing(10);
    
    descriptionLabel_ = new QLabel(this);
    descriptionLabel_->setObjectName("alertDescriptionLabel");
    descriptionLabel_->setWordWrap(true);
    contentLayout_->addWidget(descriptionLabel_, 1);
    
    mainLayout_->addLayout(contentLayout_);
    
    QHBoxLayout* detailLayout = new QHBoxLayout();
    detailLayout->setSpacing(20);
    
    sourceLabel_ = new QLabel(this);
    sourceLabel_->setObjectName("alertSourceLabel");
    sourceLabel_->setStyleSheet("color: #a0a0a0;");
    detailLayout->addWidget(sourceLabel_);
    
    confidenceLabel_ = new QLabel(this);
    confidenceLabel_->setObjectName("alertConfidenceLabel");
    confidenceLabel_->setStyleSheet("color: #a0a0a0;");
    detailLayout->addWidget(confidenceLabel_);
    
    detailLayout->addStretch();
    
    mainLayout_->addLayout(detailLayout);
    
    actionLayout_ = new QHBoxLayout();
    actionLayout_->setSpacing(10);
    
    viewEvidenceBtn_ = new QPushButton("查看证据", this);
    viewEvidenceBtn_->setObjectName("secondaryBtn");
    viewEvidenceBtn_->setFixedHeight(28);
    connect(viewEvidenceBtn_, &QPushButton::clicked, this, &AlertItemWidget::onViewEvidenceClicked);
    actionLayout_->addWidget(viewEvidenceBtn_);
    
    actionLayout_->addStretch();
    
    statusLabel_ = new QLabel(this);
    statusLabel_->setObjectName("alertStatusLabel");
    QFont statusFont = statusLabel_->font();
    statusFont.setBold(true);
    statusLabel_->setFont(statusFont);
    actionLayout_->addWidget(statusLabel_);
    
    confirmBtn_ = new QPushButton("确认", this);
    confirmBtn_->setObjectName("primaryBtn");
    confirmBtn_->setFixedHeight(28);
    confirmBtn_->setFixedWidth(60);
    connect(confirmBtn_, &QPushButton::clicked, this, &AlertItemWidget::onConfirmClicked);
    actionLayout_->addWidget(confirmBtn_);
    
    ignoreBtn_ = new QPushButton("忽略", this);
    ignoreBtn_->setObjectName("secondaryBtn");
    ignoreBtn_->setFixedHeight(28);
    ignoreBtn_->setFixedWidth(60);
    connect(ignoreBtn_, &QPushButton::clicked, this, &AlertItemWidget::onIgnoreClicked);
    actionLayout_->addWidget(ignoreBtn_);
    
    mainLayout_->addLayout(actionLayout_);
    
    setFrameShape(QFrame::StyledPanel);
    setLineWidth(1);
}

void AlertItemWidget::setAlert(const message::msg::Alert& alert)
{
    alert_ = alert;
    
    levelIcon_->setText(levelToIcon(alert.level));
    levelLabel_->setText(levelToString(alert.level));
    
    qint64 timestamp = alert.header.stamp.sec * 1000LL + alert.header.stamp.nanosec / 1000000LL;
    QDateTime dateTime = QDateTime::fromMSecsSinceEpoch(timestamp);
    timeLabel_->setText(dateTime.toString("yyyy-MM-dd HH:mm:ss"));
    
    descriptionLabel_->setText(QString::fromStdString(alert.description));
    sourceLabel_->setText(QString("来源: %1").arg(QString::fromStdString(alert.source_sensor_id)));
    confidenceLabel_->setText(QString("置信度: %1%").arg(alert.confidence * 100, 0, 'f', 0));
    
    viewEvidenceBtn_->setVisible(alert.has_evidence);
    
    updateStyle();
}

void AlertItemWidget::setStatus(Status status)
{
    status_ = status;
    updateStyle();
    
    switch (status) {
        case Status::Confirmed:
            statusLabel_->setText("已确认 ✓");
            statusLabel_->setStyleSheet("color: #4ade80;");
            confirmBtn_->setEnabled(false);
            ignoreBtn_->setEnabled(false);
            break;
        case Status::Ignored:
            statusLabel_->setText("已忽略");
            statusLabel_->setStyleSheet("color: #a0a0a0;");
            confirmBtn_->setEnabled(false);
            ignoreBtn_->setEnabled(false);
            break;
        case Status::Pending:
        default:
            statusLabel_->setText("待处理");
            statusLabel_->setStyleSheet("color: #fbbf24;");
            confirmBtn_->setEnabled(true);
            ignoreBtn_->setEnabled(true);
            break;
    }
}

void AlertItemWidget::updateStyle()
{
    QColor bgColor = levelToColor(alert_.level);
    
    setStyleSheet(QString(
        "AlertItemWidget {"
        "  background-color: %1;"
        "  border: 1px solid %2;"
        "  border-radius: 8px;"
        "  margin: 2px;"
        "}"
    ).arg(bgColor.name(), bgColor.darker(120).name()));
}

QString AlertItemWidget::levelToString(uint8_t level) const
{
    switch (level) {
        case message::msg::Alert::LEVEL_INFO:
            return "INFO";
        case message::msg::Alert::LEVEL_WARNING:
            return "WARNING";
        case message::msg::Alert::LEVEL_ERROR:
            return "ERROR";
        case message::msg::Alert::LEVEL_CRITICAL:
            return "CRITICAL";
        default:
            return "UNKNOWN";
    }
}

QString AlertItemWidget::levelToIcon(uint8_t level) const
{
    switch (level) {
        case message::msg::Alert::LEVEL_INFO:
            return "ℹ️";
        case message::msg::Alert::LEVEL_WARNING:
            return "⚠️";
        case message::msg::Alert::LEVEL_ERROR:
            return "❌";
        case message::msg::Alert::LEVEL_CRITICAL:
            return "🔴";
        default:
            return "❓";
    }
}

QColor AlertItemWidget::levelToColor(uint8_t level) const
{
    switch (level) {
        case message::msg::Alert::LEVEL_INFO:
            return QColor(30, 58, 95, 200);
        case message::msg::Alert::LEVEL_WARNING:
            return QColor(60, 50, 30, 200);
        case message::msg::Alert::LEVEL_ERROR:
            return QColor(60, 30, 35, 200);
        case message::msg::Alert::LEVEL_CRITICAL:
            return QColor(70, 25, 35, 200);
        default:
            return QColor(40, 40, 50, 200);
    }
}

void AlertItemWidget::onViewEvidenceClicked()
{
    emit viewEvidenceRequested(alertId());
}

void AlertItemWidget::onConfirmClicked()
{
    setStatus(Status::Confirmed);
    emit confirmRequested(alertId());
}

void AlertItemWidget::onIgnoreClicked()
{
    setStatus(Status::Ignored);
    emit ignoreRequested(alertId());
}

void AlertItemWidget::mousePressEvent(QMouseEvent* event)
{
    Q_UNUSED(event);
    emit clicked();
}

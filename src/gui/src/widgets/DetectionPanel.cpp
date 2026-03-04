#include "gui/widgets/DetectionPanel.hpp"
#include <QDateTime>
#include <QSpacerItem>

DetectionPanel::DetectionPanel(QWidget* parent)
    : QWidget(parent)
    , maxDetections_(20)
    , detectionCount_(0)
    , poseCount_(0)
{
    setupUI();
}

void DetectionPanel::setupUI()
{
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(10, 10, 10, 10);
    mainLayout_->setSpacing(10);
    
    QWidget* headerWidget = new QWidget(this);
    QVBoxLayout* headerLayout = new QVBoxLayout(headerWidget);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(5);
    
    headerLabel_ = new QLabel("检测信息", this);
    headerLabel_->setObjectName("panelHeader");
    QFont headerFont = headerLabel_->font();
    headerFont.setBold(true);
    headerFont.setPointSize(11);
    headerLabel_->setFont(headerFont);
    headerLayout->addWidget(headerLabel_);
    
    QHBoxLayout* metaLayout = new QHBoxLayout();
    metaLayout->setSpacing(15);
    
    timestampLabel_ = new QLabel(this);
    timestampLabel_->setStyleSheet("color: #808080; font-size: 11px;");
    metaLayout->addWidget(timestampLabel_);
    
    modelLabel_ = new QLabel(this);
    modelLabel_->setStyleSheet("color: #60a0ff; font-size: 11px;");
    metaLayout->addWidget(modelLabel_);
    
    latencyLabel_ = new QLabel(this);
    latencyLabel_->setStyleSheet("color: #4ade80; font-size: 11px;");
    metaLayout->addWidget(latencyLabel_);
    
    metaLayout->addStretch();
    headerLayout->addLayout(metaLayout);
    
    mainLayout_->addWidget(headerWidget);
    
    scrollArea_ = new QScrollArea(this);
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea_->setStyleSheet(
        "QScrollArea { border: none; background-color: transparent; }"
        "QScrollBar:vertical { width: 8px; background-color: #1a1a2e; }"
        "QScrollBar::handle:vertical { background-color: #3a3a5e; border-radius: 4px; }"
    );
    
    contentWidget_ = new QWidget();
    contentLayout_ = new QVBoxLayout(contentWidget_);
    contentLayout_->setContentsMargins(0, 0, 0, 0);
    contentLayout_->setSpacing(5);
    contentLayout_->addStretch();
    
    scrollArea_->setWidget(contentWidget_);
    mainLayout_->addWidget(scrollArea_, 1);
    
    clear();
}

void DetectionPanel::updateInferenceResult(const message::msg::InferenceResult& result)
{
    clear();
    
    qint64 timestamp = result.header.stamp.sec * 1000LL + result.header.stamp.nanosec / 1000000LL;
    QDateTime dateTime = QDateTime::fromMSecsSinceEpoch(timestamp);
    timestampLabel_->setText(dateTime.toString("HH:mm:ss.zzz"));
    
    modelLabel_->setText(QString::fromStdString(result.model_type));
    latencyLabel_->setText(QString("%1 ms").arg(result.infer_time_ms, 0, 'f', 1));
    
    updateDetectionList(result);
    updatePoseList(result);
}

void DetectionPanel::updateDetectionList(const message::msg::InferenceResult& result)
{
    detectionCount_ = 0;
    
    for (size_t i = 0; i < result.detections.detections.size() && detectionCount_ < maxDetections_; ++i) {
        const auto& detection = result.detections.detections[i];
        
        QWidget* item = createDetectionItem(detection, static_cast<int>(i));
        contentLayout_->insertWidget(contentLayout_->count() - 1, item);
        detectionCount_++;
    }
    
    headerLabel_->setText(QString("检测信息 (%1 目标, %2 姿态)")
        .arg(detectionCount_).arg(poseCount_));
}

void DetectionPanel::updatePoseList(const message::msg::InferenceResult& result)
{
    poseCount_ = 0;
    
    for (size_t i = 0; i < result.poses.size() && poseCount_ < maxDetections_; ++i) {
        const auto& pose = result.poses[i];
        
        QWidget* item = createPoseItem(pose, static_cast<int>(i));
        contentLayout_->insertWidget(contentLayout_->count() - 1, item);
        poseCount_++;
    }
    
    headerLabel_->setText(QString("检测信息 (%1 目标, %2 姿态)")
        .arg(detectionCount_).arg(poseCount_));
}

QWidget* DetectionPanel::createDetectionItem(const vision_msgs::msg::Detection2D& detection, int index)
{
    QFrame* frame = new QFrame();
    frame->setStyleSheet(
        "QFrame { background-color: #1e293b; border-radius: 6px; padding: 8px; }"
        "QFrame:hover { background-color: #2d3a4f; }"
    );
    
    QHBoxLayout* layout = new QHBoxLayout(frame);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(10);
    
    QLabel* indexLabel = new QLabel(QString("#%1").arg(index + 1));
    indexLabel->setStyleSheet("color: #60a0ff; font-weight: bold; min-width: 30px;");
    layout->addWidget(indexLabel);
    
    QString className;
    float score = 0.0f;
    
    if (!detection.results.empty()) {
        className = QString::fromStdString(detection.results[0].hypothesis.class_id);
        score = detection.results[0].hypothesis.score;
    }
    
    QLabel* classLabel = new QLabel(className);
    classLabel->setStyleSheet("color: white; font-weight: bold;");
    layout->addWidget(classLabel);
    
    layout->addStretch();
    
    QLabel* confLabel = new QLabel(QString("%1%").arg(score * 100, 0, 'f', 0));
    confLabel->setStyleSheet("color: #4ade80;");
    layout->addWidget(confLabel);
    
    QString posText = QString("(%1, %2) %3x%4")
        .arg(static_cast<int>(detection.bbox.center.position.x))
        .arg(static_cast<int>(detection.bbox.center.position.y))
        .arg(static_cast<int>(detection.bbox.size_x))
        .arg(static_cast<int>(detection.bbox.size_y));
    
    QLabel* posLabel = new QLabel(posText);
    posLabel->setStyleSheet("color: #808080; font-size: 10px;");
    layout->addWidget(posLabel);
    
    return frame;
}

QWidget* DetectionPanel::createPoseItem(const message::msg::Pose2D& pose, int index)
{
    QFrame* frame = new QFrame();
    frame->setStyleSheet(
        "QFrame { background-color: #1e293b; border-radius: 6px; padding: 8px; }"
        "QFrame:hover { background-color: #2d3a4f; }"
    );
    
    QHBoxLayout* layout = new QHBoxLayout(frame);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(10);
    
    QLabel* indexLabel = new QLabel(QString("P#%1").arg(index + 1));
    indexLabel->setStyleSheet("color: #f472b6; font-weight: bold; min-width: 35px;");
    layout->addWidget(indexLabel);
    
    QLabel* classLabel = new QLabel(QString("Person_%1").arg(pose.person_id));
    classLabel->setStyleSheet("color: white; font-weight: bold;");
    layout->addWidget(classLabel);
    
    layout->addStretch();
    
    QLabel* confLabel = new QLabel(QString("%1%").arg(pose.confidence * 100, 0, 'f', 0));
    confLabel->setStyleSheet("color: #4ade80;");
    layout->addWidget(confLabel);
    
    QLabel* kpLabel = new QLabel(QString("%1 关键点").arg(pose.keypoints_xy.size() / 2));
    kpLabel->setStyleSheet("color: #808080; font-size: 10px;");
    layout->addWidget(kpLabel);
    
    return frame;
}

void DetectionPanel::clear()
{
    while (contentLayout_->count() > 1) {
        QLayoutItem* item = contentLayout_->takeAt(0);
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }
    
    timestampLabel_->setText("--:--:--");
    modelLabel_->setText("--");
    latencyLabel_->setText("-- ms");
    headerLabel_->setText("检测信息");
    detectionCount_ = 0;
    poseCount_ = 0;
}

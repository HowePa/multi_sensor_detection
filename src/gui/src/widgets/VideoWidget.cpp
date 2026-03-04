#include "gui/widgets/VideoWidget.hpp"
#include <QFileDialog>
#include <QStandardPaths>
#include <QMessageBox>
#include <QApplication>
#include <QDir>
#include <QContextMenuEvent>

VideoWidget::VideoWidget(QWidget* parent)
    : QWidget(parent)
    , frameRate_(30)
    , lastTimestamp_(0)
    , frameCount_(0)
    , currentFps_(0.0)
    , isFullscreen_(false)
    , isRecording_(false)
{
    setupUI();
    
    fpsTimer_ = new QTimer(this);
    connect(fpsTimer_, &QTimer::timeout, this, &VideoWidget::updateFpsDisplay);
    fpsTimer_->start(1000);
}

VideoWidget::~VideoWidget()
{
    if (fpsTimer_) {
        fpsTimer_->stop();
    }
}

void VideoWidget::setupUI()
{
    mainLayout_ = new QVBoxLayout(this);
    mainLayout_->setContentsMargins(0, 0, 0, 0);
    mainLayout_->setSpacing(0);
    
    videoLabel_ = new QLabel(this);
    videoLabel_->setScaledContents(true);
    videoLabel_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    videoLabel_->setAlignment(Qt::AlignCenter);
    videoLabel_->setMinimumSize(320, 180);
    videoLabel_->setStyleSheet("background-color: #1a1a2e;");
    mainLayout_->addWidget(videoLabel_, 1);
    
    infoLabel_ = new QLabel(this);
    infoLabel_->setObjectName("videoInfoLabel");
    infoLabel_->setFixedHeight(25);
    infoLabel_->setStyleSheet("background-color: #16213e; color: #a0a0a0; padding: 2px 10px;");
    mainLayout_->addWidget(infoLabel_, 0);
    
    alertBadge_ = new QLabel(this);
    alertBadge_->setObjectName("alertBadge");
    alertBadge_->setText("告警");
    alertBadge_->setStyleSheet(
        "background-color: #e94560; color: white; padding: 5px 10px; "
        "border-radius: 3px; font-weight: bold;"
    );
    alertBadge_->adjustSize();
    alertBadge_->hide();
    
    setLayout(mainLayout_);
}

void VideoWidget::setSensorId(const QString& id)
{
    sensorId_ = id;
    setInfoText(QString("%1 | %2 | %3 fps").arg(id, resolution_).arg(frameRate_));
}

void VideoWidget::setResolution(const QString& resolution)
{
    resolution_ = resolution;
    setInfoText(QString("%1 | %2 | %3 fps").arg(sensorId_, resolution).arg(frameRate_));
}

void VideoWidget::setFrameRate(int fps)
{
    frameRate_ = fps;
    setInfoText(QString("%1 | %2 | %3 fps").arg(sensorId_, resolution_).arg(frameRate_));
}

void VideoWidget::updateFrame(const QImage& image)
{
    QMutexLocker locker(&frameMutex_);
    
    currentFrame_ = image;
    lastTimestamp_ = QDateTime::currentMSecsSinceEpoch();
    frameCount_++;
    
    if (!image.isNull()) {
        QPixmap pixmap = QPixmap::fromImage(image);
        videoLabel_->setPixmap(pixmap.scaled(
            videoLabel_->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
        ));
    }
}

void VideoWidget::showAlertBadge(bool show, const QString& text)
{
    if (show) {
        alertBadge_->setText(text);
        alertBadge_->adjustSize();
        alertBadge_->move(10, 10);
        alertBadge_->raise();
        alertBadge_->show();
    } else {
        hideAlertBadge();
    }
}

void VideoWidget::hideAlertBadge()
{
    alertBadge_->hide();
}

void VideoWidget::setInfoText(const QString& text)
{
    QString fpsText = currentFps_ > 0 
        ? QString(" | 实际: %1 fps").arg(currentFps_, 0, 'f', 1)
        : "";
    infoLabel_->setText(text + fpsText);
}

void VideoWidget::updateFpsDisplay()
{
    currentFps_ = frameCount_;
    frameCount_ = 0;
    
    if (!sensorId_.isEmpty()) {
        setInfoText(QString("%1 | %2 | %3 fps").arg(sensorId_, resolution_).arg(frameRate_));
    }
}

void VideoWidget::takeSnapshot()
{
    QMutexLocker locker(&frameMutex_);
    
    if (currentFrame_.isNull()) {
        QMessageBox::warning(this, "截图失败", "没有可用的图像帧");
        return;
    }
    
    saveSnapshot(currentFrame_);
    emit snapshotRequested();
}

void VideoWidget::saveSnapshot(const QImage& image)
{
    QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString filename = QString("%1_snapshot_%2.jpg").arg(sensorId_, timestamp);
    QString filepath = QFileDialog::getSaveFileName(
        this,
        "保存截图",
        QDir(defaultPath).filePath(filename),
        "JPEG Images (*.jpg);;PNG Images (*.png)"
    );
    
    if (!filepath.isEmpty()) {
        if (image.save(filepath)) {
            QMessageBox::information(this, "截图成功", QString("截图已保存到:\n%1").arg(filepath));
        } else {
            QMessageBox::warning(this, "截图失败", "无法保存图像文件");
        }
    }
}

void VideoWidget::toggleRecord()
{
    isRecording_ = !isRecording_;
    emit recordToggled(isRecording_);
}

void VideoWidget::enterFullscreen()
{
    isFullscreen_ = true;
    emit fullscreenRequested();
}

void VideoWidget::exitFullscreen()
{
    isFullscreen_ = false;
}

void VideoWidget::contextMenuEvent(QContextMenuEvent* event)
{
    QMenu menu(this);
    
    QAction* snapshotAction = menu.addAction("截图");
    QAction* recordAction = menu.addAction(isRecording_ ? "停止录制" : "开始录制");
    menu.addSeparator();
    QAction* fullscreenAction = menu.addAction("全屏显示");
    
    connect(snapshotAction, &QAction::triggered, this, &VideoWidget::takeSnapshot);
    connect(recordAction, &QAction::triggered, this, &VideoWidget::toggleRecord);
    connect(fullscreenAction, &QAction::triggered, this, &VideoWidget::enterFullscreen);
    
    menu.exec(event->globalPos());
}

void VideoWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    Q_UNUSED(event);
    enterFullscreen();
}

void VideoWidget::mousePressEvent(QMouseEvent* event)
{
    Q_UNUSED(event);
    emit clicked();
}

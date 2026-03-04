#ifndef GUI__WIDGETS__VIDEO_WIDGET_HPP_
#define GUI__WIDGETS__VIDEO_WIDGET_HPP_

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QImage>
#include <QPixmap>
#include <QTimer>
#include <QMutex>
#include <QDateTime>
#include <QMenu>
#include <QAction>

class VideoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VideoWidget(QWidget* parent = nullptr);
    ~VideoWidget();
    
    void setSensorId(const QString& id);
    QString sensorId() const { return sensorId_; }
    
    void setResolution(const QString& resolution);
    void setFrameRate(int fps);
    
    void updateFrame(const QImage& image);
    void showAlertBadge(bool show, const QString& text = "告警");
    void hideAlertBadge();
    
    void setInfoText(const QString& text);
    
    int frameRate() const { return frameRate_; }
    qint64 lastFrameTimestamp() const { return lastTimestamp_; }

signals:
    void snapshotRequested();
    void recordToggled(bool recording);
    void fullscreenRequested();
    void clicked();

public slots:
    void takeSnapshot();
    void toggleRecord();
    void enterFullscreen();
    void exitFullscreen();

protected:
    void contextMenuEvent(QContextMenuEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private slots:
    void updateFpsDisplay();

private:
    void setupUI();
    void saveSnapshot(const QImage& image);

    QString sensorId_;
    QString resolution_;
    int frameRate_;
    
    QVBoxLayout* mainLayout_;
    QLabel* videoLabel_;
    QLabel* infoLabel_;
    QLabel* alertBadge_;
    
    QMutex frameMutex_;
    QImage currentFrame_;
    qint64 lastTimestamp_;
    
    QTimer* fpsTimer_;
    int frameCount_;
    double currentFps_;
    
    bool isFullscreen_;
    bool isRecording_;
    
    QString recordPath_;
};

#endif

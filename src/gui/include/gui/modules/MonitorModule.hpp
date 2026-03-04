#ifndef GUI__MODULES__MONITOR_MODULE_HPP_
#define GUI__MODULES__MONITOR_MODULE_HPP_

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QGridLayout>
#include <QImage>
#include <QPixmap>
#include <QTimer>
#include <QMap>
#include <QSplitter>
#include <QList>

#include "gui/widgets/VideoWidget.hpp"
#include "gui/widgets/DetectionPanel.hpp"
#include "gui/core/RosBridge.hpp"

struct VideoChannelConfig {
    QString cameraId;
    QString name;
    QString resolution;
    int fps;
    QString renderedTopic;
    QString inferenceTopic;
    bool enabled;
};

class MonitorModule : public QWidget
{
    Q_OBJECT

public:
    explicit MonitorModule(QWidget* parent = nullptr);
    ~MonitorModule();

private slots:
    void onImageReceived(QString sensorId, QImage image, qint64 timestamp);
    void onRenderedImageReceived(QString cameraId, QImage image, qint64 timestamp);
    void onInferenceReceived(QString cameraId, message::msg::InferenceResult result);
    void onSyncStatusChanged(bool isSyncing);
    void onGpsUpdated(double lat, double lon, double alt, double speed, double heading);
    
    void onPanoramaViewClicked();
    void onSingleViewClicked(int index);
    void onRefreshClicked();
    void onFullscreenRequested();
    void onSnapshotRequested();
    void onRecordToggled(bool recording);

private:
    void setupUI();
    void setupControls();
    void loadVideoChannelConfigs();
    void setupVideoGrid();
    void setupInfoPanel();
    void setupROSConnections();
    
    void updateLayout(int viewMode);
    void updateGpsDisplay(double lat, double lon, double alt);
    void updateSyncStatusDisplay(bool isSyncing);

    QVBoxLayout* mainLayout_;
    QHBoxLayout* controlsLayout_;
    QSplitter* splitter_;
    QWidget* videoContainer_;
    QGridLayout* videoGrid_;
    QWidget* infoPanel_;
    
    QPushButton* panoramaViewBtn_;
    QPushButton* closeViewBtn_;
    QPushButton* middleViewBtn_;
    QPushButton* farViewBtn_;
    QPushButton* fullscreenBtn_;
    QPushButton* snapshotBtn_;
    QPushButton* recordBtn_;
    QPushButton* refreshBtn_;
    
    QList<VideoChannelConfig> channelConfigs_;
    QMap<QString, VideoWidget*> videoWidgets_;
    DetectionPanel* detectionPanel_;
    
    QLabel* gpsLabel_;
    QLabel* syncStatusLabel_;
    QLabel* fpsLabel_;
    
    int currentViewMode_;
    QString fullscreenSensorId_;
    bool isRecording_;
    
    double currentLat_;
    double currentLon_;
    double currentAlt_;
    bool syncStatus_;
};

#endif

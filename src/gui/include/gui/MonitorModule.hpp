#ifndef MONITOR_MODULE_HPP
#define MONITOR_MODULE_HPP

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QGridLayout>
#include <QImage>
#include <QPixmap>
#include <QTimer>

#include <opencv2/opencv.hpp>

class MonitorModule : public QWidget
{
    Q_OBJECT

public:
    MonitorModule(QWidget *parent = nullptr);
    ~MonitorModule();

private slots:
    void onCloseViewClicked();
    void onMiddleViewClicked();
    void onFarViewClicked();
    void onPanoramaViewClicked();
    void onRefreshClicked();
    void updateMonitorFrames();

private:
    void setupUI();
    void setupControls();
    void setupMonitorGrid();
    QImage cvMatToQImage(const cv::Mat &mat);

    // UI components
    QVBoxLayout *mainLayout;
    QHBoxLayout *controlsLayout;
    QPushButton *closeViewBtn;
    QPushButton *middleViewBtn;
    QPushButton *farViewBtn;
    QPushButton *panoramaViewBtn;
    QPushButton *refreshBtn;
    QGridLayout *monitorGrid;
    
    // Monitor windows
    struct MonitorWindow {
        QWidget *window;
        QVBoxLayout *layout;
        QLabel *imageLabel;
        QLabel *infoLabel;
        QLabel *alertBadge;
        cv::Mat currentFrame;
    };
    
    std::vector<MonitorWindow*> monitorWindows;
    int currentLayout;
    
    // Timer for frame updates
    QTimer *frameTimer;
};

#endif // MONITOR_MODULE_HPP
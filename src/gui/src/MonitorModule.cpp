#include "gui/MonitorModule.hpp"
#include <QRandomGenerator>
#include <QVariant>
#include <QButtonGroup>

MonitorModule::MonitorModule(QWidget *parent)
    : QWidget(parent), currentLayout(4)
{
    this->setObjectName("module");

    setupUI();
    setupControls();
    setupMonitorGrid();
    
    // 初始化帧定时器
    frameTimer = new QTimer(this);
    connect(frameTimer, &QTimer::timeout, this, &MonitorModule::updateMonitorFrames);
    frameTimer->start(1000); // 1秒刷新一次，仅用于展示固定颜色
}

MonitorModule::~MonitorModule()
{
    delete frameTimer;
    
    // Clean up monitor windows
    for (auto window : monitorWindows) {
        delete window->window;
        delete window;
    }
}

void MonitorModule::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);
}

void MonitorModule::setupControls()
{
    // Create controls layout
    controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(10);
    
    // Create view buttons
    panoramaViewBtn = new QPushButton("全景", this);
    panoramaViewBtn->setObjectName("panoramaViewBtn");
    panoramaViewBtn->setCheckable(true);
    
    closeViewBtn = new QPushButton("近景", this);
    closeViewBtn->setObjectName("closeViewBtn");
    closeViewBtn->setCheckable(true);
    
    middleViewBtn = new QPushButton("中景", this);
    middleViewBtn->setObjectName("middleViewBtn");
    middleViewBtn->setCheckable(true);
    
    farViewBtn = new QPushButton("远景", this);
    farViewBtn->setObjectName("farViewBtn");
    farViewBtn->setCheckable(true);
    
    refreshBtn = new QPushButton("刷新", this);
    refreshBtn->setObjectName("refreshBtn");
    
    // Set buttons to exclusive mode
    QButtonGroup *viewButtonGroup = new QButtonGroup(this);
    viewButtonGroup->addButton(panoramaViewBtn);
    viewButtonGroup->addButton(closeViewBtn);
    viewButtonGroup->addButton(middleViewBtn);
    viewButtonGroup->addButton(farViewBtn);
    viewButtonGroup->setExclusive(true);
    
    // Set panorama button as selected by default
    panoramaViewBtn->setChecked(true);
    
    // Add buttons to layout
    controlsLayout->addWidget(panoramaViewBtn);
    controlsLayout->addWidget(closeViewBtn);
    controlsLayout->addWidget(middleViewBtn);
    controlsLayout->addWidget(farViewBtn);
    controlsLayout->addStretch();
    controlsLayout->addWidget(refreshBtn);
    
    // Add controls to main layout
    mainLayout->addLayout(controlsLayout);
    
    // Connect signals
    connect(panoramaViewBtn, &QPushButton::clicked, this, &MonitorModule::onPanoramaViewClicked);
    connect(closeViewBtn, &QPushButton::clicked, this, &MonitorModule::onCloseViewClicked);
    connect(middleViewBtn, &QPushButton::clicked, this, &MonitorModule::onMiddleViewClicked);
    connect(farViewBtn, &QPushButton::clicked, this, &MonitorModule::onFarViewClicked);
    connect(refreshBtn, &QPushButton::clicked, this, &MonitorModule::onRefreshClicked);
}

void MonitorModule::setupMonitorGrid()
{
    // Create monitor grid
    monitorGrid = new QGridLayout();
    monitorGrid->setSpacing(20);
    
    QString viewNames[] = {"近景", "中景", "远景"};
    for (int i = 0; i < 3; i++) {
        MonitorWindow *window = new MonitorWindow();
        
        // Create window widget
        window->window = new QWidget(this);
        window->window->setObjectName("monitorWindow");
        window->window->setMinimumSize(400, 225);
        window->window->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        
        window->layout = new QVBoxLayout(window->window);
        window->layout->setContentsMargins(0, 0, 0, 0);
        window->layout->setSpacing(0);
        
        // 1. 图片标签：占据窗口上半部分，铺满宽度
        window->imageLabel = new QLabel(window->window);
        window->imageLabel->setScaledContents(true);
        window->imageLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        
        // 2. 信息标签：固定在图片下方，高度25px，铺满宽度
        window->infoLabel = new QLabel(window->window);
        window->infoLabel->setObjectName("monitorInfoLabel");
        window->infoLabel->setText(QString("%1摄像头 - 720p/30fps").arg(viewNames[i]));
        window->infoLabel->setFixedHeight(25);
        window->infoLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        window->layout->addWidget(window->imageLabel, 1);
        window->layout->addWidget(window->infoLabel, 0);
        
        // 3. 告警徽章：左上角固定
        window->alertBadge = new QLabel(window->window);
        window->alertBadge->setObjectName("alertBadge");
        window->alertBadge->setText("告警");
        window->alertBadge->hide();
        
        // 提升层级，确保告警徽章在最上层
        window->alertBadge->move(10, 10);
        
        // Add to grid
        int row = i / 2;
        int col = i % 2;
        monitorGrid->addWidget(window->window, row, col);
        
        // Add to list
        monitorWindows.push_back(window);
    }
    
    // Add grid to main layout
    mainLayout->addLayout(monitorGrid);
    
    // Set first window to show alert
    monitorWindows[0]->alertBadge->show();
}

void MonitorModule::onCloseViewClicked()
{
    // 只显示近景摄像头（第1个）
    for (int i = 0; i < monitorWindows.size(); i++) {
        if (i == 0) {
            monitorGrid->addWidget(monitorWindows[i]->window, 0, 0, 1, 2);
            monitorWindows[i]->window->show();
        } else {
            monitorWindows[i]->window->hide();
        }
    }
    
    // Update button states
    closeViewBtn->setChecked(true);
}

void MonitorModule::onMiddleViewClicked()
{
    // 只显示中景摄像头（第2个）
    for (int i = 0; i < monitorWindows.size(); i++) {
        if (i == 1) {
            monitorGrid->addWidget(monitorWindows[i]->window, 0, 0, 1, 2);
            monitorWindows[i]->window->show();
        } else {
            monitorWindows[i]->window->hide();
        }
    }
    
    // Update button states
    middleViewBtn->setChecked(true);
}

void MonitorModule::onFarViewClicked()
{
    // 只显示远景摄像头（第3个）
    for (int i = 0; i < monitorWindows.size(); i++) {
        if (i == 2) {
            monitorGrid->addWidget(monitorWindows[i]->window, 0, 0, 1, 2);
            monitorWindows[i]->window->show();
        } else {
            monitorWindows[i]->window->hide();
        }
    }
    
    // Update button states
    farViewBtn->setChecked(true);
}

void MonitorModule::onPanoramaViewClicked()
{
    // 显示所有三个摄像头画面
    for (int i = 0; i < monitorWindows.size(); i++) {
        int row = i / 2;
        int col = i % 2;
        monitorGrid->addWidget(monitorWindows[i]->window, row, col);
        monitorWindows[i]->window->show();
    }
    
    // Update button states
    panoramaViewBtn->setChecked(true);
}

void MonitorModule::onRefreshClicked()
{
    // Refresh all monitor frames
    updateMonitorFrames();
}

void MonitorModule::updateMonitorFrames()
{
    // Generate random frames for demonstration
    QString viewNames[] = {"近景", "中景", "远景"};
    for (int i = 0; i < monitorWindows.size(); i++) {
        // Create random frame
        cv::Mat frame(225, 400, CV_8UC3);
        
        // Fill with different color for each view
        cv::Scalar color;
        switch (i) {
        case 0: // 近景
            color = cv::Scalar(0, 255, 0); // 绿色
            break;
        case 1: // 中景
            color = cv::Scalar(0, 0, 255); // 红色
            break;
        case 2: // 远景
            color = cv::Scalar(255, 0, 0); // 蓝色
            break;
        default:
            color = cv::Scalar(255, 255, 255);
            break;
        }
        frame.setTo(color);
        
        // Add text
        std::string text = viewNames[i].toStdString() + " Camera";
        cv::putText(frame, text, cv::Point(120, 110), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 2);
        
        // Convert to QImage and display
        QImage qImage = cvMatToQImage(frame);
        monitorWindows[i]->imageLabel->setPixmap(QPixmap::fromImage(qImage));
        
        // Store current frame
        monitorWindows[i]->currentFrame = frame;
    }
}

QImage MonitorModule::cvMatToQImage(const cv::Mat &mat)
{
    // Convert cv::Mat to QImage
    if (mat.type() == CV_8UC3) {
        return QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888).rgbSwapped();
    } else if (mat.type() == CV_8UC1) {
        return QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
    } else {
        // Default to empty image
        return QImage();
    }
}
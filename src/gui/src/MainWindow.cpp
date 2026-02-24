#include "gui/MainWindow.hpp"
#include <QDateTime>
#include <QStyle>
#include <QApplication>
#include <QToolButton>
#include <QMouseEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 设置无边框窗口
    setWindowFlags(Qt::FramelessWindowHint);
    
    setupUI();
    setupStatusBar();
    setupNavigation();
    setupContentArea();
    
    // Initialize time timer
    timeTimer = new QTimer(this);
    connect(timeTimer, &QTimer::timeout, this, &MainWindow::updateCurrentTime);
    timeTimer->start(1000);
    updateCurrentTime();
}

MainWindow::~MainWindow()
{
    delete timeTimer;
}

void MainWindow::setupUI()
{
    this->setContentsMargins(0, 0, 0, 0);

    centralWidget = new QWidget(this);
    centralWidget->setContentsMargins(0, 0, 0, 0);
    setCentralWidget(centralWidget);

    mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
}

void MainWindow::setupStatusBar()
{
    statusBar = new QWidget(this);
    statusBar->setObjectName("navStatusBar");
    
    QHBoxLayout *statusLayout = new QHBoxLayout(statusBar);
    statusLayout->setContentsMargins(10, 5, 10, 5);
    statusLayout->setSpacing(10);
    
    // System status
    statusLabel = new QLabel("系统在线", this);
    statusLabel->setProperty("class", QVariant("status-online"));
    statusLabel->setStyleSheet("color: white;");
    statusLayout->addWidget(statusLabel);
    
    // Alert status
    alertLabel = new QLabel("1条告警", this);
    alertLabel->setProperty("class", QVariant("status-alert"));
    alertLabel->setStyleSheet("color: white;");
    statusLayout->addWidget(alertLabel);
    
    // Spacer
    statusLayout->addStretch();
    
    // Current time
    timeLabel = new QLabel(this);
    timeLabel->setObjectName("timeLabel");
    statusLayout->addWidget(timeLabel);
    
    mainLayout->addWidget(statusBar);
}

void MainWindow::setupNavigation()
{
    // 创建导航面板
    navPanel = new QWidget(this);
    navPanel->setObjectName("navMenu");
    navPanel->setMinimumWidth(80);
    navPanel->setMaximumWidth(80);

    QVBoxLayout *navLayout = new QVBoxLayout(navPanel);
    navLayout->setContentsMargins(10, 20, 10, 20);
    navLayout->setSpacing(10);

    // 创建四个导航按钮
    QToolButton *monitorBtn = createNavButton(
        ":/icon/monitor_light.svg", ":/icon/monitor_dark.svg", "监控面板"
    );
    QToolButton *statsBtn = createNavButton(
        ":/icon/statistics_light.svg", ":/icon/statistics_dark.svg", "数据统计"
    );
    QToolButton *logsBtn = createNavButton(
        ":/icon/log_light.svg", ":/icon/log_dark.svg", "告警记录"
    );
    QToolButton *settingsBtn = createNavButton(
        ":/icon/setting_light.svg", ":/icon/setting_dark.svg", "系统设置"
    );

    navLayout->addWidget(monitorBtn);
    navLayout->addWidget(statsBtn);
    navLayout->addWidget(logsBtn);
    navLayout->addWidget(settingsBtn);
    navLayout->addStretch();

    connect(monitorBtn,  &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(monitorModule); });
    connect(statsBtn,    &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(statsModule);   });
    connect(logsBtn,     &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(logsModule);    });
    connect(settingsBtn, &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(settingsModule);});

    // 默认选中监控面板按钮
    monitorBtn->setChecked(true);
}

QToolButton* MainWindow::createNavButton(const QString &lightIconPath, const QString &darkIconPath, const QString &text)
{
    QToolButton *btn = new QToolButton(this);
    btn->setObjectName("navButton");
    btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btn->setIcon(QIcon(darkIconPath)); // 默认使用dark图标
    btn->setIconSize(QSize(24, 24)); // 减小图标大小
    btn->setText(text);
    btn->setCheckable(true);
    btn->setAutoExclusive(true);
    
    // 连接信号，实现图标切换
    connect(btn, &QToolButton::toggled, this, [btn, lightIconPath, darkIconPath](bool checked) {
        if (checked) {
            btn->setIcon(QIcon(lightIconPath));
        } else {
            btn->setIcon(QIcon(darkIconPath));
        }
    });
    
    return btn;
}

void MainWindow::setupContentArea()
{
    // Create stacked widget for content
    contentStack = new QStackedWidget(this);
    contentStack->setObjectName("navPanel");

    // Create modules
    monitorModule = new MonitorModule(this);
    statsModule = new StatsModule(this);
    logsModule = new LogsModule(this);
    settingsModule = new SettingsModule(this);

    // Add modules to stack
    contentStack->addWidget(monitorModule);
    contentStack->addWidget(statsModule);
    contentStack->addWidget(logsModule);
    contentStack->addWidget(settingsModule);
    
    // 创建水平布局来包含导航面板和内容区域
    QWidget *contentContainer = new QWidget(this);
    QHBoxLayout *contentLayout = new QHBoxLayout(contentContainer);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    
    contentLayout->addWidget(navPanel);
    contentLayout->addWidget(contentStack);
    
    // 将内容容器添加到主布局
    mainLayout->addWidget(contentContainer);
}

void MainWindow::updateCurrentTime()
{
    QDateTime currentTime = QDateTime::currentDateTime();
    QString timeString = currentTime.toString("yyyy-MM-dd HH:mm:ss");
    timeLabel->setText(timeString);
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        dragPosition = event->globalPos() - frameGeometry().topLeft();
        isDragging = true;
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (isDragging && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPos() - dragPosition);
        event->accept();
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        isDragging = false;
        event->accept();
    }
}
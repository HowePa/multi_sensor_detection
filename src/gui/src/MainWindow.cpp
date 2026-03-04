#include "gui/MainWindow.hpp"
#include "gui/core/ConfigManager.hpp"
#include "gui/core/SoundPlayer.hpp"
#include <QDateTime>
#include <QStyle>
#include <QApplication>
#include <QToolButton>
#include <QMouseEvent>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , rosConnected_(false)
{
    setWindowFlags(Qt::FramelessWindowHint);
    setMinimumSize(1280, 800);
    
    setupUI();
    setupStatusBar();
    setupNavigation();
    setupContentArea();
    setupROSConnections();
    
    timeTimer = new QTimer(this);
    connect(timeTimer, &QTimer::timeout, this, &MainWindow::updateCurrentTime);
    timeTimer->start(1000);
    updateCurrentTime();
    
    rosSpinTimer = new QTimer(this);
    connect(rosSpinTimer, &QTimer::timeout, this, []() {
        if (RosBridge::instance()->isInitialized()) {
            RosBridge::instance()->spin();
        }
    });
    rosSpinTimer->start(10);
}

MainWindow::~MainWindow()
{
    if (timeTimer) {
        timeTimer->stop();
    }
    if (rosSpinTimer) {
        rosSpinTimer->stop();
    }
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
    statusBarWidget = new QWidget(this);
    statusBarWidget->setObjectName("navStatusBar");
    statusBarWidget->setFixedHeight(40);
    statusBarWidget->setStyleSheet(
        "QWidget#navStatusBar { background-color: #1e293b; }"
        "QLabel { color: white; padding: 0 10px; }"
    );
    
    QHBoxLayout *statusLayout = new QHBoxLayout(statusBarWidget);
    statusLayout->setContentsMargins(15, 0, 15, 0);
    statusLayout->setSpacing(20);
    
    statusLabel = new QLabel("● 系统在线", this);
    statusLabel->setStyleSheet("color: #4ade80; font-weight: bold;");
    statusLayout->addWidget(statusLabel);
    
    alertLabel = new QLabel("告警: 0", this);
    alertLabel->setStyleSheet("color: #fbbf24;");
    statusLayout->addWidget(alertLabel);
    
    syncLabel = new QLabel("同步: 正常", this);
    syncLabel->setStyleSheet("color: #60a0ff;");
    statusLayout->addWidget(syncLabel);
    
    gpsLabel = new QLabel("GPS: --°N, --°E", this);
    gpsLabel->setStyleSheet("color: #a0a0a0;");
    statusLayout->addWidget(gpsLabel);
    
    statusLayout->addStretch();
    
    timeLabel = new QLabel(this);
    timeLabel->setObjectName("timeLabel");
    timeLabel->setStyleSheet("color: white; font-weight: bold;");
    statusLayout->addWidget(timeLabel);
    
    mainLayout->addWidget(statusBarWidget);
}

void MainWindow::setupNavigation()
{
    navPanel = new QWidget(this);
    navPanel->setObjectName("navMenu");
    navPanel->setMinimumWidth(80);
    navPanel->setMaximumWidth(80);
    navPanel->setStyleSheet(
        "QWidget#navMenu { background-color: #0f172a; }"
        "QToolButton { "
        "  border: none; "
        "  border-radius: 8px; "
        "  padding: 10px; "
        "  color: #a0a0a0; "
        "  background-color: transparent; "
        "} "
        "QToolButton:checked { "
        "  background-color: #3b82f6; "
        "  color: white; "
        "} "
        "QToolButton:hover { "
        "  background-color: #1e293b; "
        "} "
    );

    QVBoxLayout *navLayout = new QVBoxLayout(navPanel);
    navLayout->setContentsMargins(10, 20, 10, 20);
    navLayout->setSpacing(5);

    QToolButton *monitorBtn = createNavButton(
        ":/icon/monitor_light.svg", ":/icon/monitor_dark.svg", "监控"
    );
    QToolButton *alertBtn = createNavButton(
        ":/icon/alert_light.svg", ":/icon/alert_dark.svg", "告警"
    );
    QToolButton *logsBtn = createNavButton(
        ":/icon/log_light.svg", ":/icon/log_dark.svg", "日志"
    );
    QToolButton *statsBtn = createNavButton(
        ":/icon/statistics_light.svg", ":/icon/statistics_dark.svg", "统计"
    );
    QToolButton *settingsBtn = createNavButton(
        ":/icon/setting_light.svg", ":/icon/setting_dark.svg", "设置"
    );

    navLayout->addWidget(monitorBtn);
    navLayout->addWidget(alertBtn);
    navLayout->addWidget(logsBtn);
    navLayout->addWidget(statsBtn);
    navLayout->addWidget(settingsBtn);
    navLayout->addStretch();

    connect(monitorBtn,  &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(monitorModule); });
    connect(alertBtn,    &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(alertModule); });
    connect(logsBtn,     &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(auditLogModule); });
    connect(statsBtn,    &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(statsModule); });
    connect(settingsBtn, &QToolButton::clicked, this, [this](){ contentStack->setCurrentWidget(settingsModule); });

    monitorBtn->setChecked(true);
}

QToolButton* MainWindow::createNavButton(const QString &lightIconPath, const QString &darkIconPath, const QString &text)
{
    QToolButton *btn = new QToolButton(this);
    btn->setObjectName("navButton");
    btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btn->setIcon(QIcon(darkIconPath));
    btn->setIconSize(QSize(24, 24));
    btn->setText(text);
    btn->setCheckable(true);
    btn->setAutoExclusive(true);
    btn->setFixedSize(60, 60);
    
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
    contentStack = new QStackedWidget(this);
    contentStack->setObjectName("navPanel");
    contentStack->setStyleSheet("QWidget#navPanel { background-color: #0f172a; }");

    monitorModule = new MonitorModule(this);
    alertModule = new AlertModule(this);
    auditLogModule = new AuditLogModule(this);
    statsModule = new StatsModule(this);
    settingsModule = new SettingsModule(this);

    contentStack->addWidget(monitorModule);
    contentStack->addWidget(alertModule);
    contentStack->addWidget(auditLogModule);
    contentStack->addWidget(statsModule);
    contentStack->addWidget(settingsModule);
    
    QWidget *contentContainer = new QWidget(this);
    QHBoxLayout *contentLayout = new QHBoxLayout(contentContainer);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    
    contentLayout->addWidget(navPanel);
    contentLayout->addWidget(contentStack);
    
    mainLayout->addWidget(contentContainer);
    
    connect(alertModule, &AlertModule::alertCountChanged, this, &MainWindow::onAlertCountChanged);
    connect(alertModule, &AlertModule::viewEvidenceRequested, this, &MainWindow::onViewEvidenceRequested);
}

void MainWindow::setupROSConnections()
{
    RosBridge* ros = RosBridge::instance();
    
    if (ros->isInitialized()) {
        rosConnected_ = true;
        ros->subscribeSyncStatus("/system/sync_status");
        ros->subscribeGPS("/sensors/gps_primary/fix");
        
        connect(ros, &RosBridge::syncStatusChanged, this, &MainWindow::onSyncStatusChanged, Qt::QueuedConnection);
        connect(ros, &RosBridge::gpsUpdated, this, &MainWindow::onGpsUpdated, Qt::QueuedConnection);
        connect(ros, &RosBridge::connectionStatusChanged, this, &MainWindow::onConnectionStatusChanged, Qt::QueuedConnection);
        
        ros->spin();
    }
    
    SoundPlayer::instance()->initialize();
}

void MainWindow::updateCurrentTime()
{
    QDateTime currentTime = QDateTime::currentDateTime();
    QString timeString = currentTime.toString("yyyy-MM-dd HH:mm:ss");
    timeLabel->setText(timeString);
}

void MainWindow::onAlertCountChanged(int total, int pending)
{
    alertLabel->setText(QString("告警: %1 (%2 待处理)").arg(total).arg(pending));
    
    if (pending > 0) {
        alertLabel->setStyleSheet("color: #ef4444; font-weight: bold;");
    } else {
        alertLabel->setStyleSheet("color: #4ade80;");
    }
}

void MainWindow::onSyncStatusChanged(bool isSyncing)
{
    if (isSyncing) {
        syncLabel->setText("同步: 正常");
        syncLabel->setStyleSheet("color: #4ade80;");
    } else {
        syncLabel->setText("同步: 异常");
        syncLabel->setStyleSheet("color: #ef4444;");
    }
}

void MainWindow::onGpsUpdated(double lat, double lon, double alt, double speed, double heading)
{
    Q_UNUSED(alt);
    Q_UNUSED(speed);
    Q_UNUSED(heading);
    
    QString latDir = lat >= 0 ? "N" : "S";
    QString lonDir = lon >= 0 ? "E" : "W";
    
    gpsLabel->setText(QString("GPS: %1°%2, %3°%4")
        .arg(qAbs(lat), 0, 'f', 4).arg(latDir)
        .arg(qAbs(lon), 0, 'f', 4).arg(lonDir));
}

void MainWindow::onConnectionStatusChanged(bool connected)
{
    rosConnected_ = connected;
    
    if (connected) {
        statusLabel->setText("● 系统在线");
        statusLabel->setStyleSheet("color: #4ade80; font-weight: bold;");
    } else {
        statusLabel->setText("○ 系统离线");
        statusLabel->setStyleSheet("color: #ef4444; font-weight: bold;");
    }
}

void MainWindow::onViewEvidenceRequested(QString alertId, QString evidencePath)
{
    Q_UNUSED(alertId);
    
    if (evidencePath.isEmpty()) {
        QMessageBox::information(this, "证据查看", "该告警没有关联的证据图片。");
        return;
    }
    
    QImage image(evidencePath);
    if (image.isNull()) {
        QMessageBox::warning(this, "证据查看", "无法加载证据图片:\n" + evidencePath);
        return;
    }
    
    QDialog* dialog = new QDialog(this);
    dialog->setWindowTitle("证据图片");
    dialog->setMinimumSize(800, 600);
    
    QVBoxLayout* layout = new QVBoxLayout(dialog);
    
    QLabel* imageLabel = new QLabel(dialog);
    imageLabel->setPixmap(QPixmap::fromImage(image).scaled(
        dialog->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
    
    QLabel* pathLabel = new QLabel(evidencePath, dialog);
    pathLabel->setStyleSheet("color: #808080; font-size: 11px;");
    pathLabel->setWordWrap(true);
    layout->addWidget(pathLabel);
    
    QPushButton* closeBtn = new QPushButton("关闭", dialog);
    connect(closeBtn, &QPushButton::clicked, dialog, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignCenter);
    
    dialog->exec();
    dialog->deleteLater();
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

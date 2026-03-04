#ifndef MAIN_WINDOW_HPP
#define MAIN_WINDOW_HPP

#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "gui/modules/MonitorModule.hpp"
#include "gui/modules/AlertModule.hpp"
#include "gui/modules/AuditLogModule.hpp"
#include "gui/modules/StatsModule.hpp"
#include "gui/modules/SettingsModule.hpp"

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  MainWindow(QWidget *parent = nullptr);
  ~MainWindow();

private slots:
  void updateCurrentTime();
  void onAlertCountChanged(int total, int pending);
  void onSyncStatusChanged(bool isSyncing);
  void onGpsUpdated(double lat, double lon, double alt, double speed,
                    double heading);
  void onConnectionStatusChanged(bool connected);
  void onViewEvidenceRequested(QString alertId, QString evidencePath);

private:
  void setupUI();
  void setupStatusBar();
  void setupNavigation();
  void setupContentArea();
  void setupROSConnections();

  QToolButton *createNavButton(const QString &lightIconPath,
                               const QString &darkIconPath,
                               const QString &text);

  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;

  QWidget *centralWidget;
  QVBoxLayout *mainLayout;
  QTreeWidget *navigationTree;
  QStackedWidget *contentStack;

  QWidget *statusBarWidget;
  QWidget *navPanel;

  QLabel *statusLabel;
  QLabel *timeLabel;
  QLabel *alertLabel;
  QLabel *gpsLabel;
  QLabel *syncLabel;

  MonitorModule *monitorModule;
  AlertModule *alertModule;
  AuditLogModule *auditLogModule;
  StatsModule *statsModule;
  SettingsModule *settingsModule;

  QTimer *timeTimer;
  QTimer *rosSpinTimer;

  QPoint dragPosition;
  bool isDragging;

  bool rosConnected_;
};

#endif

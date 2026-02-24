#ifndef MAIN_WINDOW_HPP
#define MAIN_WINDOW_HPP

#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTreeWidget>
#include <QStackedWidget>
#include <QTimer>
#include <QStatusBar>

#include "MonitorModule.hpp"
#include "StatsModule.hpp"
#include "LogsModule.hpp"
#include "SettingsModule.hpp"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void updateCurrentTime();

private:
    void setupUI();
    void setupNavigation();
    void setupContentArea();
    void setupStatusBar();
    QToolButton* createNavButton(const QString &lightIconPath, const QString &darkIconPath, const QString &text);

    // Mouse event handlers for window dragging
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

    QWidget *centralWidget;
    QVBoxLayout *mainLayout;
    QTreeWidget *navigationTree;
    QStackedWidget *contentStack;

    QWidget *statusBar;
    QWidget *navPanel;

    // Status labels
    QLabel *statusLabel;
    QLabel *timeLabel;
    QLabel *alertLabel;

    // Modules
    MonitorModule *monitorModule;
    StatsModule *statsModule;
    LogsModule *logsModule;
    SettingsModule *settingsModule;

    // Timer for current time
    QTimer *timeTimer;

    // Variables for window dragging
    QPoint dragPosition;
    bool isDragging;

};

#endif // MAIN_WINDOW_HPP
#ifndef GUI__MODULES__ALERT_MODULE_HPP_
#define GUI__MODULES__ALERT_MODULE_HPP_

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <QMap>
#include <QTimer>
#include <message/msg/alert.hpp>
#include <message/msg/alert_array.hpp>
#include "gui/widgets/AlertItemWidget.hpp"

class AlertModule : public QWidget
{
    Q_OBJECT

public:
    explicit AlertModule(QWidget* parent = nullptr);
    ~AlertModule();
    
    void addAlert(const message::msg::Alert& alert);
    void addAlerts(const message::msg::AlertArray& alerts);
    
    void clearAllAlerts();
    void clearProcessedAlerts();
    
    int totalAlerts() const { return alertWidgets_.size(); }
    int pendingCount() const { return pendingCount_; }
    int confirmedCount() const { return confirmedCount_; }
    int ignoredCount() const { return ignoredCount_; }

signals:
    void alertCountChanged(int total, int pending);
    void viewEvidenceRequested(QString alertId, QString evidencePath);

public slots:
    void onAlertReceived(const message::msg::Alert& alert);
    void onAlertArrayReceived(const message::msg::AlertArray& alerts);
    void setAlertEnabled(bool enabled);
    void setSoundEnabled(bool enabled);

private slots:
    void onFilterChanged(int filter);
    void onViewEvidenceRequested(QString alertId);
    void onConfirmRequested(QString alertId);
    void onIgnoreRequested(QString alertId);
    void updateStatistics();

private:
    void setupUI();
    void setupFilterBar();
    void setupAlertList();
    void setupStatistics();
    void updateAlertList();
    void removeAlert(const QString& alertId);
    AlertItemWidget* findAlertWidget(const QString& alertId);

    QVBoxLayout* mainLayout_;
    QHBoxLayout* filterLayout_;
    QScrollArea* scrollArea_;
    QWidget* alertListWidget_;
    QVBoxLayout* alertListLayout_;
    
    QPushButton* allFilterBtn_;
    QPushButton* pendingFilterBtn_;
    QPushButton* confirmedFilterBtn_;
    QPushButton* ignoredFilterBtn_;
    QPushButton* enableAlertBtn_;
    QPushButton* soundBtn_;
    QPushButton* clearBtn_;
    
    QWidget* statsWidget_;
    QLabel* totalLabel_;
    QLabel* pendingLabel_;
    QLabel* confirmedLabel_;
    QLabel* trendLabel_;
    
    QMap<QString, AlertItemWidget*> alertWidgets_;
    int currentFilter_;
    int pendingCount_;
    int confirmedCount_;
    int ignoredCount_;
    
    bool alertEnabled_;
    bool soundEnabled_;
    
    QTimer* statsTimer_;
};

#endif

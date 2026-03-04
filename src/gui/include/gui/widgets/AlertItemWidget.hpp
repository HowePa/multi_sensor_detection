#ifndef GUI__WIDGETS__ALERT_ITEM_WIDGET_HPP_
#define GUI__WIDGETS__ALERT_ITEM_WIDGET_HPP_

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <message/msg/alert.hpp>

class AlertItemWidget : public QFrame
{
    Q_OBJECT

public:
    enum class Status {
        Pending,
        Confirmed,
        Ignored
    };
    Q_ENUM(Status)

    explicit AlertItemWidget(QWidget* parent = nullptr);
    ~AlertItemWidget() = default;
    
    void setAlert(const message::msg::Alert& alert);
    message::msg::Alert alert() const { return alert_; }
    
    void setStatus(Status status);
    Status status() const { return status_; }
    
    QString alertId() const { return QString::fromStdString(alert_.alert_id); }
    uint8_t level() const { return alert_.level; }
    QString category() const { return QString::fromStdString(alert_.category); }
    QString description() const { return QString::fromStdString(alert_.description); }
    QString sourceSensor() const { return QString::fromStdString(alert_.source_sensor_id); }
    float confidence() const { return alert_.confidence; }
    bool hasEvidence() const { return alert_.has_evidence; }
    QString evidencePath() const { return QString::fromStdString(alert_.evidence_path); }

signals:
    void viewEvidenceRequested(QString alertId);
    void confirmRequested(QString alertId);
    void ignoreRequested(QString alertId);
    void clicked();

private slots:
    void onViewEvidenceClicked();
    void onConfirmClicked();
    void onIgnoreClicked();

protected:
    void mousePressEvent(QMouseEvent* event) override;

private:
    void setupUI();
    void updateStyle();
    QString levelToString(uint8_t level) const;
    QString levelToIcon(uint8_t level) const;
    QColor levelToColor(uint8_t level) const;

    message::msg::Alert alert_;
    Status status_;
    
    QVBoxLayout* mainLayout_;
    QHBoxLayout* headerLayout_;
    QHBoxLayout* contentLayout_;
    QHBoxLayout* actionLayout_;
    
    QLabel* levelIcon_;
    QLabel* levelLabel_;
    QLabel* timeLabel_;
    QLabel* descriptionLabel_;
    QLabel* sourceLabel_;
    QLabel* confidenceLabel_;
    QLabel* statusLabel_;
    
    QPushButton* viewEvidenceBtn_;
    QPushButton* confirmBtn_;
    QPushButton* ignoreBtn_;
};

#endif

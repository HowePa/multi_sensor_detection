#ifndef GUI__MODULES__AUDIT_LOG_MODULE_HPP_
#define GUI__MODULES__AUDIT_LOG_MODULE_HPP_

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QDateTimeEdit>
#include <QComboBox>
#include <QLabel>
#include <QSplitter>
#include <QImage>
#include <message/msg/alert.hpp>

class AuditLogModule : public QWidget
{
    Q_OBJECT

public:
    explicit AuditLogModule(QWidget* parent = nullptr);
    ~AuditLogModule() = default;
    
    void refreshLogs();
    void clearLogs();

signals:
    void exportRequested(QString format);
    void cleanupRequested();

private slots:
    void onSearchClicked();
    void onSearchTextChanged(const QString& text);
    void onFilterChanged();
    void onLogItemClicked(int row, int column);
    void onLogItemDoubleClicked(int row, int column);
    void onExportCsvClicked();
    void onExportJsonClicked();
    void onExportPdfClicked();
    void onCleanupClicked();
    void onAlertReceived(const message::msg::Alert& alert);

private:
    void setupUI();
    void setupSearchBar();
    void setupLogTable();
    void setupDetailPanel();
    void setupActionBar();
    
    void loadSampleData();
    void filterLogs();
    void showLogDetail(int row);
    void clearDetailPanel();
    QString levelToString(uint8_t level) const;
    QColor levelToColor(uint8_t level) const;

    QVBoxLayout* mainLayout_;
    QHBoxLayout* searchLayout_;
    QSplitter* splitter_;
    
    QWidget* leftPanel_;
    QVBoxLayout* leftLayout_;
    QTableWidget* logTable_;
    
    QWidget* rightPanel_;
    QVBoxLayout* rightLayout_;
    QLabel* detailTitle_;
    QLabel* detailId_;
    QLabel* detailTime_;
    QLabel* detailLevel_;
    QLabel* detailSource_;
    QLabel* detailCategory_;
    QLabel* detailDescription_;
    QLabel* detailConfidence_;
    QLabel* detailEvidencePath_;
    QLabel* evidencePreview_;
    
    QDateTimeEdit* startTimeEdit_;
    QDateTimeEdit* endTimeEdit_;
    QComboBox* levelFilterCombo_;
    QComboBox* sourceFilterCombo_;
    QLineEdit* searchInput_;
    QPushButton* searchBtn_;
    QPushButton* clearBtn_;
    
    QPushButton* exportCsvBtn_;
    QPushButton* exportJsonBtn_;
    QPushButton* exportPdfBtn_;
    QPushButton* cleanupBtn_;
    
    struct LogEntry {
        QString id;
        QDateTime timestamp;
        uint8_t level;
        QString source;
        QString category;
        QString description;
        float confidence;
        QString evidencePath;
    };
    
    QList<LogEntry> allLogs_;
    int selectedRow_;
};

#endif

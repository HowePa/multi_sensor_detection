#ifndef LOGS_MODULE_HPP
#define LOGS_MODULE_HPP

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>

class LogsModule : public QWidget
{
    Q_OBJECT

public:
    LogsModule(QWidget *parent = nullptr);
    ~LogsModule();

private slots:
    void onSearchClicked();
    void onClearClicked();

private:
    void setupUI();
    void setupSearchBar();
    void setupLogTable();
    void populateLogTable();

    // UI components
    QVBoxLayout *mainLayout;
    QHBoxLayout *searchLayout;
    QLineEdit *searchInput;
    QPushButton *searchBtn;
    QPushButton *clearBtn;
    QTableWidget *logTable;
};

#endif // LOGS_MODULE_HPP
#ifndef STATS_MODULE_HPP
#define STATS_MODULE_HPP

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGridLayout>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>

using namespace QtCharts;

class StatsModule : public QWidget
{
    Q_OBJECT

public:
    StatsModule(QWidget *parent = nullptr);
    ~StatsModule();

private:
    void setupUI();
    void setupStatsCards();
    void setupChart();

    // UI components
    QVBoxLayout *mainLayout;
    QGridLayout *statsGrid;
    QChart *detectionChart;
    QChartView *chartView;
    QLineSeries *detectionSeries;
    
    // Stats cards
    struct StatsCard {
        QWidget *card;
        QVBoxLayout *layout;
        QLabel *titleLabel;
        QLabel *valueLabel;
        QLabel *trendLabel;
    };
    
    std::vector<StatsCard*> statsCards;
};

#endif // STATS_MODULE_HPP
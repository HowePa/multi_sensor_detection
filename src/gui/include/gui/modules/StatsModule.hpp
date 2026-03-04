#ifndef STATS_MODULE_HPP
#define STATS_MODULE_HPP

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGridLayout>
#include <vector>

#ifdef HAS_QT_CHARTS
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>
using namespace QtCharts;
#endif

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
    void setupChartPlaceholder();

    QVBoxLayout *mainLayout;
    QGridLayout *statsGrid;
    
#ifdef HAS_QT_CHARTS
    QChart *detectionChart;
    QChartView *chartView;
    QLineSeries *detectionSeries;
#else
    QWidget *chartPlaceholder;
    QLabel *chartPlaceholderLabel;
#endif
    
    struct StatsCard {
        QWidget *card;
        QVBoxLayout *layout;
        QLabel *titleLabel;
        QLabel *valueLabel;
        QLabel *trendLabel;
    };
    
    std::vector<StatsCard*> statsCards;
};

#endif

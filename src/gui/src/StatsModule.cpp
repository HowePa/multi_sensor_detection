#include "gui/StatsModule.hpp"
#include <QDateTime>
#include <QVariant>

StatsModule::StatsModule(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    setupStatsCards();
    setupChart();
}

StatsModule::~StatsModule()
{
    // Clean up chart
    delete detectionChart;
    delete detectionSeries;
}

void StatsModule::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);
}

void StatsModule::setupStatsCards()
{
    // Create stats grid
    statsGrid = new QGridLayout();
    statsGrid->setSpacing(20);
    
    // Create stats cards
    struct StatsData {
        QString title;
        QString value;
        QString trend;
        QString trendStyle;
    };
    
    std::vector<StatsData> statsData = {
        {"今日检测次数", "12,890", "12.5%（较昨日）", "trend-up"},
        {"今日告警次数", "18", "8.3%（较昨日）", "trend-down"},
        {"在线设备数", "4/4", "全部在线", ""},
        {"平均推理延迟", "16ms", "2ms（较昨日）", "trend-down"}
    };
    
    for (int i = 0; i < statsData.size(); i++) {
        StatsCard *card = new StatsCard();
        
        // Create card widget
        card->card = new QWidget(this);
        card->card->setProperty("class", QVariant("stats-card"));
        
        // Create layout
        card->layout = new QVBoxLayout(card->card);
        card->layout->setContentsMargins(0, 0, 0, 0);
        card->layout->setSpacing(5);
        
        // Create title label
        card->titleLabel = new QLabel(card->card);
        card->titleLabel->setProperty("class", QVariant("stats-title"));
        card->titleLabel->setText(statsData[i].title);
        
        // Create value label
        card->valueLabel = new QLabel(card->card);
        card->valueLabel->setProperty("class", QVariant("stats-value"));
        card->valueLabel->setText(statsData[i].value);
        
        // Create trend label
        card->trendLabel = new QLabel(card->card);
        if (statsData[i].trendStyle == "trend-up") {
            card->trendLabel->setProperty("class", QVariant("stats-trend-up"));
            card->trendLabel->setText("↑ " + statsData[i].trend);
        } else if (statsData[i].trendStyle == "trend-down") {
            card->trendLabel->setProperty("class", QVariant("stats-trend-down"));
            card->trendLabel->setText("↓ " + statsData[i].trend);
        } else {
            card->trendLabel->setProperty("class", QVariant("stats-trend-neutral"));
            card->trendLabel->setText(statsData[i].trend);
        }
        
        // Add widgets to layout
        card->layout->addWidget(card->titleLabel);
        card->layout->addWidget(card->valueLabel);
        card->layout->addWidget(card->trendLabel);
        
        // Add to grid
        int row = i / 2;
        int col = i % 2;
        statsGrid->addWidget(card->card, row, col);
        
        // Add to list
        statsCards.push_back(card);
    }
    
    // Add grid to main layout
    mainLayout->addLayout(statsGrid);
}

void StatsModule::setupChart()
{
    // Create chart view
    chartView = new QChartView(this);
    chartView->setMinimumHeight(400);
    
    // Create chart
    detectionChart = new QChart();
    detectionChart->setTitle("今日检测次数趋势");
    detectionChart->setTitleFont(QFont("Microsoft YaHei", 16, QFont::Bold));
    detectionChart->setTitleBrush(QBrush(QColor(45, 55, 72)));
    detectionChart->setTheme(QChart::ChartThemeLight);
    detectionChart->legend()->hide();
    
    // Create series
    detectionSeries = new QLineSeries();
    
    // Generate dummy data
    QDateTime now = QDateTime::currentDateTime();
    QList<QPointF> points;
    
    // Data points for 24 hours
    int hours[] = {0, 3, 6, 9, 12, 15, 18, 21};
    int values[] = {850, 1200, 950, 1500, 1800, 2200, 2500, 2990};
    
    for (int i = 0; i < 8; i++) {
        QDateTime time = now.addSecs(-(24 - hours[i]) * 3600);
        points.append(QPointF(time.toMSecsSinceEpoch(), values[i]));
    }
    
    detectionSeries->append(points);
    
    // Set series style
    QPen pen(QColor(66, 153, 225));
    pen.setWidth(2);
    detectionSeries->setPen(pen);
    
    // Add series to chart
    detectionChart->addSeries(detectionSeries);
    
    // Create axes
    QDateTimeAxis *axisX = new QDateTimeAxis;
    axisX->setFormat("HH:00");
    axisX->setTitleText("时间");
    axisX->setLabelsColor(QColor(74, 85, 102));
    detectionChart->addAxis(axisX, Qt::AlignBottom);
    detectionSeries->attachAxis(axisX);
    
    QValueAxis *axisY = new QValueAxis;
    axisY->setTitleText("检测次数");
    axisY->setLabelsColor(QColor(74, 85, 102));
    detectionChart->addAxis(axisY, Qt::AlignLeft);
    detectionSeries->attachAxis(axisY);
    
    // Set chart to view
    chartView->setChart(detectionChart);
    
    // Add chart to main layout
    mainLayout->addWidget(chartView);
}
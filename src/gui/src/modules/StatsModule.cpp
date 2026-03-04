#include "gui/modules/StatsModule.hpp"

StatsModule::StatsModule(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    setupStatsCards();
}

StatsModule::~StatsModule()
{
    for (auto card : statsCards) {
        delete card;
    }
    statsCards.clear();
}

void StatsModule::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);
}

void StatsModule::setupStatsCards()
{
    statsGrid = new QGridLayout();
    statsGrid->setSpacing(20);
    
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
    
    for (size_t i = 0; i < statsData.size(); i++) {
        StatsCard *card = new StatsCard();
        
        card->card = new QWidget(this);
        card->card->setStyleSheet(
            "QWidget { background-color: #1e293b; border-radius: 8px; padding: 15px; }"
        );
        
        card->layout = new QVBoxLayout(card->card);
        card->layout->setContentsMargins(15, 15, 15, 15);
        card->layout->setSpacing(5);
        
        card->titleLabel = new QLabel(card->card);
        card->titleLabel->setText(statsData[i].title);
        card->titleLabel->setStyleSheet("color: #a0a0a0; font-size: 12px;");
        
        card->valueLabel = new QLabel(card->card);
        card->valueLabel->setText(statsData[i].value);
        card->valueLabel->setStyleSheet("color: white; font-size: 24px; font-weight: bold;");
        
        card->trendLabel = new QLabel(card->card);
        if (statsData[i].trendStyle == "trend-up") {
            card->trendLabel->setText("↑ " + statsData[i].trend);
            card->trendLabel->setStyleSheet("color: #4ade80; font-size: 11px;");
        } else if (statsData[i].trendStyle == "trend-down") {
            card->trendLabel->setText("↓ " + statsData[i].trend);
            card->trendLabel->setStyleSheet("color: #f87171; font-size: 11px;");
        } else {
            card->trendLabel->setText(statsData[i].trend);
            card->trendLabel->setStyleSheet("color: #a0a0a0; font-size: 11px;");
        }
        
        card->layout->addWidget(card->titleLabel);
        card->layout->addWidget(card->valueLabel);
        card->layout->addWidget(card->trendLabel);
        
        int row = static_cast<int>(i) / 2;
        int col = static_cast<int>(i) % 2;
        statsGrid->addWidget(card->card, row, col);
        
        statsCards.push_back(card);
    }
    
    mainLayout->addLayout(statsGrid);
}

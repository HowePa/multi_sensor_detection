#ifndef GUI__MODULES__SETTINGS_MODULE_HPP_
#define GUI__MODULES__SETTINGS_MODULE_HPP_

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTreeWidget>
#include <QStackedWidget>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QGroupBox>
#include <QProgressBar>
#include <QTableWidget>

class SettingsModule : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsModule(QWidget* parent = nullptr);
    ~SettingsModule() = default;
    
    void loadSettings();
    void saveSettings();

signals:
    void settingsSaved();
    void modelSwitchRequested(QString type, QString path, QString device);
    void alertConfigChanged();

private slots:
    void onSettingItemClicked(QTreeWidgetItem* item, int column);
    void onSaveClicked();
    void onCancelClicked();
    void onResetClicked();
    void onSwitchModelClicked();
    void onTestModelClicked();
    void onAddDeviceClicked();
    void onRemoveDeviceClicked();
    void onTestConnectionClicked();
    void onAddRuleClicked();
    void onRemoveRuleClicked();
    void onCleanupStorageClicked();

private:
    void setupUI();
    void setupNavigation();
    void setupContentArea();
    
    void setupSystemSettings();
    void setupSensorSettings();
    void setupModelSettings();
    void setupAlertSettings();
    void setupStorageSettings();
    
    void applySettings();
    void resetToDefaults();
    void updateStorageInfo();
    
    QWidget* createSettingsPage();
    QGroupBox* createGroupBox(const QString& title, QWidget* parent);

    QHBoxLayout* mainLayout_;
    QTreeWidget* settingsTree_;
    QStackedWidget* settingsStack_;
    
    QWidget* systemSettingsPage_;
    QWidget* sensorSettingsPage_;
    QWidget* modelSettingsPage_;
    QWidget* alertSettingsPage_;
    QWidget* storageSettingsPage_;
    
    QLineEdit* systemNameEdit_;
    QComboBox* languageCombo_;
    QSpinBox* refreshIntervalSpin_;
    QComboBox* alertSoundCombo_;
    QComboBox* themeCombo_;
    
    QTableWidget* sensorTable_;
    QPushButton* addDeviceBtn_;
    QPushButton* removeDeviceBtn_;
    QPushButton* testConnectionBtn_;
    
    QComboBox* currentModelCombo_;
    QLineEdit* modelPathEdit_;
    QComboBox* modelDeviceCombo_;
    QComboBox* modelPrecisionCombo_;
    QDoubleSpinBox* confThresholdSpin_;
    QSpinBox* batchSizeSpin_;
    QPushButton* switchModelBtn_;
    QPushButton* testModelBtn_;
    QLabel* modelStatusLbl_;
    
    QCheckBox* alertEnabledCheck_;
    QSpinBox* antiShakeWindowSpin_;
    QCheckBox* suppressRepeatCheck_;
    QSpinBox* repeatIntervalSpin_;
    QTableWidget* ruleTable_;
    QPushButton* addRuleBtn_;
    QPushButton* removeRuleBtn_;
    
    QLineEdit* dbPathEdit_;
    QLineEdit* evidencePathEdit_;
    QSpinBox* maxRetentionSpin_;
    QSpinBox* maxStorageSpin_;
    QCheckBox* autoCleanupCheck_;
    QProgressBar* storageProgress_;
    QLabel* storageInfoLbl_;
    QPushButton* cleanupStorageBtn_;
};

#endif

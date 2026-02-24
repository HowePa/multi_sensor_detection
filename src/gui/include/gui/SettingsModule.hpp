#ifndef SETTINGS_MODULE_HPP
#define SETTINGS_MODULE_HPP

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
#include <QLabel>

class SettingsModule : public QWidget
{
    Q_OBJECT

public:
    SettingsModule(QWidget *parent = nullptr);
    ~SettingsModule();

private slots:
    void onSettingItemClicked(QTreeWidgetItem *item, int column);
    void onSaveClicked();
    void onCancelClicked();

private:
    void setupUI();
    void setupNavigation();
    void setupContentArea();
    void setupBasicSettings();
    void setupDeviceSettings();
    void setupModelSettings();
    void setupLogSettings();

    // UI components
    QHBoxLayout *mainLayout;
    QTreeWidget *settingsTree;
    QStackedWidget *settingsStack;
    
    // Settings pages
    QWidget *basicSettingsPage;
    QWidget *deviceSettingsPage;
    QWidget *modelSettingsPage;
    QWidget *logSettingsPage;
    
    // Form components
    QLineEdit *systemNameEdit;
    QComboBox *languageComboBox;
    QSpinBox *refreshIntervalSpinBox;
    QComboBox *alertSoundComboBox;
    
    QComboBox *deviceGroupComboBox;
    QComboBox *deviceIdComboBox;
    QComboBox *resolutionComboBox;
    QSpinBox *fpsSpinBox;
    
    QLineEdit *modelPathEdit;
    QComboBox *modelPrecisionComboBox;
    QSpinBox *batchSizeSpinBox;
    QDoubleSpinBox *confThresholdSpinBox;
    
    QLineEdit *logPathEdit;
    QComboBox *logLevelComboBox;
    QSpinBox *logRetentionSpinBox;
    QComboBox *logCompressionComboBox;
};

#endif // SETTINGS_MODULE_HPP
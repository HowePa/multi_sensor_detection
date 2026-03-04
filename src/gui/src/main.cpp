#include "gui/MainWindow.hpp"
#include "gui/core/ConfigManager.hpp"
#include "gui/core/RosBridge.hpp"
#include "gui/core/SoundPlayer.hpp"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QFile>

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);

  app.setApplicationName("RTDetection GUI");
  app.setApplicationVersion("1.0.0");
  app.setOrganizationName("RTDetection");

  QFile styleFile(":/styles/dark.qss");
  if (styleFile.open(QFile::ReadOnly | QFile::Text)) {
    QString styleSheet = QString::fromUtf8(styleFile.readAll());
    app.setStyleSheet(styleSheet);
    styleFile.close();
  }

  RosBridge *ros = RosBridge::instance();
  ros->initialize(argc, argv);

  ConfigManager *config = ConfigManager::instance();

  QString configPath;

  QCommandLineParser parser;
  parser.setApplicationDescription("RTDetection GUI Application");
  parser.addHelpOption();
  parser.addVersionOption();

  QCommandLineOption configOption(
      QStringList() << "c" << "config",
      QApplication::translate("main", "Path to configuration file"),
      QApplication::translate("main", "file"));
  parser.addOption(configOption);

  parser.process(app);

  if (parser.isSet(configOption)) {
    configPath = parser.value(configOption);
    qDebug() << "Config path from command line:" << configPath;
  }

  if (configPath.isEmpty()) {
    auto node = ros->getNode();
    if (node) {
      try {
        auto param = node->get_parameter("config_file");
        if (param.get_type() != rclcpp::ParameterType::PARAMETER_NOT_SET) {
          configPath = QString::fromStdString(param.as_string());
          qDebug() << "Config path from ROS parameter:" << configPath;
        }
      } catch (const std::exception &e) {
        qDebug() << "No config_file ROS parameter found";
      }
    }
  }

  if (!configPath.isEmpty() && QFile::exists(configPath)) {
    if (config->loadConfig(configPath)) {
      qDebug() << "Loaded config from:" << configPath;
    } else {
      qWarning() << "Failed to load config from:" << configPath;
    }
  } else if (!configPath.isEmpty()) {
    qWarning() << "Config file not found:" << configPath;
  } else {
    qDebug() << "No config file specified, using defaults";
  }

  SoundPlayer::instance()->initialize();

  MainWindow mainWindow;
  mainWindow.setWindowTitle("RTDetection System");
  mainWindow.show();

  int result = app.exec();

  ros->shutdown();

  return result;
}

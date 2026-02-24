#include <QApplication>
#include <QStyleFactory>
#include <QFont>
#include <QFile>
#include "gui/MainWindow.hpp"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    // Set application style
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    
    // Set application font for Chinese support
    QFont font = QFont("WenQuanYi Micro Hei", 9);
    a.setFont(font);
    
    // Load QSS styles
    QFile styleFile(":/style/nav_style.qss");
    if (styleFile.open(QIODevice::ReadOnly)) {
        QString styleSheet = QLatin1String(styleFile.readAll());
        a.setStyleSheet(styleSheet);
        styleFile.close();
    }
    
    // Create and show main window
    MainWindow w;
    w.setWindowTitle("实时图像检测系统");
    w.resize(1200, 800);
    w.show();
    
    return a.exec();
}
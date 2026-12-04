// main.cpp - 编译器前端程序入口（GUI 模式）

#include <QApplication>
#include "gui/main_window.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // 注册自定义类型 AnalysisResult，使其可以在 Qt 的信号槽机制中跨线程传递
    qRegisterMetaType<AnalysisResult>("AnalysisResult");

    // 使用微软雅黑字体，字号 10pt
    QFont globalFont("Microsoft YaHei", 10);
    globalFont.setStyleHint(QFont::SansSerif);
    app.setFont(globalFont);

    app.setApplicationName("compiler");

    // 全局 QSS
    app.setStyleSheet(
        "QMainWindow { background-color: #ffffff; }"
        "QMenuBar { background-color: #f0f0f0; color: #333333; }"
        "QMenuBar::item:selected { background-color: #e0e0e0; }"
        "QMenu { background-color: #ffffff; color: #333333; border: 1px solid #cccccc; }"
        "QMenu::item:selected { background-color: #cce5ff; }"
        "QPushButton { background-color: #e8e8e8; color: #333333; border: 1px solid #bbbbbb; padding: 5px 15px; border-radius: 3px; }"
        "QPushButton:hover { background-color: #d8d8d8; }"
        "QPushButton:disabled { background-color: #f5f5f5; color: #999999; }"
        "QTabWidget::pane { border: 1px solid #cccccc; background-color: #ffffff; }"
        "QTabBar::tab { background-color: #f0f0f0; color: #333333; padding: 6px 16px; border: 1px solid #cccccc; }"
        "QTabBar::tab:selected { background-color: #ffffff; border-bottom: 2px solid #0078d4; }"
        "QSplitter::handle { background-color: #cccccc; height: 2px; }"
        "QStatusBar { background-color: #f0f0f0; color: #333333; border-top: 1px solid #cccccc; }"
    );

    MainWindow mainWindow;
    mainWindow.show();

    // 进入 Qt 事件循环
    return app.exec();
}

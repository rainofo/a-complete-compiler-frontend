// main_window.h - 主窗口
//   组装所有 UI 组件，管理后台分析线程的生命周期
//   实时分析：用户停止输入 300ms 后自动触发（防抖）

#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QThread>
#include <QTimer>

#include "code_editor.h"
#include "syntax_highlighter.h"
#include "error_panel.h"
#include "analysis_worker.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    // 文件操作
    void onNewFile();
    void onOpenFile();
    void onSaveFile();

    void onAnalyze();

    // 分析结果
    void onAnalysisComplete(const AnalysisResult& result);
    void onAnalysisError(const QString& errorMsg);

    // 实时分析
    void onTextChanged();          // 每次按键重置防抖定时器
    void onDebounceTimeout();      // 300ms 无输入 → 触发分析

private:
    void createMenuBar();
    void createToolBar();
    void createCentralWidget();    // 编辑器 + 底部tab容器
    void createStatusBar();
    void setUIEnabled(bool enabled);
    void startBackgroundAnalysis(const QString& source);  // 启动工作线程
    void updateUIWithResult(const AnalysisResult& result); // 填充各面板

    // UI 组件
    CodeEditor* codeEditor;
    SyntaxHighlighter* syntaxHighlighter;
    ErrorPanel* errorPanel;
    QTabWidget* tabWidget;  // 底部tab容器
    QTableWidget* tokenTable;
    QTextBrowser* astView;
    QTextBrowser* tacView;
    QPushButton* btnAnalyze;    // 分析按钮
    QLabel* statusLabel;

    // 多线程
    QThread* workerThread;
    AnalysisWorker* worker;

    // 防抖
    QTimer* debounceTimer;         // singleShot，每次 textChanged 重置为 300ms

    // 状态
    bool isAnalyzing;              // 分析进行中时禁用 Analyze 按钮
    QString currentFileName;
    QString lastAnalyzedSource;    // 去重：和上次相同的源码不重复分析
};

#endif // MAIN_WINDOW_H

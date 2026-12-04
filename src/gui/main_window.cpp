// main_window.cpp - 主窗口实现
//   主线程处理 UI，工作线程执行编译分析，通过 Qt 信号槽通信
//   防抖：用户停止输入 300ms 后自动触发分析

#include "main_window.h"

#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QApplication>
#include <QFile>
#include <QTextStream>


MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , workerThread(nullptr)
    , worker(nullptr)
    , isAnalyzing(false)
{
    setWindowTitle("compiler");
    resize(1200, 800);

    // 防抖定时器：singleShot 模式，每次按键重置
    debounceTimer = new QTimer(this);
    debounceTimer->setSingleShot(true);
    debounceTimer->setInterval(300);
    connect(debounceTimer, &QTimer::timeout, this, &MainWindow::onDebounceTimeout);

    createMenuBar();
    createToolBar();
    createCentralWidget();
    createStatusBar();

    // QueuedConnection：textChanged 可能来自非主线程，确保槽在主线程执行
    connect(codeEditor, &QPlainTextEdit::textChanged,
            this, &MainWindow::onTextChanged, Qt::QueuedConnection);

    statusLabel->setText("Ready - Open file or type code to analyze");
    setUIEnabled(true);
}

MainWindow::~MainWindow() {
    if (workerThread && workerThread->isRunning()) {
        workerThread->quit();
        workerThread->wait(5000);
    }
}

//  菜单 / 工具栏
void MainWindow::createMenuBar() {
    QMenu* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("&New",     this, &MainWindow::onNewFile,  QKeySequence::New);
    fileMenu->addAction("&Open...", this, &MainWindow::onOpenFile, QKeySequence::Open);
    fileMenu->addAction("&Save",    this, &MainWindow::onSaveFile, QKeySequence::Save);
    fileMenu->addSeparator();
    fileMenu->addAction("&Quit",    qApp, &QApplication::quit,     QKeySequence::Quit);

    QMenu* analysisMenu = menuBar()->addMenu("&Analysis");
    analysisMenu->addAction("&Run Analysis", this, &MainWindow::onAnalyze,
                            QKeySequence("Ctrl+R"));
}

void MainWindow::createToolBar() {
    QToolBar* toolBar = addToolBar("Main");
    toolBar->setMovable(false);

    btnAnalyze = new QPushButton("Analyze");
    btnAnalyze->setMinimumWidth(130);
    connect(btnAnalyze, &QPushButton::clicked, this, &MainWindow::onAnalyze);

    toolBar->addWidget(btnAnalyze);
}

//  中央区域：上半编辑区 + 下半 Tab 面板（Output / Tokens / AST / TAC）
void MainWindow::createCentralWidget() {
    QSplitter* mainSplitter = new QSplitter(Qt::Vertical);  // 垂直分割器

    // 编辑器
    QWidget* editorContainer = new QWidget();
    QVBoxLayout* editorLayout = new QVBoxLayout(editorContainer);   // 垂直布局
    editorLayout->setContentsMargins(0, 0, 0, 0);   // 0边距
    codeEditor = new CodeEditor();
    syntaxHighlighter = new SyntaxHighlighter(codeEditor->document());
    editorLayout->addWidget(codeEditor);    // 添加到容器
    mainSplitter->addWidget(editorContainer);

    // 底部 Tab 面板
    tabWidget = new QTabWidget();

    // Tab 0: 错误/输出
    errorPanel = new ErrorPanel();
    tabWidget->addTab(errorPanel, "Output / Errors");

    // Tab 1: Token 表（# | Type | Lexeme | Line:Col）
    tokenTable = new QTableWidget(0, 4);
    tokenTable->setHorizontalHeaderLabels({"#", "Type", "Lexeme", "Line:Col"});
    tokenTable->horizontalHeader()->setStretchLastSection(true);
    tokenTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tokenTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tokenTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    tokenTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    tokenTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    tokenTable->setEditTriggers(QAbstractItemView::NoEditTriggers); // 只读
    tokenTable->verticalHeader()->setVisible(false);    // 隐藏默认表头
    tokenTable->setStyleSheet(
        "QTableWidget {"
        "  font-family: 'Consolas', monospace; font-size: 12px;"
        "  background-color: #ffffff; color: #333333;"
        "  gridline-color: #dddddd; border: none;"
        "}"
        "QTableWidget::item:selected { background-color: #cce5ff; color: #333333;}"
        "QHeaderView::section {"
        "  background-color: #f0f0f0; color: #333333;"
        "  padding: 4px; border: 1px solid #cccccc; font-weight: bold;"
        "}"
    );
    // 点击 token 行 → 跳转到编辑器对应行
    connect(tokenTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        QTableWidgetItem* item = tokenTable->item(row, 0);
        if (!item) return;
        int line = item->data(Qt::UserRole).toInt();
        if (line > 0) {
            QTextBlock block = codeEditor->document()->findBlockByNumber(line - 1);
            if (block.isValid()) {
                codeEditor->setTextCursor(QTextCursor(block));
                codeEditor->setFocus();
            }
        }
    });
    tabWidget->addTab(tokenTable, "Tokens");

    // Tab 2: AST 文本
    astView = new QTextBrowser();
    astView->setStyleSheet(
        "QTextBrowser { font-family: 'Consolas', monospace; font-size: 12px;"
        "  background-color: #ffffff; color: #333333; border: 1px solid #cccccc; }");
    tabWidget->addTab(astView, "AST View");

    // Tab 3: 三地址码
    tacView = new QTextBrowser();
    tacView->setStyleSheet(astView->styleSheet());
    tabWidget->addTab(tacView, "Three-Address Code");

    mainSplitter->addWidget(tabWidget);
    mainSplitter->setStretchFactor(0, 65);  // 编辑区 65%
    mainSplitter->setStretchFactor(1, 35);  // 底部分析结果区 35%
    setCentralWidget(mainSplitter);
}

void MainWindow::createStatusBar() {
    statusLabel = new QLabel("Ready");
    statusBar()->addWidget(statusLabel, 1);
    statusBar()->setStyleSheet(
        "QStatusBar { border-top: 1px solid #cccccc; padding: 2px; }");
}


//  文件操作
void MainWindow::onNewFile() {
    codeEditor->clear();
    currentFileName.clear();
    setWindowTitle("compiler - [New file]");
    errorPanel->clear();
    tokenTable->setRowCount(0);
    astView->clear();
    tacView->clear();
    statusLabel->setText("New file");
}

void MainWindow::onOpenFile() {
    QString fileName = QFileDialog::getOpenFileName(
        this, "Open Source File", QString(),
        "C Source (*.c);;Text (*.txt);;All (*.*)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Open Failed", "Cannot open: " + fileName);
        return;
    }
    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    codeEditor->setPlainText(content);
    currentFileName = fileName;
    setWindowTitle("compiler - " + fileName);
    errorPanel->clear();
    tokenTable->setRowCount(0);
    astView->clear();
    tacView->clear();
    statusLabel->setText("File loaded, analyzing...");
    startBackgroundAnalysis(content);   // 打开文件自动分析
}

void MainWindow::onSaveFile() {
    if (currentFileName.isEmpty())
        currentFileName = QFileDialog::getSaveFileName(
            this, "Save Source", "untitled.c", "C Source (*.c);;All (*.*)");
    if (currentFileName.isEmpty()) return;

    QFile file(currentFileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Save Failed", "Cannot write: " + currentFileName);
        return;
    }
    QTextStream out(&file);
    out << codeEditor->toPlainText();
    file.close();
    statusLabel->setText("Saved: " + currentFileName);
}


//  实时分析（防抖 300ms）
void MainWindow::onTextChanged() {
    if (debounceTimer) debounceTimer->start();  // 重置定时器
}

void MainWindow::onDebounceTimeout() {
    QString source = codeEditor->toPlainText();
    if (source.trimmed().isEmpty()) {   // 去除首尾空白后是空
        // 空文件：清空所有面板
        errorPanel->clear();
        tokenTable->setRowCount(0);
        astView->clear();
        tacView->clear();
        syntaxHighlighter->setTokens({});
        syntaxHighlighter->setErrorLines({});
        syntaxHighlighter->rehighlight();
        statusLabel->setText("Ready");
        return;
    }
    if (source == lastAnalyzedSource) return;   // 去重
    lastAnalyzedSource = source;
    startBackgroundAnalysis(source);
}


//  手动分析
void MainWindow::onAnalyze() {
    QString source = codeEditor->toPlainText();
    if (source.trimmed().isEmpty()) {
        errorPanel->addMessage("Source is empty", false, -1);
        return;
    }
    startBackgroundAnalysis(source);
}

//  后台分析线程管理
void MainWindow::startBackgroundAnalysis(const QString& source) {
    // 前一次分析还在跑 → 记录最新源码，等完成后自动重分析
    if (isAnalyzing) {
        lastAnalyzedSource = source;
        return;
    }

    // 清理上一轮的线程
    if (workerThread) {
        workerThread->quit();
        workerThread->wait(3000);
        delete workerThread;
        workerThread = nullptr;
    }

    isAnalyzing = true;
    setUIEnabled(false);
    statusLabel->setText("Analyzing...");

    // 创建新的工作线程
    workerThread = new QThread(this);
    worker = new AnalysisWorker();
    worker->moveToThread(workerThread); // 将 worker 移动到新线程

    // 线程启动 → 开始分析
    connect(workerThread, &QThread::started, worker, [this, source]() { worker->runAnalysis(source); });

    // 分析完成/出错 → 通知主线程
    connect(worker, &AnalysisWorker::analysisComplete, this, &MainWindow::onAnalysisComplete);
    connect(worker, &AnalysisWorker::analysisError, this, &MainWindow::onAnalysisError);

    // 完成或出错后自动退出线程
    connect(worker, &AnalysisWorker::analysisComplete, workerThread, &QThread::quit);
    connect(worker, &AnalysisWorker::analysisError, workerThread, &QThread::quit);

    // 线程退出后自动删除 worker
    connect(workerThread, &QThread::finished, worker, &QObject::deleteLater);

    workerThread->start();
}


//  结果展示
void MainWindow::onAnalysisComplete(const AnalysisResult& result) {
    updateUIWithResult(result);
    isAnalyzing = false;
    setUIEnabled(true);

    // 分析期间用户继续输入了 → 等 500ms 冷却后重分析
    QString currentSource = codeEditor->toPlainText();
    if (currentSource != lastAnalyzedSource && !currentSource.trimmed().isEmpty()) {
        lastAnalyzedSource = currentSource;
        QTimer::singleShot(500, this, [this]() {    // 延时，接收对象，回调函数
            QString src = codeEditor->toPlainText();
            if (src != lastAnalyzedSource && !src.trimmed().isEmpty()) {
                lastAnalyzedSource = src;
                startBackgroundAnalysis(src);
            }
        });
    }
}

void MainWindow::onAnalysisError(const QString& errorMsg) {
    errorPanel->addMessage("Internal error: " + errorMsg, true, -1);
    statusLabel->setText("Analysis failed");
    isAnalyzing = false;
    setUIEnabled(true);
}

// 将分析结果填充到各个面板
void MainWindow::updateUIWithResult(const AnalysisResult& result) {
    errorPanel->clear();

    // 统计信息
    errorPanel->addMessage(
        QString("Tokens: %1  |  Parse steps: %2  |  AST nodes: %3  |  Time: %4 ms")
            .arg(result.tokenCount).arg(result.parseSteps)
            .arg(result.astNodeCount).arg(result.totalTimeMs, 0, 'f', 2),   // 2位小数
        false, -1);

    // Token 表
    tokenTable->setRowCount(0);
    tokenTable->setRowCount(result.tokens.size());
    for (int i = 0; i < result.tokens.size(); i++) {
        const TokenInfo& t = result.tokens[i];

        auto* idxItem = new QTableWidgetItem(QString::number(i));
        idxItem->setData(Qt::UserRole, t.line);  // 存行号供点击跳转
        idxItem->setForeground(QColor("#555555"));
        tokenTable->setItem(i, 0, idxItem);

        // Type 列按前缀着色
        auto* typeItem = new QTableWidgetItem(t.type);
        if (t.type == "TOKEN_ERROR" || t.type == "TOKEN_EOF") typeItem->setForeground(QColor("#cc0000"));
        else if (t.type.startsWith("KW_")) typeItem->setForeground(QColor("#569CD6"));
        else if (t.type.startsWith("OP_")) typeItem->setForeground(QColor("#886600"));
        else if (t.type.startsWith("LIT_")) typeItem->setForeground(QColor("#B5CEA8"));
        else if (t.type.startsWith("DELIM_")) typeItem->setForeground(QColor("#c586c0"));
        else typeItem->setForeground(QColor("#333333"));
        tokenTable->setItem(i, 1, typeItem);

        auto* lexItem = new QTableWidgetItem(t.lexeme);
        lexItem->setForeground(QColor("#333333"));
        tokenTable->setItem(i, 2, lexItem);

        auto* locItem = new QTableWidgetItem(
            QString("%1:%2").arg(t.line).arg(t.column));
        locItem->setForeground(QColor("#555555"));
        tokenTable->setItem(i, 3, locItem);
    }

    // 自动选中并滚动到第一个 error token
    for (int i = 0; i < result.tokens.size(); i++) {
        if (result.tokens[i].type == "TOKEN_ERROR") {
            tokenTable->selectRow(i);
            tokenTable->scrollToItem(tokenTable->item(i, 0));
            break;
        }
    }

    // 语义错误
    if (!result.semanticErrors.isEmpty()) {
        errorPanel->addMessage(
            QString("Semantic errors (%1):").arg(result.semanticErrors.size()), false, -1);
        for (const auto& err : result.semanticErrors) {
            errorPanel->addMessage(
                QString("  [%1:%2] %3").arg(err.line).arg(err.column)
                    .arg(QString::fromStdString(err.message)),
                true, err.line);
        }
    }

    // 语法错误（限显 500 条）
    if (!result.parseErrors.isEmpty()) {
        int displayCount = qMin(result.parseErrors.size(), 500);
        errorPanel->addMessage(
            QString("Parse errors (%1):").arg(result.parseErrors.size()), false, -1);
        for (int i = 0; i < displayCount; i++)
            errorPanel->addMessage("  " + result.parseErrors[i], true, -1);
        if (result.parseErrors.size() > 500) {
            errorPanel->addMessage(QString("  ... and %1 more").arg(result.parseErrors.size() - 500), false, -1);
        }
    }

    // 状态栏
    if (result.parseErrors.isEmpty() && result.semanticErrors.isEmpty()) {
        statusLabel->setText(
            QString("OK - %1 tokens, %2 ms")
                .arg(result.tokenCount)
                .arg(result.totalTimeMs, 0, 'f', 2));
    } else {
        statusLabel->setText(
            QString("%1 error(s), %2 tokens")
                .arg(result.parseErrors.size() + result.semanticErrors.size())
                .arg(result.tokenCount));
    }

    // AST / TAC 视图
    if (!result.astString.isEmpty())
        astView->setPlainText(result.astString);
    if (!result.tacString.isEmpty())
        tacView->setPlainText(result.tacString);

    // 高亮，传入Token数据，设置错误行，再统一刷新
    syntaxHighlighter->setTokens(result.tokens);
    syntaxHighlighter->setErrorLines(result.errorLines);
    syntaxHighlighter->rehighlight();
}

void MainWindow::setUIEnabled(bool enabled) {
    btnAnalyze->setEnabled(enabled);
}

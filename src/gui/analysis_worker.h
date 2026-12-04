// analysis_worker.h - 后台分析线程
//   AnalysisWorker 运行在 QThread 中，依次执行 词法→语法→语义 三个阶段
//   AnalysisResult 是分析结果的数据载体，通过信号跨线程传回主线程

#ifndef ANALYSIS_WORKER_H
#define ANALYSIS_WORKER_H

#include <QObject>
#include <QString>
#include <QSet>
#include <QElapsedTimer>

#include "../lexer/lexer.h"
#include "../parser/parser.h"
#include "../semantic/semantic_analyzer.h"

// Token 的 Qt 包装（std::string → QString）
struct TokenInfo {
    QString type;
    QString lexeme;
    int line;
    int column;
};

// 分析结果汇总：供 MainWindow::updateUIWithResult 填充各面板
struct AnalysisResult {
    int tokenCount;
    int parseSteps;
    int astNodeCount;
    double totalTimeMs;
    double lexerTimeMs;
    double parserTimeMs;
    double semanticTimeMs;
    QList<TokenInfo> tokens;
    QStringList parseErrors;
    QList<SemanticError> semanticErrors;
    QSet<int> errorLines;           // 有错误的行号，供高亮器标红
    QString astString;              // AST 文本表示
    QString tacString;              // 三地址码文本
};

Q_DECLARE_METATYPE(AnalysisResult)  // 允许通过 QVariant/signal 传递

class AnalysisWorker : public QObject {
    Q_OBJECT
public:
    explicit AnalysisWorker(QObject* parent = nullptr);

public slots:
    // 在工作线程中执行完整的前端分析流水线
    void runAnalysis(const QString& sourceCode);

signals:
    void analysisComplete(const AnalysisResult& result);
    void analysisError(const QString& errorMessage);

private:
    Lexer lexer;
    Parser parser;
    SemanticAnalyzer semantic;
    bool initialized;   // 首次调用时延迟初始化 lexer + parser
};

#endif // ANALYSIS_WORKER_H

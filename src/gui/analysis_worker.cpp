// analysis_worker.cpp - 后台分析实现
//   源代码 → Lexer → Token流 → Parser → AST → Semantic → 错误列表
//   每阶段用 QElapsedTimer 独立计时，最后填充 AnalysisResult 并 emit

#include "analysis_worker.h"
#include <algorithm>
#include "../codegen/tac.h"

AnalysisWorker::AnalysisWorker(QObject* parent): QObject(parent), initialized(false){
}

void AnalysisWorker::runAnalysis(const QString& sourceCode) {
    AnalysisResult result;

    if (!initialized) {
        try {
            lexer.initialize();
            parser.initialize();
            initialized = true;
        } catch (const std::exception& e) {
            emit analysisError(QString("Init failed: ") + e.what());
            return;
        }
    }

    QElapsedTimer totalTimer;
    totalTimer.start();

    // 阶段 1：词法分析
    QElapsedTimer lexerTimer;
    lexerTimer.start();

    std::vector<Token> tokens;
    try {
        tokens = lexer.tokenize(sourceCode.toStdString());
    } catch (const std::exception& e) {
        emit analysisError(QString("Lexer error: ") + e.what());
        return;
    }
    result.lexerTimeMs = lexerTimer.nsecsElapsed() / 1e6;   // 转为毫秒
    result.tokenCount = static_cast<int>(tokens.size());

    // 将 Token 转为 Qt 友好的 TokenInfo 列表
    for (const auto& tok : tokens) {
        TokenInfo info;
        info.type = QString::fromStdString(tokenTypeToString(tok.type));
        info.lexeme = QString::fromStdString(tok.lexeme);
        info.line = tok.line;
        info.column = tok.column;
        result.tokens.append(info);
    }

    // 阶段 2：语法分析
    QElapsedTimer parserTimer;
    parserTimer.start();

    ParseResult parseResult;
    try {
        parseResult = parser.parse(tokens);
    } catch (const std::exception& e) {
        emit analysisError(QString("Parser error: ") + e.what());
        return;
    }
    result.parserTimeMs = parserTimer.nsecsElapsed() / 1e6;
    result.parseSteps = static_cast<int>(parser.getSteps().size());

    for (const auto& err : parseResult.errors)
        result.parseErrors.append(QString::fromStdString(err));

    // 词法错误行号（无法识别的字符）
    for (const auto& token : tokens) {
        if (token.type == TokenType::TOKEN_ERROR)
            result.errorLines.insert(token.line);
    }

    // 阶段 3：语义分析
    QElapsedTimer semanticTimer;
    semanticTimer.start();

    std::vector<SemanticError> semErrors;
    try {
        // 仅语法成功（有 AST）时才做语义分析
        if (parseResult.astRoot)
            semErrors = semantic.analyze(parseResult.astRoot);
    } catch (const std::exception& e) {
        result.parseErrors.append(QString("Semantic error: ") + e.what());
    }
    result.semanticTimeMs = semanticTimer.nsecsElapsed() / 1e6;

    for (const auto& err : semErrors) {
        result.semanticErrors.append(err);
        if (err.line > 0)
            result.errorLines.insert(err.line);
    }

    // 汇总
    result.totalTimeMs = totalTimer.nsecsElapsed() / 1e6;

    // AST 文本表示 + 三地址码
    if (parseResult.astRoot) {
        std::string astStr = parseResult.astRoot->toString();
        result.astString = QString::fromStdString(astStr);
        result.astNodeCount = std::count(astStr.begin(), astStr.end(), '\n');

        TacGenerator tacGen;
        auto tacInstrs = tacGen.generate(parseResult.astRoot.get());
        result.tacString = QString::fromStdString(TacGenerator::toString(tacInstrs));
    }

    // 跨线程传回结果（Qt 信号槽保证线程安全）
    emit analysisComplete(result);
}

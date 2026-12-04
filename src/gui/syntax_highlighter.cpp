// syntax_highlighter.cpp - 基于词法分析 Token 的语法高亮
//   关键字/数字/字符/错误Token 由词法分析结果决定颜色
//   注释由正则补全（词法分析器跳过注释不产生 Token）

#include "syntax_highlighter.h"

SyntaxHighlighter::SyntaxHighlighter(QTextDocument* parent): QSyntaxHighlighter(parent){
    // 格式定义
    keywordFormat.setForeground(QColor("#0000aa"));
    keywordFormat.setFontWeight(QFont::Bold);

    numberFormat.setForeground(QColor("#006600"));

    charFormat.setForeground(QColor("#aa4400"));

    commentFormat.setForeground(QColor("#557733"));
    commentFormat.setFontItalic(true);

    errorTokenFormat.setForeground(QColor("#cc0000"));

    errorLineFormat.setUnderlineColor(QColor("#cc0000"));
    errorLineFormat.setUnderlineStyle(QTextCharFormat::WaveUnderline);

    commentStartExpr = QRegularExpression("/\\*");
    commentEndExpr = QRegularExpression("\\*/");
}

QTextCharFormat SyntaxHighlighter::formatForToken(const QString& type) const {
    if (type.startsWith("KW_"))
        return keywordFormat;
    if (type == "LIT_INTEGER" || type == "LIT_FLOAT")
        return numberFormat;
    if (type == "LIT_CHAR")
        return charFormat;
    if (type == "TOKEN_ERROR")
        return errorTokenFormat;
    return QTextCharFormat();   // 标识符、运算符等 → 无额外格式
}

void SyntaxHighlighter::setTokens(const QList<TokenInfo>& tokens) { // 存token表
    tokensByLine.clear();
    for (const auto& t : tokens)
        tokensByLine[t.line].append(t);
}

void SyntaxHighlighter::setErrorLines(const QSet<int>& lines) { // 设置错误行
    errorLines = lines;
}

void SyntaxHighlighter::highlightBlock(const QString& text) {
    int lineNum = currentBlock().blockNumber() + 1;

    // 1. 基于词法分析 Token 着色
    auto it = tokensByLine.find(lineNum);
    if (it != tokensByLine.end()) {
        for (const TokenInfo& tok : it.value()) {
            int col = tok.column - 1;   // 转为0索引
            int len = tok.lexeme.length();
            if (col < 0 || col + len > text.length()) continue;

            QTextCharFormat fmt = formatForToken(tok.type);
            if (!fmt.properties().isEmpty())
                setFormat(col, len, fmt);
        }
    }

    // 2. 单行注释（词法分析器不产生注释 Token）
    QRegularExpression singleLineComment("//[^\n]*");
    auto mc = singleLineComment.globalMatch(text);
    while (mc.hasNext()) {
        auto m = mc.next();
        setFormat(m.capturedStart(), m.capturedLength(), commentFormat);
    }

    // 3. 多行注释
    setCurrentBlockState(0);
    int startIndex = 0;
    if (previousBlockState() != 1) {
        auto m = commentStartExpr.match(text, startIndex);
        startIndex = m.hasMatch() ? m.capturedStart() : -1;
    }
    while (startIndex >= 0) {
        auto m = commentEndExpr.match(text, startIndex);
        if (m.hasMatch()) {
            int len = m.capturedEnd() - startIndex;
            setFormat(startIndex, len, commentFormat);
            auto next = commentStartExpr.match(text, m.capturedEnd());
            startIndex = next.hasMatch() ? next.capturedStart() : -1;
        } else {
            setCurrentBlockState(1);
            setFormat(startIndex, text.length() - startIndex, commentFormat);
            break;
        }
    }

    // 4. 错误行波浪线
    if (errorLines.contains(lineNum))
        setFormat(0, text.length(), errorLineFormat);
}

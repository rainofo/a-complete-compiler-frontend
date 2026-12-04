// syntax_highlighter.h - 语法高亮器
//   基于词法分析 Token 结果着色，注释由正则补全（词法分析器跳过注释不产生 Token）

#ifndef SYNTAX_HIGHLIGHTER_H
#define SYNTAX_HIGHLIGHTER_H

#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QSet>
#include <QMap>
#include <QList>

#include "analysis_worker.h"  // TokenInfo

class SyntaxHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit SyntaxHighlighter(QTextDocument* parent = nullptr);

    // 分析完成后由 MainWindow 调用
    void setTokens(const QList<TokenInfo>& tokens);
    void setErrorLines(const QSet<int>& lines);

protected:
    void highlightBlock(const QString& text) override;

private:
    QTextCharFormat formatForToken(const QString& type) const;

    // 注释（词法分析器不产生注释 Token，仍需正则）
    QRegularExpression commentStartExpr;
    QRegularExpression commentEndExpr;

    // 格式
    QTextCharFormat keywordFormat;
    QTextCharFormat numberFormat;
    QTextCharFormat charFormat;
    QTextCharFormat commentFormat;
    QTextCharFormat errorTokenFormat;
    QTextCharFormat errorLineFormat;

    // Token 数据（按行索引，1-based）
    QMap<int, QList<TokenInfo>> tokensByLine;
    QSet<int> errorLines;
};

#endif // SYNTAX_HIGHLIGHTER_H

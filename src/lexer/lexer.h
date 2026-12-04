// lexer.h - 词法分析器主接口
#ifndef LEXER_H
#define LEXER_H

#include "token.h"
#include "dfa.h"
#include "dfa_minimizer.h"
#include <vector>
#include <string>
#include <memory>
#include <istream>

// 前向声明：双缓冲输入类
class LexerBuffer;

// 词法分析器类
class Lexer {
public:
    Lexer();
    ~Lexer();

    // 初始化词法分析器：构建所有正则表达式对应的 NFA → DFA → 合并 → 最小化
    // 必须在使用 tokenize() 之前调用
    void initialize();

    // 对输入的源代码进行词法分析，返回 Token 序列
    std::vector<Token> tokenize(std::istream& input);
    std::vector<Token> tokenize(const std::string& source);

    // 获取合并后的 DFA（用于调试和可视化）
    const DFA& getDFA() const;

private:
    DFA combinedDFA;            // 合并所有 Token 类型后的最终 DFA

    // 构建多字符运算符 NFA（如 "==", "<=", "++" 等）
    // 中间状态设为前一个较短运算符的接受状态，实现最长匹配
    static NFA buildMultiCharOpNFA(const std::string& op,
                                   const std::vector<TokenType>& prefixTypes,
                                   TokenType finalType);

    // 将所有 NFA 合并为一个大 NFA（通过 ε 转移连接各子 NFA 的起始状态）
    NFA unionAllNFAs(const std::vector<NFA>& nfaList);

    // 从双缓冲中提取下一个 Token（最长匹配原则）
    Token extractNextToken(LexerBuffer& buf);

    // 判断字符是否为空白字符（空格、制表符、换行等）
    bool isWhitespace(char c) const;

    // 判断字符是否为字母或下划线（标识符起始字符）
    bool isAlpha(char c) const;

    // 判断字符是否为数字
    bool isDigit(char c) const;
};

#endif // LEXER_H

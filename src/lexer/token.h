// token.h - 词法分析 Token 类型定义
// 功能：定义编译器前端所有 Token 的类型枚举和 Token 结构体
#ifndef TOKEN_H
#define TOKEN_H

#include <string>
#include <unordered_map>

// TokenType 枚举：定义源语言中所有可能的 Token 类别
enum class TokenType {

    // 关键字 (Keywords)
    KW_INT,             // int
    KW_FLOAT,           // float
    KW_CHAR,            // char
    KW_VOID,            // void
    KW_IF,              // if
    KW_ELSE,            // else
    KW_WHILE,           // while
    KW_FOR,             // for
    KW_RETURN,          // return
    KW_BREAK,           // break

    // 标识符 (Identifier)
    IDENTIFIER,         // 用户自定义标识符，如变量名、函数名

    // 常量字面量 (Literals)
    LIT_INTEGER,        // 整型常量，如 123
    LIT_FLOAT,          // 浮点常量，如 3.14
    LIT_CHAR,           // 字符常量，如 'a'

    // 运算符 (Operators)
    OP_PLUS,            // +
    OP_MINUS,           // -
    OP_MULTIPLY,        // *
    OP_DIVIDE,          // /
    OP_MODULO,          // %
    OP_ASSIGN,          // =
    OP_EQ,              // ==
    OP_NEQ,             // !=
    OP_LT,              // <
    OP_GT,              // >
    OP_LE,              // <=
    OP_GE,              // >=
    OP_AND,             // &&
    OP_OR,              // ||
    OP_NOT,             // !

    // 分隔符 (Delimiters)
    DELIM_LPAREN,       // (
    DELIM_RPAREN,       // )
    DELIM_LBRACE,       // {
    DELIM_RBRACE,       // }
    DELIM_SEMICOLON,    // ;
    DELIM_COMMA,        // ,

    // 特殊
    TOKEN_EOF,          // 文件结束标记
    TOKEN_ERROR,        // 非法字符/错误 Token
    TOKEN_UNKNOWN       // 未知类型（初始化默认值）
};

// Token 结构体：存储一个词法单元的所有信息
struct Token {
    TokenType type;         // Token 类型
    std::string lexeme;     // 词素（源代码中的原始字符串）
    int line;               // 所在行号（从 1 开始计数）
    int column;             // 所在列号（从 1 开始计数）

    // 默认构造函数，初始化为未知类型
    Token() : type(TokenType::TOKEN_UNKNOWN), lexeme(""), line(0), column(0) {}

    // 带参构造函数
    Token(TokenType t, const std::string& lex, int ln, int col)
        : type(t), lexeme(lex), line(ln), column(col) {}
};

// 关键字映射表：字符串 → TokenType，用于快速判断标识符是否为关键字
inline const std::unordered_map<std::string, TokenType>& getKeywordMap() {
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"int",      TokenType::KW_INT},
        {"float",    TokenType::KW_FLOAT},
        {"char",     TokenType::KW_CHAR},
        {"void",     TokenType::KW_VOID},
        {"if",       TokenType::KW_IF},
        {"else",     TokenType::KW_ELSE},
        {"while",    TokenType::KW_WHILE},
        {"for",      TokenType::KW_FOR},
        {"return",   TokenType::KW_RETURN},
        {"break",    TokenType::KW_BREAK},
    };
    return keywords;
}

// 工具函数：将 TokenType 转为可读字符串（用于调试和错误输出）
inline const char* tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::KW_INT:       return "KW_INT";
        case TokenType::KW_FLOAT:     return "KW_FLOAT";
        case TokenType::KW_CHAR:      return "KW_CHAR";
        case TokenType::KW_VOID:      return "KW_VOID";
        case TokenType::KW_IF:        return "KW_IF";
        case TokenType::KW_ELSE:      return "KW_ELSE";
        case TokenType::KW_WHILE:     return "KW_WHILE";
        case TokenType::KW_FOR:       return "KW_FOR";
        case TokenType::KW_RETURN:    return "KW_RETURN";
        case TokenType::KW_BREAK:     return "KW_BREAK";
        case TokenType::IDENTIFIER:   return "IDENTIFIER";
        case TokenType::LIT_INTEGER:  return "LIT_INTEGER";
        case TokenType::LIT_FLOAT:    return "LIT_FLOAT";
        case TokenType::LIT_CHAR:     return "LIT_CHAR";
        case TokenType::OP_PLUS:      return "OP_PLUS";
        case TokenType::OP_MINUS:     return "OP_MINUS";
        case TokenType::OP_MULTIPLY:  return "OP_MULTIPLY";
        case TokenType::OP_DIVIDE:    return "OP_DIVIDE";
        case TokenType::OP_MODULO:    return "OP_MODULO";
        case TokenType::OP_ASSIGN:    return "OP_ASSIGN";
        case TokenType::OP_EQ:        return "OP_EQ";
        case TokenType::OP_NEQ:       return "OP_NEQ";
        case TokenType::OP_LT:        return "OP_LT";
        case TokenType::OP_GT:        return "OP_GT";
        case TokenType::OP_LE:        return "OP_LE";
        case TokenType::OP_GE:        return "OP_GE";
        case TokenType::OP_AND:       return "OP_AND";
        case TokenType::OP_OR:        return "OP_OR";
        case TokenType::OP_NOT:       return "OP_NOT";
        case TokenType::DELIM_LPAREN:    return "DELIM_LPAREN";
        case TokenType::DELIM_RPAREN:    return "DELIM_RPAREN";
        case TokenType::DELIM_LBRACE:    return "DELIM_LBRACE";
        case TokenType::DELIM_RBRACE:    return "DELIM_RBRACE";
        case TokenType::DELIM_SEMICOLON: return "DELIM_SEMICOLON";
        case TokenType::DELIM_COMMA:     return "DELIM_COMMA";
        case TokenType::TOKEN_EOF:   return "TOKEN_EOF";
        case TokenType::TOKEN_ERROR: return "TOKEN_ERROR";
        default:                     return "TOKEN_UNKNOWN";
    }
}

#endif // TOKEN_H

// semantic_analyzer.h - 语义分析器
// 功能：对 AST 进行语义检查，包括类型检查、作用域检查、声明检查等
// 主要检查项：
//   1. 变量/函数是否先声明后使用
//   2. 类型是否兼容（赋值、运算、函数调用实参匹配）
//   3. 作用域是否正确
//   4. return 语句类型是否与函数返回类型匹配
//   5. break 是否在循环内使用

#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "symbol_table.h"
#include "../parser/ast.h"
#include "../lexer/token.h"
#include <vector>
#include <string>

// 语义错误信息
struct SemanticError {
    int line;                                        // 行号
    int column;                                      // 列号
    std::string message;                             // 错误描述
    std::string severity;                            // 严重程度："error" 或 "warning"
};

// 语义分析器
class SemanticAnalyzer {
public:
    SemanticAnalyzer();

    // 对 AST 执行语义分析，返回错误和警告信息列表
    std::vector<SemanticError> analyze(std::shared_ptr<ASTNode> astRoot);

    // 获取符号表引用
    const SymbolTable& getSymbolTable() const;

private:
    SymbolTable symTable;                            // 符号表
    std::vector<SemanticError> errors;               // 语义错误列表
    int inLoopDepth;                                 // 当前嵌套的循环深度（检查 break/continue）
    std::string currentFuncName;                     // 当前正在检查的函数名（return 语句需要查符号表获取返回类型）

    // 遍历 AST 进行声明收集（第一遍：收集所有声明）
    void collectDeclarations(std::shared_ptr<ASTNode> node);

    // 遍历 AST 进行类型检查（第二遍：检查表达式的类型）
    void typeCheck(std::shared_ptr<ASTNode> node);

    // 检查表达式的类型
    TokenType checkExpressionType(std::shared_ptr<ASTNode> node);

    // 检查两个类型是否兼容（可互相赋值/转换）
    bool areTypesCompatible(TokenType t1, TokenType t2) const;

    // 检查类型是否为数值类型（可用于算术运算）
    bool isNumericType(TokenType type) const;

    // 添加错误
    void addError(int line, int column, const std::string& msg, bool isWarning = false);
};

#endif // SEMANTIC_ANALYZER_H

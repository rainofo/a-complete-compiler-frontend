// ast.h - 抽象语法树 (AST) 节点定义
// 功能：定义 AST 节点类型，用于存储语法分析的结果
// AST（Abstract Syntax Tree）是语法分析的关键输出：
//   - 相比解析树（Parse Tree），AST 省略了冗余的中间节点
//   - AST 是后续语义分析和中间代码生成的基础
//   - 每个节点对应用户程序中的一个语法构造
// 节点类型覆盖类 C 语言的主要语法结构：
//   程序、声明、语句、表达式等

#ifndef AST_H
#define AST_H

#include "../lexer/token.h"
#include <vector>
#include <string>
#include <memory>

// ASTNodeType - AST 节点类型枚举
enum class ASTNodeType {
    // 程序级
    PROGRAM,             // 整个程序（根节点）

    // 声明
    VAR_DECL,            // 变量声明：int x;
    FUNC_DECL,           // 函数声明/定义
    PARAM_DECL,          // 形参声明

    // 类型
    TYPE_SPEC,           // 类型说明符：int, float, char, void

    // 语句
    COMPOUND_STMT,       // 复合语句（块）：{ ... }
    EXPR_STMT,           // 表达式语句：expr;
    IF_STMT,             // if 语句
    WHILE_STMT,          // while 语句
    FOR_STMT,            // for 语句
    RETURN_STMT,         // return 语句
    BREAK_STMT,          // break 语句

    // 表达式
    ASSIGN_EXPR,         // 赋值表达式：x = expr
    BINARY_EXPR,         // 二元表达式：a + b, a && b 等
    UNARY_EXPR,          // 一元表达式：-a, !a
    FUNC_CALL,           // 函数调用：foo(args)
    ID_EXPR,             // 标识符
    INT_LITERAL,         // 整型字面量
    FLOAT_LITERAL,       // 浮点字面量
    CHAR_LITERAL,        // 字符字面量
};

// ASTNode - 抽象语法树节点
struct ASTNode {
    ASTNodeType nodeType;                            // 节点类型
    std::string value;                               // 节点值（标识符名、字面量等）
    TokenType dataType;                              // 数据类型（语义分析后填充）
    std::vector<std::shared_ptr<ASTNode>> children;  // 子节点列表

    int line;                                        // 源代码行号（用于错误报告）
    int column;                                      // 源代码列号

    ASTNode();
    ASTNode(ASTNodeType type, const std::string& val = "", int ln = 0, int col = 0);

    // 添加子节点
    void addChild(std::shared_ptr<ASTNode> child);

    // 获取子节点数量
    int childCount() const;

    // 获取第 index 个子节点
    std::shared_ptr<ASTNode> getChild(int index) const;

    // 将 AST 转为可读的树状字符串（用于调试和可视化）
    std::string toString(int depth = 0) const;

    // 将节点类型转为字符串
    static std::string nodeTypeToString(ASTNodeType type);
};

#endif // AST_H

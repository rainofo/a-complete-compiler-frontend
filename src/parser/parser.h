// parser.h - LALR(1) 语法分析器主接口
// 功能：使用 LALR(1) 分析表对 Token 流进行移进-规约分析，构建 AST
// LALR(1) 分析的驱动算法：
//     令 s = 栈顶状态, a = 当前输入符号
//       push(t), 读下一个输入符号
//       从栈中弹出 |β| 个状态
//       令 t = 新的栈顶状态
//       输出产生式 A → β
//       分析成功，退出
//       错误恢复/报告

#ifndef PARSER_H
#define PARSER_H

#include "grammar.h"
#include "lalr_table.h"
#include "ast.h"
#include "../lexer/token.h"
#include <vector>
#include <string>
#include <memory>

// ASTRule - 描述单个产生式如何构建 AST 节点
// 每个产生式对应一条规则
struct ASTRule {
    ASTNodeType nodeType = ASTNodeType::COMPOUND_STMT;
    std::string staticValue;           // 值
    std::vector<int> childSlots;       // 直接子节点
    std::vector<int> flattenSlots;     // 展开子节点
    int valueSlot = -1;                // 提取节点值的索引（-1 表示无）
    bool valueFromProdRhs = false;     // 是否提取结点值
    bool isPassThrough = false;        // 不创建新节点，直接返回，比如stmt到具体语句类型
};

// 语法分析结果
struct ParseResult {
    bool success;                                    // 分析是否成功
    std::shared_ptr<ASTNode> astRoot;                // AST 根节点
    std::vector<std::string> errors;                 // 错误信息列表
    std::vector<std::string> warnings;               // 警告信息列表

    ParseResult();
};

// Parser - LALR(1) 语法分析器
class Parser {
public:
    Parser();

    // 初始化分析器：构建 LALR(1) 分析表
    void initialize();

    // 对 Token 序列进行语法分析，返回分析结果（含 AST）
    ParseResult parse(const std::vector<Token>& tokens);

    // 获取分析表（调试用）
    const LALRTable& getTable() const;

    // 获取分析过程中的状态栈变化（调试/可视化用）
    struct StepRecord {
        int state;                                   // 当前状态
        std::string action;                          // 执行的动作描述
        std::string stackSnapshot;                   // 栈快照
    };
    const std::vector<StepRecord>& getSteps() const;

private:
    Grammar grammar;                                 // 类 C 语言文法
    LALRTable table;                                 // LALR(1) 分析表
    std::vector<StepRecord> steps;                   // 分析步骤记录

    // 终结符名称 → TokenType 的映射（用于将 Token 匹配到分析表索引）
    std::unordered_map<TokenType, int> tokenTypeToTerminalMap;

    // 非终结符名称 → 非终结符索引的映射
    std::unordered_map<std::string, int> nonTerminalNameToIndex;

    // AST 规则表：产生式索引 → AST 构建规则
    std::vector<ASTRule> astRules;

    // 构建符号映射表
    void buildSymbolMaps();

    // 初始化 AST 构建规则表（每个产生式对应一条规则）
    void buildASTRules();

    // 在分析过程中构建 AST 的辅助栈
    struct StackElement {
        int state;
        std::shared_ptr<ASTNode> node;
    };

    // 根据产生式规约，构建对应的 AST 节点
    std::shared_ptr<ASTNode> buildASTNode(const Production& prod,
                                           std::vector<std::shared_ptr<ASTNode>>& rhsNodes,
                                           const Token& lookahead);

    // 错误恢复
    bool attemptErrorRecovery(std::vector<StackElement>& parseStack,
                               int& tokenIndex, const std::vector<Token>& tokens);
};

#endif // PARSER_H

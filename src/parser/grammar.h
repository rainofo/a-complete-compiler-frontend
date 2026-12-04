// grammar.h - 上下文无关文法

#ifndef GRAMMAR_H
#define GRAMMAR_H

#include "../lexer/token.h"
#include <vector>
#include <string>
#include <set>
#include <unordered_map>

// 符号类型枚举
enum class SymbolType {
    TERMINAL,        // 终结符（Token 类型）
    NON_TERMINAL,    // 非终结符
    EPSILON          // 空串 ε
};

// 文法符号（可以是终结符或非终结符）
struct Symbol {
    SymbolType type;                                 // 符号类型
    std::string name;                                // 符号名称（如 "expr", "+", "int"）
    int index;                                       // 符号在符号表中的索引

    Symbol();
    Symbol(SymbolType t, const std::string& n, int idx = -1);

    bool operator==(const Symbol& other) const;
    bool operator<(const Symbol& other) const;       // 用于 std::set

    // 创建终结符（Token 类型）
    static Symbol terminal(const std::string& name, int index);

    // 创建非终结符
    static Symbol nonTerminal(const std::string& name, int index);

    // 创建 ε（空串）
    static Symbol epsilon();
};

// 产生式
struct Production {
    Symbol lhs;                                      // 产生式左部（单个非终结符）
    std::vector<Symbol> rhs;                         // 产生式右部（符号序列）
    int index;                                       // 产生式编号（在文法中唯一）

    Production();
    Production(const Symbol& left, const std::vector<Symbol>& right, int idx);

    // 转为可读字符串（如 "E → E + T"）
    std::string toString() const;
};

// 上下文无关文法
class Grammar {
public:
    Grammar();

    // 添加非终结符
    int addNonTerminal(const std::string& name);

    // 添加终结符
    int addTerminal(const std::string& name);

    // 添加产生式（左部必须已注册为非终结符）
    // 返回产生式编号
    int addProduction(const std::string& lhsName,
                       const std::vector<std::string>& rhsNames);

    // 获取开始符号
    Symbol getStartSymbol() const;

    // 设置开始符号
    void setStartSymbol(const std::string& name);

    // 获取所有产生式中某个非终结符的所有产生式编号
    std::vector<int> getProductionsOf(const Symbol& nonTerminal) const;

    // 获取某个终结符的 FIRST 集
    std::set<Symbol> getFirstSet(const Symbol& symbol) const;

    // 计算所有非终结符的 FIRST 集
    void computeFirstSets();

    // 访问器
    const std::vector<Symbol>& getTerminals() const;
    const std::vector<Symbol>& getNonTerminals() const;
    const std::vector<Production>& getProductions() const;
    int getTerminalCount() const;
    int getNonTerminalCount() const;

    // 初始化类 C 语言的文法（用于构建 LALR 分析表的基础文法）
    void initCLanguageGrammar();

    // 将 TokenType 映射到终结符名称
    static std::string tokenTypeToTerminalName(TokenType type);

private:
    std::vector<Symbol> terminals;                   // 终结符列表
    std::vector<Symbol> nonTerminals;                // 非终结符列表
    std::vector<Production> productions;             // 产生式列表
    int startSymbolIndex;                            // 开始符号的索引

    // 符号名称 → 终结符索引
    std::unordered_map<std::string, int> terminalMap;
    // 符号名称 → 非终结符索引
    std::unordered_map<std::string, int> nonTerminalMap;

    // 非终结符 → 其产生式编号列表
    std::unordered_map<int, std::vector<int>> nonTerminalProductions;

    // FIRST 集缓存 （key = 唯一符号键，避免终结符/非终结符索引碰撞）
    std::unordered_map<int, std::set<Symbol>> firstSets;

    // 计算符号的唯一键：终结符用原生索引，非终结符偏移 termCount
    int symKey(const Symbol& s) const {
        return (s.type == SymbolType::TERMINAL || s.type == SymbolType::EPSILON)
            ? s.index : (static_cast<int>(terminals.size()) + s.index);
    }

};

#endif // GRAMMAR_H

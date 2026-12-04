// symbol_table.h - 符号表定义
// 功能：管理程序中的标识符（变量名、函数名等）及其属性
// 符号表的核心作用：
//   1. 存储标识符的名称、类型、作用域等信息
//   2. 支持作用域嵌套（通过符号表栈实现）
//   3. 支持名称查找（从当前作用域向外层查找）
// 作用域栈（Scope Stack）：
//   每当进入一个新的作用域（如函数体、复合语句块），
//   在栈顶压入一个新的符号表；离开作用域时弹出。
//   查找标识符时从栈顶向栈底搜索，实现"最近嵌套"规则。

#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "../lexer/token.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

// SymbolInfo - 符号表条目，记录一个标识符的所有信息
struct SymbolInfo {
    std::string name;                                // 标识符名称（词素）
    TokenType dataType;                              // 数据类型（int, float, char, void）
    bool isFunction;                                 // 是否为函数
    std::vector<TokenType> paramTypes;               // 函数形参类型列表
    bool isInitialized;                              // 是否已初始化
    int scopeLevel;                                  // 所在作用域层级（0 = 全局）
    int line;                                        // 声明所在行号

    SymbolInfo();
    SymbolInfo(const std::string& n, TokenType type, int ln = 0, int scope = 0);
};

// Scope - 单层作用域（一个符号表）
class Scope {
public:
    Scope(int level);

    // 在当前作用域中插入一个符号,如果已存在同名符号，返回 false
    bool insert(const SymbolInfo& info);

    // 在当前作用域中查找符号（不向外层查找）
    const SymbolInfo* lookup(const std::string& name) const;

    // 检查当前作用域中是否存在某名称
    bool contains(const std::string& name) const;

    // 获取当前作用域层级
    int getLevel() const;

    // 获取作用域中所有符号
    const std::unordered_map<std::string, SymbolInfo>& getAllSymbols() const;

private:
    int level;                                       // 作用域层级
    std::unordered_map<std::string, SymbolInfo> symbols; // 符号映射表
};

// SymbolTable - 符号表管理器（含作用域栈）
class SymbolTable {
public:
    SymbolTable();

    // 进入新作用域（压入新的符号表到栈顶）
    void enterScope();

    // 离开当前作用域（弹出栈顶符号表）
    void exitScope();

    // 在当前作用域中声明一个变量
    // 返回 true 表示成功，false 表示重复声明
    bool declareVariable(const std::string& name, TokenType type, int line);

    // 声明一个函数
    bool declareFunction(const std::string& name, TokenType returnType,
                          const std::vector<TokenType>& paramTypes, int line);

    // 查找标识符（从栈顶向栈底搜索所有作用域）
    const SymbolInfo* lookup(const std::string& name) const;

    // 仅在当前作用域查找
    const SymbolInfo* lookupCurrentScope(const std::string& name) const;

    // 检查标识符是否已声明
    bool isDeclared(const std::string& name) const;

    // 获取当前作用域层级
    int getCurrentScopeLevel() const;

    // 获取所有作用域的符号数
    int getTotalSymbolCount() const;

    // 将符号表内容打印为字符串（调试用）
    std::string toString() const;

private:
    std::vector<std::unique_ptr<Scope>> scopeStack;  // 作用域栈
};

#endif // SYMBOL_TABLE_H

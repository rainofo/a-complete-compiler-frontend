// symbol_table.cpp - 符号表实现
// 作用域管理遵循"最近嵌套规则"（Most Closely Nested Rule）：
//   在多层嵌套的作用域中，内层声明的标识符会隐藏外层的同名标识符，
//   查找时总是返回最内层匹配的声明。

#include "symbol_table.h"
#include <sstream>

// SymbolInfo 实现
SymbolInfo::SymbolInfo()
    : name("")
    , dataType(TokenType::TOKEN_UNKNOWN)
    , isFunction(false)
    , isInitialized(false)
    , scopeLevel(0)
    , line(0)
{
}

// 带参构造函数：用指定的标识符名、数据类型、行号和嵌套深度构造符号信息
SymbolInfo::SymbolInfo(const std::string& n, TokenType type, int ln, int scope)
    : name(n)
    , dataType(type)
    , isFunction(false)
    , isInitialized(false)
    , scopeLevel(scope)
    , line(ln)
{
}

// Scope 实现
Scope::Scope(int level) : level(level) {
}

// 在当前作用域中插入符号（重复声明检查）
bool Scope::insert(const SymbolInfo& info) {
    if (symbols.find(info.name) != symbols.end()) {
        return false;                                // 重复声明
    }
    symbols[info.name] = info;
    return true;
}

// 在当前作用域中查找符号
const SymbolInfo* Scope::lookup(const std::string& name) const {
    auto it = symbols.find(name);
    if (it != symbols.end()) {
        return &it->second;                          // 返回符号信息的地址
    }
    return nullptr;
}

// 获取当前作用域的嵌套层级编号,全局作用域层级为0,每进入一层嵌套+1
int Scope::getLevel() const {
    return level;
}

// 获取当前作用域中所有符号的只读引用
const std::unordered_map<std::string, SymbolInfo>& Scope::getAllSymbols() const {
    return symbols;
}

// SymbolTable 实现
SymbolTable::SymbolTable() {
    // 初始化时创建全局作用域（层级 0）
    scopeStack.push_back(std::make_unique<Scope>(0));
}

// 进入新作用域：层级 +1
void SymbolTable::enterScope() {
    int newLevel = static_cast<int>(scopeStack.size());
    scopeStack.push_back(std::make_unique<Scope>(newLevel));
}

// 离开当前作用域：删除最顶层的作用域
void SymbolTable::exitScope() {
    if (scopeStack.size() > 1) {
        scopeStack.pop_back();
    }
}

// 在当前作用域中声明变量
bool SymbolTable::declareVariable(const std::string& name, TokenType type, int line) {
    int currentLevel = getCurrentScopeLevel();        
    SymbolInfo info(name, type, line, currentLevel);  
    return scopeStack.back()->insert(info);           
}

// 声明函数
bool SymbolTable::declareFunction(const std::string& name,
                                   TokenType returnType,
                                   const std::vector<TokenType>& paramTypes,
                                   int line) {
    int currentLevel = getCurrentScopeLevel();        // 获取当前嵌套层级
    SymbolInfo info(name, returnType, line, currentLevel);
    info.isFunction = true;                           // 标记为函数类型
    info.paramTypes = paramTypes;                     // 记录各参数的数据类型
    return scopeStack.back()->insert(info);           // 插入到当前作用域
}

// 从栈顶向栈底搜索标识符（最近嵌套规则）
const SymbolInfo* SymbolTable::lookup(const std::string& name) const {
    // 从栈顶开始（最内层作用域）向下搜索
    for (int i = static_cast<int>(scopeStack.size()) - 1; i >= 0; i--) {
        const SymbolInfo* found = scopeStack[i]->lookup(name);
        if (found != nullptr) {
            return found;                             // 找到最内层匹配，立即返回
        }
    }
    return nullptr;                                  // 所有作用域均未找到该标识符
}

// 检查标识符是否已声明（从内到外搜索所有作用域）
bool SymbolTable::isDeclared(const std::string& name) const {
    return lookup(name) != nullptr;
}

// 获取当前作用域的嵌套层级
int SymbolTable::getCurrentScopeLevel() const {
    return static_cast<int>(scopeStack.size()) - 1;
}

// 统计所有作用域中的符号总数
int SymbolTable::getTotalSymbolCount() const {
    int total = 0;
    for (const auto& scope : scopeStack) {
        total += static_cast<int>(scope->getAllSymbols().size());
    }
    return total;
}

// 打印所有作用域的符号表
std::string SymbolTable::toString() const {
    std::ostringstream oss;
    // 从栈顶（最内层）向栈底（全局）遍历输出
    for (int i = static_cast<int>(scopeStack.size()) - 1; i >= 0; i--) {
        oss << " Scope " << scopeStack[i]->getLevel() << " ---\n";
        for (const auto& kv : scopeStack[i]->getAllSymbols()) {
            oss << "  " << kv.first << " : "
                << tokenTypeToString(kv.second.dataType);
            if (kv.second.isFunction) {
                oss << " (function)";                 // 函数符号附加标记
            }
            oss << " at line " << kv.second.line << "\n";
        }
    }
    return oss.str();
}

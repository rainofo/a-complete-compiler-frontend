// grammar.cpp - 文法实现
// FIRST 集：First(α) = { a | α ⇒* aβ, a 是终结符 }
//   如果 α ⇒* ε，则 ε 也在 FIRST(α) 中

#include "grammar.h"

// Symbol 实现
Symbol::Symbol() : type(SymbolType::EPSILON), name("ε"), index(-1) {}

Symbol::Symbol(SymbolType t, const std::string& n, int idx) : type(t), name(n), index(idx) {
}

bool Symbol::operator==(const Symbol& other) const {
    return type == other.type && name == other.name && index == other.index;
}

bool Symbol::operator<(const Symbol& other) const {
    if (type != other.type) return type < other.type;
    if (index != other.index) return index < other.index;
    return name < other.name;
}

Symbol Symbol::terminal(const std::string& name, int index) {
    return Symbol(SymbolType::TERMINAL, name, index);
}

Symbol Symbol::nonTerminal(const std::string& name, int index) {
    return Symbol(SymbolType::NON_TERMINAL, name, index);
}

Symbol Symbol::epsilon() {
    return Symbol(SymbolType::EPSILON, "ε", -1);
}

// 产生式实现
Production::Production() : index(-1) {}

Production::Production(const Symbol& left, const std::vector<Symbol>& right, int idx)
    : lhs(left), rhs(right), index(idx) {}

std::string Production::toString() const {
    std::string result = lhs.name + " → ";
    if (rhs.empty()) {
        result += "ε";
    } else {
        for (size_t i = 0; i < rhs.size(); i++) {
            if (i > 0) result += " ";
            result += rhs[i].name;
        }
    }
    return result;
}

// Grammar实现
Grammar::Grammar() : startSymbolIndex(-1) {
}

int Grammar::addNonTerminal(const std::string& name) {
    auto it = nonTerminalMap.find(name);
    if (it != nonTerminalMap.end()) {
        return it->second;                           // 已存在，返回索引
    }
    int idx = static_cast<int>(nonTerminals.size());
    nonTerminals.push_back(Symbol::nonTerminal(name, idx));
    nonTerminalMap[name] = idx;
    return idx;
}

int Grammar::addTerminal(const std::string& name) {
    auto it = terminalMap.find(name);
    if (it != terminalMap.end()) {
        return it->second;
    }
    int idx = static_cast<int>(terminals.size());
    terminals.push_back(Symbol::terminal(name, idx));
    terminalMap[name] = idx;
    return idx;
}

int Grammar::addProduction(const std::string& lhsName, const std::vector<std::string>& rhsNames) {
    // 查找左部非终结符
    auto lhsIt = nonTerminalMap.find(lhsName);
    if (lhsIt == nonTerminalMap.end()) {
        return -1;                                   // 左部未注册
    }

    Symbol lhs = nonTerminals[lhsIt->second];
    std::vector<Symbol> rhs;

    for (const std::string& name : rhsNames) {
        if (name == "ε" || name == "epsilon") {
            rhs.push_back(Symbol::epsilon());
        } else {
            // 先在终结符中查找
            auto termIt = terminalMap.find(name);
            if (termIt != terminalMap.end()) {
                rhs.push_back(terminals[termIt->second]);
            } else {
                // 再在非终结符中查找
                auto nonTermIt = nonTerminalMap.find(name);
                if (nonTermIt != nonTerminalMap.end()) {
                    rhs.push_back(nonTerminals[nonTermIt->second]);
                } else {
                    // 自动注册为终结符
                    int termIdx = addTerminal(name);
                    rhs.push_back(terminals[termIdx]);
                }
            }
        }
    }

    int prodIdx = static_cast<int>(productions.size());
    productions.emplace_back(lhs, rhs, prodIdx);
    nonTerminalProductions[lhs.index].push_back(prodIdx);

    return prodIdx;
}

Symbol Grammar::getStartSymbol() const {
    if (startSymbolIndex >= 0 &&
        startSymbolIndex < static_cast<int>(nonTerminals.size())) {
        return nonTerminals[startSymbolIndex];
    }
    return Symbol::epsilon();
}

void Grammar::setStartSymbol(const std::string& name) {
    auto it = nonTerminalMap.find(name);
    if (it != nonTerminalMap.end()) {
        startSymbolIndex = it->second;
    }
}

std::vector<int> Grammar::getProductionsOf(const Symbol& nonTerminal) const {
    auto it = nonTerminalProductions.find(nonTerminal.index);
    if (it != nonTerminalProductions.end()) {
        return it->second;
    }
    return {};
}

// FIRST 集计算
// 基本规则：
//   1. 若 X 是终结符，则 FIRST(X) = { X }
//   2. 若 X → ε，则 ε ∈ FIRST(X)
//   3. 若 X → Y1Y2...Yk，则 FIRST(Y1)-{ε} ⊆ FIRST(X)
//      若对所有 i < j 都有 ε ∈ FIRST(Yi)，则 FIRST(Yj)-{ε} ⊆ FIRST(X)
//      若对所有 i 都有 ε ∈ FIRST(Yi)，则 ε ∈ FIRST(X)
void Grammar::computeFirstSets() {
    firstSets.clear();

    // 终结符的 FIRST 集就是其自身（使用唯一键）
    for (const auto& t : terminals) {
        firstSets[symKey(t)].insert(t);
    }

    bool changed = true;
    int iteration = 0;

    while (changed && iteration < 100) {
        changed = false;
        iteration++;

        for (const auto& prod : productions) {
            int lhsKey = symKey(prod.lhs);
            std::set<Symbol>& firstLHS = firstSets[lhsKey];

            // 计算产生式右部的 FIRST 集
            bool allCanBeEmpty = true;               // 右部所有符号是否都可推导出 ε

            for (const auto& sym : prod.rhs) {
                if (sym.type == SymbolType::EPSILON) {
                    // ε 的 FIRST 集就是 { ε }
                    if (firstLHS.find(Symbol::epsilon()) == firstLHS.end()) {
                        firstLHS.insert(Symbol::epsilon());
                        changed = true;
                    }
                    allCanBeEmpty = true;
                    break;
                }

                if (sym.type == SymbolType::TERMINAL) {
                    // 终结符的 FIRST 集加入
                    if (firstLHS.find(sym) == firstLHS.end()) {
                        firstLHS.insert(sym);
                        changed = true;
                    }
                    allCanBeEmpty = false;
                    break;
                }

                // 非终结符（使用唯一键）
                const std::set<Symbol>& firstY = firstSets[symKey(sym)];
                for (const auto& s : firstY) {
                    if (s.type != SymbolType::EPSILON) {
                        if (firstLHS.find(s) == firstLHS.end()) {
                            firstLHS.insert(s);
                            changed = true;
                        }
                    }
                }

                // 可以推出ε就跳出循环，不然就继续处理下一个符号
                if (firstY.find(Symbol::epsilon()) == firstY.end()) {
                    allCanBeEmpty = false;
                    break;
                }
            }

            // 如果右部所有符号都能推导出 ε，则 ε ∈ FIRST(LHS)
            if (allCanBeEmpty) {
                if (firstLHS.find(Symbol::epsilon()) == firstLHS.end()) {
                    firstLHS.insert(Symbol::epsilon());
                    changed = true;
                }
            }
        }
    }
}

std::set<Symbol> Grammar::getFirstSet(const Symbol& symbol) const {
    auto it = firstSets.find(symKey(symbol));
    if (it != firstSets.end()) {
        return it->second;
    }
    return {};
}

// 访问器
const std::vector<Symbol>& Grammar::getTerminals() const { return terminals; }
const std::vector<Symbol>& Grammar::getNonTerminals() const { return nonTerminals; }
const std::vector<Production>& Grammar::getProductions() const { return productions; }
int Grammar::getTerminalCount() const { return static_cast<int>(terminals.size()); }
int Grammar::getNonTerminalCount() const { return static_cast<int>(nonTerminals.size()); }

// 初始化类 C 语言的文法
void Grammar::initCLanguageGrammar() {
    // 注册终结符
    addTerminal("IDENTIFIER");  // 变量名、函数名
    addTerminal("LIT_INTEGER"); // 整数常量
    addTerminal("LIT_FLOAT");   // 浮点数常量
    addTerminal("LIT_CHAR");    // 字符常量
    addTerminal("+");
    addTerminal("-");
    addTerminal("*");
    addTerminal("/");
    addTerminal("%");
    addTerminal("=");
    addTerminal("==");
    addTerminal("!=");
    addTerminal("<");
    addTerminal(">");
    addTerminal("<=");
    addTerminal(">=");
    addTerminal("&&");
    addTerminal("||");
    addTerminal("!");
    addTerminal("(");
    addTerminal(")");
    addTerminal("{");
    addTerminal("}");
    addTerminal(";");
    addTerminal(",");
    addTerminal("int");          // 类型关键字视为终结符
    addTerminal("float");
    addTerminal("char");
    addTerminal("void");
    addTerminal("if");
    addTerminal("else");
    addTerminal("while");
    addTerminal("for");
    addTerminal("return");
    addTerminal("break");
    addTerminal("$");            // EOF 标记

    // 注册非终结符
    addNonTerminal("Program");       // 程序
    addNonTerminal("DeclList");      // 声明列表
    addNonTerminal("Decl");          // 声明
    addNonTerminal("VarDecl");       // 变量声明
    addNonTerminal("FuncDecl");      // 函数声明
    addNonTerminal("TypeSpec");      // 类型说明符
    addNonTerminal("ParamList");     // 形参列表
    addNonTerminal("Param");         // 形参
    addNonTerminal("StmtList");      // 语句列表
    addNonTerminal("Stmt");          // 语句
    addNonTerminal("ExprStmt");      // 表达式语句
    addNonTerminal("CompStmt");      // 复合语句（块）
    addNonTerminal("IfStmt");        // if 语句
    addNonTerminal("WhileStmt");     // while 语句
    addNonTerminal("ForStmt");       // for 语句
    addNonTerminal("ReturnStmt");    // return 语句
    addNonTerminal("BreakStmt");     // break 语句
    addNonTerminal("Expr");          // 表达式
    addNonTerminal("AssignExpr");    // 赋值表达式
    addNonTerminal("OrExpr");        // 逻辑或表达式
    addNonTerminal("AndExpr");       // 逻辑与表达式
    addNonTerminal("EqExpr");        // 相等表达式
    addNonTerminal("RelExpr");       // 关系表达式
    addNonTerminal("AddExpr");       // 加减表达式
    addNonTerminal("MulExpr");       // 乘除表达式
    addNonTerminal("UnaryExpr");     // 一元表达式
    addNonTerminal("PostfixExpr");   // 后缀表达式
    addNonTerminal("PrimaryExpr");   // 基本表达式
    addNonTerminal("Args");          // 实参列表

    // 设置开始符号
    setStartSymbol("Program");

    // 产生式定义
    // 程序 → 语句列表（声明也通过 Stmt → Decl 路径包含进来）
    addProduction("Program", {"StmtList"});

    // 声明列表 → 声明 声明列表 | ε
    addProduction("DeclList", {"Decl", "DeclList"});
    addProduction("DeclList", {});                   // ε

    // 声明 → 变量声明 | 函数声明
    addProduction("Decl", {"VarDecl"});
    addProduction("Decl", {"FuncDecl"});

    // 类型说明符 → int | float | char | void
    addProduction("TypeSpec", {"int"});
    addProduction("TypeSpec", {"float"});
    addProduction("TypeSpec", {"char"});
    addProduction("TypeSpec", {"void"});

    // 变量声明 → 类型说明符 IDENTIFIER ;
    addProduction("VarDecl", {"TypeSpec", "IDENTIFIER", ";"});

    // 函数声明 → 类型说明符 IDENTIFIER ( 形参列表 ) 复合语句
    addProduction("FuncDecl", {"TypeSpec", "IDENTIFIER", "(", "ParamList", ")", "CompStmt"});

    // 形参列表 → 形参 , 形参列表 | 形参 | ε
    addProduction("ParamList", {"Param", ",", "ParamList"});
    addProduction("ParamList", {"Param"});
    addProduction("ParamList", {});

    // 形参 → 类型说明符 IDENTIFIER
    addProduction("Param", {"TypeSpec", "IDENTIFIER"});

    // 语句 → 声明 | 表达式语句 | 复合语句 | if语句 | while语句 | for语句 | return语句 | break语句
    addProduction("Stmt", {"Decl"});
    addProduction("Stmt", {"ExprStmt"});
    addProduction("Stmt", {"CompStmt"});
    addProduction("Stmt", {"IfStmt"});
    addProduction("Stmt", {"WhileStmt"});
    addProduction("Stmt", {"ForStmt"});
    addProduction("Stmt", {"ReturnStmt"});
    addProduction("Stmt", {"BreakStmt"});

    // 语句列表 → 语句 语句列表 | ε
    addProduction("StmtList", {"Stmt", "StmtList"});
    addProduction("StmtList", {});

    // 表达式语句 → 表达式 ; | ;
    addProduction("ExprStmt", {"Expr", ";"});
    addProduction("ExprStmt", {";"});

    // 复合语句 → { 语句列表 }
    addProduction("CompStmt", {"{", "StmtList", "}"});

    // if 语句 → if ( 表达式 ) 语句 | if ( 表达式 ) 语句 else 语句
    addProduction("IfStmt", {"if", "(", "Expr", ")", "Stmt"});
    addProduction("IfStmt", {"if", "(", "Expr", ")", "Stmt", "else", "Stmt"});

    // while 语句
    addProduction("WhileStmt", {"while", "(", "Expr", ")", "Stmt"});

    // for 语句 → for ( 表达式 ; 表达式 ; 表达式 ) 语句
    addProduction("ForStmt", {"for", "(", "Expr", ";", "Expr", ";", "Expr", ")", "Stmt"});

    // return 语句
    addProduction("ReturnStmt", {"return", "Expr", ";"});
    addProduction("ReturnStmt", {"return", ";"});

    // break 语句
    addProduction("BreakStmt", {"break", ";"});

    // 表达式 → 赋值表达式
    addProduction("Expr", {"AssignExpr"});

    // 赋值表达式 → IDENTIFIER = 赋值表达式 | 逻辑或表达式
    addProduction("AssignExpr", {"IDENTIFIER", "=", "AssignExpr"});
    addProduction("AssignExpr", {"OrExpr"});

    // 逻辑或表达式 → 逻辑或表达式 || 逻辑与表达式 | 逻辑与表达式
    addProduction("OrExpr", {"OrExpr", "||", "AndExpr"});
    addProduction("OrExpr", {"AndExpr"});

    // 逻辑与表达式
    addProduction("AndExpr", {"AndExpr", "&&", "EqExpr"});
    addProduction("AndExpr", {"EqExpr"});

    // 相等表达式
    addProduction("EqExpr", {"EqExpr", "==", "RelExpr"});
    addProduction("EqExpr", {"EqExpr", "!=", "RelExpr"});
    addProduction("EqExpr", {"RelExpr"});

    // 关系表达式
    addProduction("RelExpr", {"RelExpr", "<", "AddExpr"});
    addProduction("RelExpr", {"RelExpr", ">", "AddExpr"});
    addProduction("RelExpr", {"RelExpr", "<=", "AddExpr"});
    addProduction("RelExpr", {"RelExpr", ">=", "AddExpr"});
    addProduction("RelExpr", {"AddExpr"});

    // 加减表达式
    addProduction("AddExpr", {"AddExpr", "+", "MulExpr"});
    addProduction("AddExpr", {"AddExpr", "-", "MulExpr"});
    addProduction("AddExpr", {"MulExpr"});

    // 乘除表达式
    addProduction("MulExpr", {"MulExpr", "*", "UnaryExpr"});
    addProduction("MulExpr", {"MulExpr", "/", "UnaryExpr"});
    addProduction("MulExpr", {"MulExpr", "%", "UnaryExpr"});
    addProduction("MulExpr", {"UnaryExpr"});

    // 一元表达式
    addProduction("UnaryExpr", {"-", "UnaryExpr"});
    addProduction("UnaryExpr", {"!", "UnaryExpr"});
    addProduction("UnaryExpr", {"PostfixExpr"});

    // 后缀表达式 → 基本表达式 | IDENTIFIER ( 实参 )
    addProduction("PostfixExpr", {"PrimaryExpr"});
    addProduction("PostfixExpr", {"IDENTIFIER", "(", "Args", ")"});

    // 基本表达式 → IDENTIFIER | LIT_INTEGER | LIT_FLOAT | LIT_CHAR | ( 表达式 )
    addProduction("PrimaryExpr", {"IDENTIFIER"});
    addProduction("PrimaryExpr", {"LIT_INTEGER"});
    addProduction("PrimaryExpr", {"LIT_FLOAT"});
    addProduction("PrimaryExpr", {"LIT_CHAR"});
    addProduction("PrimaryExpr", {"(", "Expr", ")"});

    // 实参列表 → 赋值表达式 , 实参列表 | 赋值表达式 | ε
    addProduction("Args", {"AssignExpr", ",", "Args"});
    addProduction("Args", {"AssignExpr"});
    addProduction("Args", {});

    // 计算 FIRST 集
    computeFirstSets();
}

// 将 TokenType 映射到文法中的终结符名称
std::string Grammar::tokenTypeToTerminalName(TokenType type) {
    switch (type) {
        case TokenType::IDENTIFIER:   return "IDENTIFIER";
        case TokenType::LIT_INTEGER:  return "LIT_INTEGER";
        case TokenType::LIT_FLOAT:    return "LIT_FLOAT";
        case TokenType::LIT_CHAR:     return "LIT_CHAR";
        case TokenType::OP_PLUS:      return "+";
        case TokenType::OP_MINUS:     return "-";
        case TokenType::OP_MULTIPLY:  return "*";
        case TokenType::OP_DIVIDE:    return "/";
        case TokenType::OP_MODULO:    return "%";
        case TokenType::OP_ASSIGN:    return "=";
        case TokenType::OP_EQ:        return "==";
        case TokenType::OP_NEQ:       return "!=";
        case TokenType::OP_LT:        return "<";
        case TokenType::OP_GT:        return ">";
        case TokenType::OP_LE:        return "<=";
        case TokenType::OP_GE:        return ">=";
        case TokenType::OP_AND:       return "&&";
        case TokenType::OP_OR:        return "||";
        case TokenType::OP_NOT:       return "!";
        case TokenType::DELIM_LPAREN:    return "(";
        case TokenType::DELIM_RPAREN:    return ")";
        case TokenType::DELIM_LBRACE:    return "{";
        case TokenType::DELIM_RBRACE:    return "}";
        case TokenType::DELIM_SEMICOLON: return ";";
        case TokenType::DELIM_COMMA:     return ",";
        case TokenType::KW_INT:       return "int";
        case TokenType::KW_FLOAT:     return "float";
        case TokenType::KW_CHAR:      return "char";
        case TokenType::KW_VOID:      return "void";
        case TokenType::KW_IF:        return "if";
        case TokenType::KW_ELSE:      return "else";
        case TokenType::KW_WHILE:     return "while";
        case TokenType::KW_FOR:       return "for";
        case TokenType::KW_RETURN:    return "return";
        case TokenType::KW_BREAK:     return "break";
        case TokenType::TOKEN_EOF:    return "$";
        default:                      return "UNKNOWN";
    }
}

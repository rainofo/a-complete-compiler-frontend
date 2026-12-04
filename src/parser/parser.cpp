// parser.cpp - LALR(1) 语法分析器实现
// 驱动算法（LALR(1) 分析的表驱动实现）：
//   使用两张表：Action 表（动作表）和 Goto 表（转移表）
//   维护一个状态栈，根据栈顶状态和当前输入符号查表决定下一步动作：
//     SHIFT  n: 状态 n 入栈，读取下一个输入符号
//     REDUCE p: 按产生式 p 规约，弹出 |β| 个状态，压入 Goto[新栈顶][A]
//     ACCEPT:   分析成功，输入串是文法的一个句子
//     ERROR:    语法错误，报告并尝试恢复

#include "parser.h"
#include <sstream>
#include <algorithm>

// ParseResult 实现
ParseResult::ParseResult() : success(false), astRoot(nullptr) {
}

// Parser 实现
Parser::Parser() {
}

// 初始化分析器
void Parser::initialize() {
    // 初始化类 C 语言文法
    grammar.initCLanguageGrammar();

    // 构建符号映射表
    buildSymbolMaps();

    // 构建 AST 规则表（产生式索引 → AST 构建规则）
    buildASTRules();

    // 构建 LALR(1) 分析表
    table.build(grammar);

    // 清除步骤记录
    steps.clear();
}

// 构建 TokenType 到 终结符索引的映射
void Parser::buildSymbolMaps() {
    tokenTypeToTerminalMap.clear();
    nonTerminalNameToIndex.clear();

    // TokenType → 终结符名称 → 终结符索引
    const auto& terminals = grammar.getTerminals();
    for (size_t i = 0; i < terminals.size(); i++) {
        const std::string& termName = terminals[i].name;
        // 尝试匹配 TokenType
        for (int tt = 0; tt < static_cast<int>(TokenType::TOKEN_ERROR); tt++) {
            TokenType type = static_cast<TokenType>(tt);
            if (Grammar::tokenTypeToTerminalName(type) == termName) {
                tokenTypeToTerminalMap[type] = static_cast<int>(i);
                break;
            }
        }
    }

    // 非终结符名称 → 索引
    const auto& nonTerminals = grammar.getNonTerminals();
    for (size_t i = 0; i < nonTerminals.size(); i++) {
        nonTerminalNameToIndex[nonTerminals[i].name] = static_cast<int>(i);
    }
}

// parse - LALR(1) 分析的驱动算法
ParseResult Parser::parse(const std::vector<Token>& tokens) {
    ParseResult result;
    steps.clear();

    if (table.getStateCount() == 0) {
        result.errors.push_back("LALR table not initialized");
        return result;
    }

    // 初始化
    // 语法分析栈（状态 + AST节点），初始状态 0
    std::vector<StackElement> parseStack;
    parseStack.push_back({0, nullptr});

    // 输入指针
    int tokenIndex = 0;

    // 主循环
    bool finished = false;
    const int MAX_STEPS = 100000;                    // 防止无限循环的保护上限
    const int MAX_ERRORS = 200;                      // 最多报告的错误数
    int errorRecoveryCount = 0;                      // 错误恢复次数（限流）
    const int MAX_RECOVERIES = 50;                   // 最多恢复次数
    std::string lastErrorMsg;                        // 用于错误去重
    int lastErrorLine = -1;

    for (int stepCount = 0; stepCount < MAX_STEPS && !finished; stepCount++) {
        (void)stepCount;
        // 获取栈顶状态
        int topState = parseStack.back().state;

        // 获取当前输入符号
        Token currentToken;
        if (tokenIndex < static_cast<int>(tokens.size())) {
            currentToken = tokens[tokenIndex];
        } else {
            currentToken = Token(TokenType::TOKEN_EOF, "$", 0, 0);
        }

        // 将 TokenType 映射到终结符索引
        auto termIt = tokenTypeToTerminalMap.find(currentToken.type);
        int termIdx = -1;
        if (termIt != tokenTypeToTerminalMap.end()) {
            termIdx = termIt->second;
        }

        // 如果映射失败，报告错误并进入恐慌模式恢复
        if (termIdx < 0) {
            // 如果连 EOF 都无法映射，说明语法表本身有问题
            auto eofIt = tokenTypeToTerminalMap.find(TokenType::TOKEN_EOF);
            if (eofIt == tokenTypeToTerminalMap.end()) {
                result.errors.push_back(
                    "Fatal: EOF terminal not found in grammar mapping");
                finished = true;
                break;
            }

            // 报告无法映射的词法单元
            if (static_cast<int>(result.errors.size()) < MAX_ERRORS) {
                result.errors.push_back(
                    "Cannot map token to terminal: " +
                    std::string(tokenTypeToString(currentToken.type)) +
                    " (" + currentToken.lexeme + ")" +
                    " at line " + std::to_string(currentToken.line));
            }

            // 错误恢复：跳过当前词法单元并重试
            if (errorRecoveryCount >= MAX_RECOVERIES) {
                result.errors.push_back("Too many errors, stopping analysis");
                finished = true;
                break;
            }
            errorRecoveryCount++;
            tokenIndex++;
            continue;
        }

        // 查 Action 表
        Action action = table.getAction(topState, termIdx);

        // 记录分析步骤
        StepRecord record;
        record.state = topState;
        record.action = action.toString();
        record.stackSnapshot = "[" + std::to_string(topState) + "]";
        steps.push_back(record);

        switch (action.type) {
            // SHIFT（移进）
            case ActionType::SHIFT: {
                // 为所有 Token 创建位置占位节点（确保规约时能找到行列号）
                std::shared_ptr<ASTNode> leafNode = nullptr;
                if (currentToken.type == TokenType::IDENTIFIER ||
                    currentToken.type == TokenType::LIT_INTEGER ||
                    currentToken.type == TokenType::LIT_FLOAT ||
                    currentToken.type == TokenType::LIT_CHAR) {
                    ASTNodeType astType;
                    switch (currentToken.type) {
                        case TokenType::IDENTIFIER:  astType = ASTNodeType::ID_EXPR; break;
                        case TokenType::LIT_INTEGER: astType = ASTNodeType::INT_LITERAL; break;
                        case TokenType::LIT_FLOAT:   astType = ASTNodeType::FLOAT_LITERAL; break;
                        case TokenType::LIT_CHAR:    astType = ASTNodeType::CHAR_LITERAL; break;
                        default: astType = ASTNodeType::ID_EXPR; break;
                    }
                    leafNode = std::make_shared<ASTNode>(
                        astType, currentToken.lexeme,
                        currentToken.line, currentToken.column);
                } else if (currentToken.type != TokenType::TOKEN_EOF) {
                    // 关键字、运算符、分隔符等：创建位置占位节点
                    leafNode = std::make_shared<ASTNode>(
                        ASTNodeType::COMPOUND_STMT, "",
                        currentToken.line, currentToken.column);
                }

                // 目标状态入栈
                parseStack.push_back({action.value, leafNode});

                // 消费输入符号
                tokenIndex++;
                break;
            }

            // REDUCE（规约）
            case ActionType::REDUCE: {
                const Production& prod = grammar.getProductions()[action.value];

                // 从栈中弹出 |rhs| 个元素
                int popCount = static_cast<int>(prod.rhs.size());

                // 如果右部为空（ε-产生式），不弹出
                if (popCount == 0 && prod.rhs.empty()) {
                    popCount = 0;
                } else if (popCount == 1 && prod.rhs[0].type == SymbolType::EPSILON) {
                    popCount = 0;
                }

                // 收集弹出的节点（顺序为它们在 rhs 中的顺序）
                std::vector<std::shared_ptr<ASTNode>> rhsNodes;
                if (popCount > 0) {
                    // 弹出并保存节点
                    for (int i = 0; i < popCount; i++) {
                        if (!parseStack.empty()) {
                            StackElement popped = parseStack.back();
                            parseStack.pop_back();
                            rhsNodes.push_back(popped.node);
                        }
                    }
                    // 反转以恢复正确的产生式顺序
                    std::reverse(rhsNodes.begin(), rhsNodes.end());
                }

                // 构建规约后的 AST 节点
                std::shared_ptr<ASTNode> reducedNode = buildASTNode(prod, rhsNodes, currentToken);

                // 查 Goto 表获取新状态
                int newTopState = parseStack.back().state;
                int lhsIdx = nonTerminalNameToIndex[prod.lhs.name];
                int gotoState = table.getGoto(newTopState, lhsIdx);

                if (gotoState < 0) {
                    result.errors.push_back("Goto 表条目缺失: state " +
                        std::to_string(newTopState) + ", NT " + prod.lhs.name);
                    finished = true;
                    break;
                }

                // 新状态入栈
                parseStack.push_back({gotoState, reducedNode});

                break;
            }

            // ACCEPT（接受）
            case ActionType::ACCEPT: {
                result.success = true;
                // 从栈中获取已规约完成的 AST,将其子节点包装到 Program 根节点中
                auto progNode = std::make_shared<ASTNode>(ASTNodeType::PROGRAM);
                for (int si = 1; si < static_cast<int>(parseStack.size()); si++) {
                    if (parseStack[si].node) {
                        for (auto& child : parseStack[si].node->children) {
                            progNode->addChild(child);
                        }
                    }
                }
                // 如果没找到任何子节点，尝试用栈顶的节点
                if (progNode->childCount() == 0 &&
                    parseStack.size() >= 2 && parseStack.back().node) {
                    auto& topNode = parseStack.back().node;
                    if (topNode->nodeType == ASTNodeType::PROGRAM) {
                        progNode = topNode;
                    } else {
                        for (auto& child : topNode->children) {
                            progNode->addChild(child);
                        }
                    }
                }
                result.astRoot = progNode;
                finished = true;
                break;
            }

            // ERROR（语法错误）
            case ActionType::ERROR:
            default: {
                // 生成错误信息
                std::ostringstream errMsg;
                errMsg << "Syntax error at line " << currentToken.line
                       << " col " << currentToken.column
                       << ": unexpected token '" << currentToken.lexeme
                       << "' (" << tokenTypeToString(currentToken.type) << ")";

                std::string msg = errMsg.str();
                // 去重：连续相同行列号的错误只报告一次
                if (lastErrorLine != currentToken.line || msg != lastErrorMsg) {
                    if (static_cast<int>(result.errors.size()) < MAX_ERRORS) {
                        result.errors.push_back(msg);
                    } else if (static_cast<int>(result.errors.size()) == MAX_ERRORS) {
                        result.errors.push_back("... (too many errors, truncated)");
                    }
                    lastErrorMsg = msg;
                    lastErrorLine = currentToken.line;
                }

                // 错误恢复次数限流
                if (errorRecoveryCount >= MAX_RECOVERIES) {
                    result.errors.push_back("Too many errors, stopping analysis");
                    finished = true;
                    break;
                }
                errorRecoveryCount++;

                // 尝试错误恢复
                bool recovered = attemptErrorRecovery(parseStack, tokenIndex, tokens);

                if (!recovered) {
                    finished = true;
                }
                break;
            }
        }
    }

    // 如果没有显式接受但也没有错误，检查是否还能接受
    if (!finished && result.errors.empty()) {
        result.errors.push_back("Analysis did not complete");
    }

    return result;
}

// buildASTNode - 根据产生式规约构建 AST 节点（数据驱动）
// 不再逐个匹配产生式，而是根据 buildASTRules() 预置的规则表自动构建
std::shared_ptr<ASTNode> Parser::buildASTNode(
    const Production& prod,
    std::vector<std::shared_ptr<ASTNode>>& rhsNodes,
    const Token& ) {

    // 提取第一个有效行列号
    auto getLoc = [&]() -> std::pair<int,int> {
        for (auto& n : rhsNodes) {
            if (n && (n->line > 0 || n->column > 0)) return {n->line, n->column};
        }
        return {0, 0};
    };
    auto loc = getLoc();

    const ASTRule& rule = astRules[prod.index];

    // Pass-through：直接返回某个子节点
    if (rule.isPassThrough) {
        int slot = rule.childSlots.empty() ? 0 : rule.childSlots[0];
        if (slot < static_cast<int>(rhsNodes.size()) && rhsNodes[slot])
            return rhsNodes[slot];
        return std::make_shared<ASTNode>(ASTNodeType::ID_EXPR, "", loc.first, loc.second);
    }

    // 确定节点值
    std::string val = rule.staticValue;
    if (rule.valueSlot >= 0) {
        if (rule.valueFromProdRhs && rule.valueSlot < static_cast<int>(prod.rhs.size()))
            val = prod.rhs[rule.valueSlot].name;
        else if (rule.valueSlot < static_cast<int>(rhsNodes.size()) && rhsNodes[rule.valueSlot])
            val = rhsNodes[rule.valueSlot]->value;
    }

    auto node = std::make_shared<ASTNode>(rule.nodeType, val, loc.first, loc.second);

    // 添加直接子节点
    for (int slot : rule.childSlots) {
        if (slot < static_cast<int>(rhsNodes.size()) && rhsNodes[slot])
            node->addChild(rhsNodes[slot]);
    }

    // 展开嵌套子节点（列表类节点）
    for (int slot : rule.flattenSlots) {
        if (slot < static_cast<int>(rhsNodes.size()) && rhsNodes[slot]) {
            for (auto& child : rhsNodes[slot]->children)
                node->addChild(child);
        }
    }

    return node;
}

// buildASTRules - 初始化所有 71 条产生式的 AST 构建规则
void Parser::buildASTRules() {
    astRules.resize(70);

    // 程序级
    astRules[0] = {ASTNodeType::PROGRAM, "", {}, {0}};                              

    // 声明列表 / 语句列表
    astRules[1]  = {ASTNodeType::COMPOUND_STMT, "DeclList",  {0}, {1}};             
    astRules[2]  = {ASTNodeType::COMPOUND_STMT, "DeclList"};                        
    astRules[23] = {ASTNodeType::COMPOUND_STMT, "StmtList", {0}, {1}};              
    astRules[24] = {ASTNodeType::COMPOUND_STMT, "StmtList"};                        

    // 声明（透传）
    astRules[3] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             
    astRules[4] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             

    // 类型说明符（值取自 prod.rhs[0].name）
    astRules[5] = {ASTNodeType::TYPE_SPEC, "", {}, {}, 0, true};                    
    astRules[6] = {ASTNodeType::TYPE_SPEC, "", {}, {}, 0, true};                    
    astRules[7] = {ASTNodeType::TYPE_SPEC, "", {}, {}, 0, true};                    
    astRules[8] = {ASTNodeType::TYPE_SPEC, "", {}, {}, 0, true};                    

    // 变量声明
    astRules[9] = {ASTNodeType::VAR_DECL, "", {0}, {}, 1};                          

    // 函数声明
    astRules[10] = {ASTNodeType::FUNC_DECL, "", {0, 3, 5}, {}, 1};                  

    // 形参
    astRules[11] = {ASTNodeType::COMPOUND_STMT, "ParamList", {0}, {2}};             
    astRules[12] = {ASTNodeType::COMPOUND_STMT, "ParamList", {0}};                  
    astRules[13] = {ASTNodeType::COMPOUND_STMT, "ParamList"};                      
    astRules[14] = {ASTNodeType::PARAM_DECL, "", {0}, {}, 1};                       

    // 语句（全部透传）
    astRules[15] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[16] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[17] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[18] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[19] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};           
    astRules[20] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[21] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[22] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            

    // 表达式语句
    astRules[25] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[26] = {ASTNodeType::EXPR_STMT};                                         

    // 复合语句
    astRules[27] = {ASTNodeType::COMPOUND_STMT, "", {}, {1}};                        

    // 控制流语句
    astRules[28] = {ASTNodeType::IF_STMT,    "", {2, 4}};                            
    astRules[29] = {ASTNodeType::IF_STMT,    "", {2, 4, 6}};                         
    astRules[30] = {ASTNodeType::WHILE_STMT, "", {2, 4}};                            
    astRules[31] = {ASTNodeType::FOR_STMT,   "", {2, 4, 6, 8}};                      

    // return / break
    astRules[32] = {ASTNodeType::RETURN_STMT, "", {1}};                              
    astRules[33] = {ASTNodeType::RETURN_STMT};                                       
    astRules[34] = {ASTNodeType::BREAK_STMT};                                        

    // 表达式
    astRules[35] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             

    // 赋值表达式
    astRules[36] = {ASTNodeType::ASSIGN_EXPR, "=", {0, 2}};                          
    astRules[37] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             

    // 二元表达式（运算符名取自 prod.rhs[1].name）
    astRules[38] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[39] = {ASTNodeType::ID_EXPR,     "", {0}, {}, -1, false, true};         
    astRules[40] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[41] = {ASTNodeType::ID_EXPR,     "", {0}, {}, -1, false, true};         
    astRules[42] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[43] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[44] = {ASTNodeType::ID_EXPR,     "", {0}, {}, -1, false, true};         
    astRules[45] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[46] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[47] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[48] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[49] = {ASTNodeType::ID_EXPR,     "", {0}, {}, -1, false, true};         
    astRules[50] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[51] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[52] = {ASTNodeType::ID_EXPR,     "", {0}, {}, -1, false, true};         
    astRules[53] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[54] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[55] = {ASTNodeType::BINARY_EXPR, "", {0, 2}, {}, 1, true};              
    astRules[56] = {ASTNodeType::ID_EXPR,     "", {0}, {}, -1, false, true};         

    // 一元表达式
    astRules[57] = {ASTNodeType::UNARY_EXPR, "", {1}, {}, 0, true};                  
    astRules[58] = {ASTNodeType::UNARY_EXPR, "", {1}, {}, 0, true};                
    astRules[59] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             

    // 后缀表达式
    astRules[60] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[61] = {ASTNodeType::FUNC_CALL, "", {}, {2}, 0};                        

    // 基本表达式
    astRules[62] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             
    astRules[63] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             
    astRules[64] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};            
    astRules[65] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             
    astRules[66] = {ASTNodeType::ID_EXPR, "", {0}, {}, -1, false, true};             
    astRules[67] = {ASTNodeType::ID_EXPR, "", {1}, {}, -1, false, true};             

    // 实参列表
    astRules[67] = {ASTNodeType::COMPOUND_STMT, "Args", {0}, {2}};
    astRules[68] = {ASTNodeType::COMPOUND_STMT, "Args", {0}};
    astRules[69] = {ASTNodeType::COMPOUND_STMT, "Args"};
}

// attemptErrorRecovery - 错误恢复（应急模式）
//   1. 从栈中弹出状态直到栈顶状态能对某个同步符号做出非 ERROR 动作
//   2. 跳过输入直到找到同步符号，并消费它
//   3. 限流：最多恢复 100 次，超过则终止分析
bool Parser::attemptErrorRecovery(
    std::vector<StackElement>& parseStack,
    int& tokenIndex, const std::vector<Token>& tokens) {

    // 同步符号集合（语句/块的结束符 + 语句起始关键字）
    const std::set<TokenType> syncTokens = {
        TokenType::DELIM_SEMICOLON,
        TokenType::DELIM_RBRACE,
        TokenType::DELIM_RPAREN,
        TokenType::KW_IF,
        TokenType::KW_WHILE,
        TokenType::KW_FOR,
        TokenType::KW_RETURN,
        TokenType::KW_INT,
        TokenType::KW_FLOAT,
        TokenType::KW_CHAR,
        TokenType::KW_VOID,
        TokenType::TOKEN_EOF
    };

    // 步骤 1：跳到下一个同步符号并消费它
    while (tokenIndex < static_cast<int>(tokens.size())) {
        TokenType currentType = tokens[tokenIndex].type;
        if (syncTokens.find(currentType) != syncTokens.end()) {
            tokenIndex++;  // 消费这个同步符号
            break;
        }
        tokenIndex++;
    }

    // 步骤 2：从栈中弹状态，直到栈顶能对当前输入符号做出非 ERROR 动作，
    //         或者栈只剩初始状态
    while (parseStack.size() > 1) {
        // 如果已经到达 EOF，保留初始状态即可
        if (tokenIndex >= static_cast<int>(tokens.size())) break;

        int topState = parseStack.back().state;
        TokenType nextType = tokens[tokenIndex].type;
        auto termIt = tokenTypeToTerminalMap.find(nextType);
        if (termIt != tokenTypeToTerminalMap.end()) {
            Action action = table.getAction(topState, termIt->second);
            if (action.type != ActionType::ERROR) {
                break;  // 栈顶状态可以处理当前 token，停止弹出
            }
        }
        parseStack.pop_back();
    }

    return (tokenIndex < static_cast<int>(tokens.size()));
}

// 访问器
const LALRTable& Parser::getTable() const {
    return table;
}

const std::vector<Parser::StepRecord>& Parser::getSteps() const {
    return steps;
}

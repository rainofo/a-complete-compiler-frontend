// semantic_analyzer.cpp - 语义分析器实现
//
// 语义分析采用两遍遍历策略（Two-Pass）：
//   Pass 1（声明收集）：遍历 AST，收集所有变量和函数声明到符号表
//   Pass 2（类型检查）：遍历 AST，对每个表达式进行类型检查和兼容性验证
//
// 这样做的原因是某些语言允许"先使用后声明"（如类成员函数），
// 而对于类 C 语言，要求"先声明后使用"，两遍遍历可以正确处理。

#include "semantic_analyzer.h"
#include <algorithm>

// 构造函数：初始化循环深度计数器为 0
SemanticAnalyzer::SemanticAnalyzer() : inLoopDepth(0) {
}

// 语义分析主入口，返回收集到的所有语义错误列表
std::vector<SemanticError> SemanticAnalyzer::analyze(
    std::shared_ptr<ASTNode> astRoot) {

    // 初始化
    errors.clear();
    symTable = SymbolTable();                        // 重置符号表
    inLoopDepth = 0;                                // 重置循环深度
    currentFuncName.clear();                        // 重置当前函数名

    // 空 AST 防护：传入空指针时记录错误并返回
    if (!astRoot) {
        addError(0, 0, "AST root is null");
        return errors;
    }

    // Pass 1: 收集所有声明——遍历 AST 将变量和函数声明注册到符号表
    collectDeclarations(astRoot);

    // Pass 2: 类型检查——再次遍历 AST 对每个表达式进行类型推导和兼容性验证
    typeCheck(astRoot);

    return errors;
}

// 第一遍遍历：收集声明
void SemanticAnalyzer::collectDeclarations(std::shared_ptr<ASTNode> node) {
    if (!node) return;

    switch (node->nodeType) {
        case ASTNodeType::VAR_DECL: {
            // 变量声明：收集到符号表
            std::string varName = node->value;
            TokenType varType = TokenType::TOKEN_UNKNOWN;

            // 从子节点获取类型信息——VAR_DECL 的第一个子节点是 TYPE_SPEC
            if (node->childCount() >= 1) {
                auto typeNode = node->getChild(0);
                if (typeNode && typeNode->nodeType == ASTNodeType::TYPE_SPEC) {
                    // 根据 TypeSpec 的值判断类型——将字符串类型名映射为 TokenType 枚举
                    if (typeNode->value == "int") varType = TokenType::KW_INT;
                    else if (typeNode->value == "float") varType = TokenType::KW_FLOAT;
                    else if (typeNode->value == "char") varType = TokenType::KW_CHAR;
                    else if (typeNode->value == "void") varType = TokenType::KW_VOID;
                }
            }

            // 尝试将变量声明加入符号表，若已存在同名变量则报告重复声明错误
            if (!symTable.declareVariable(varName, varType, node->line)) {
                addError(node->line, node->column, "Variable '" + varName + "' redeclared");
            }
            break;
        }

        case ASTNodeType::FUNC_DECL: {
            // 函数声明：收集函数名、返回类型、形参类型
            std::string funcName = node->value;
            TokenType returnType = TokenType::TOKEN_UNKNOWN;
            std::vector<TokenType> paramTypes;

            // 第一个子节点是返回类型——FUNC_DECL 子节点顺序: [0]=返回类型, [1]=形参列表, [2]=函数体
            if (node->childCount() >= 1) {
                auto typeNode = node->getChild(0);
                if (typeNode && typeNode->nodeType == ASTNodeType::TYPE_SPEC) {
                    // 将类型的字符串表示转换为对应的 TokenType 枚举值
                    if (typeNode->value == "int") returnType = TokenType::KW_INT;
                    else if (typeNode->value == "float") returnType = TokenType::KW_FLOAT;
                    else if (typeNode->value == "char") returnType = TokenType::KW_CHAR;
                    else if (typeNode->value == "void") returnType = TokenType::KW_VOID;
                }
            }

            // 先收集形参类型，函数声明要用到形参类型列表
            if (node->childCount() >= 2) {
                auto paramListNode = node->getChild(1);
                if (paramListNode) {
                    // 遍历形参列表中的每个 PARAM_DECL 节点，提取类型
                    for (int i = 0; i < paramListNode->childCount(); i++) {
                        auto param = paramListNode->getChild(i);
                        if (param && param->nodeType == ASTNodeType::PARAM_DECL) {
                            TokenType pType = TokenType::TOKEN_UNKNOWN;
                            // PARAM_DECL 的第一个子节点是类型说明（TYPE_SPEC）
                            if (param->childCount() >= 1) {
                                auto pt = param->getChild(0);
                                if (pt && pt->nodeType == ASTNodeType::TYPE_SPEC) {
                                    if (pt->value == "int") pType = TokenType::KW_INT;
                                    else if (pt->value == "float") pType = TokenType::KW_FLOAT;
                                    else if (pt->value == "char") pType = TokenType::KW_CHAR;
                                }
                            }
                            paramTypes.push_back(pType);
                        }
                    }
                }
            }

            // 先在当前作用域声明函数
            if (!symTable.declareFunction(funcName, returnType, paramTypes, node->line)) {
                addError(node->line, node->column, "Function '" + funcName + "' redefined");
            }

            // 再进入新作用域声明形参和处理函数体
            symTable.enterScope();

            // 在新作用域中声明形参（函数体内可见）
            if (node->childCount() >= 2) {
                auto paramListNode = node->getChild(1);
                if (paramListNode) {
                    for (int i = 0; i < paramListNode->childCount(); i++) {
                        auto param = paramListNode->getChild(i);
                        if (param && param->nodeType == ASTNodeType::PARAM_DECL) {
                            // 使用预先收集的形参类型数组，边界安全：确保索引不越界
                            TokenType pType = paramTypes.size() > static_cast<size_t>(i)
                                ? paramTypes[i] : TokenType::TOKEN_UNKNOWN;
                            symTable.declareVariable(param->value, pType, param->line);
                        }
                    }
                }
            }

            // 递归处理函数体中的声明，函数体内可能包含变量声明、嵌套复合语句等
            if (node->childCount() >= 3) {
                auto body = node->getChild(2);
                if (body) {
                    collectDeclarations(body);
                }
            }

            // 离开函数作用域
            symTable.exitScope();
            break;
        }

        case ASTNodeType::COMPOUND_STMT: {
            // 进入块作用域——复合语句（如 { ... }）创建新的名字空间
            symTable.enterScope();
            for (int i = 0; i < node->childCount(); i++) {
                collectDeclarations(node->getChild(i));
            }
            // 离开块作用域——块内声明的局部变量在此处被销毁
            symTable.exitScope();
            break;
        }

        default:
            // 其他节点直接递归遍历子节点
            for (int i = 0; i < node->childCount(); i++) {
                collectDeclarations(node->getChild(i));
            }
            break;
    }
}

// 第二遍遍历：类型检查
void SemanticAnalyzer::typeCheck(std::shared_ptr<ASTNode> node) {
    if (!node) return;

    switch (node->nodeType) {
        case ASTNodeType::ID_EXPR: {
            // 标识符使用：检查是否已声明
            if (!symTable.isDeclared(node->value)) {
                addError(node->line, node->column, "Undeclared identifier '" + node->value + "'");
            }
            break;
        }

        // 变量声明：在当前作用域中注册
        case ASTNodeType::VAR_DECL: {
            TokenType varType = TokenType::TOKEN_UNKNOWN;
            // 从类型说明子节点提取变量的声明类型
            if (node->childCount() >= 1) {
                auto typeNode = node->getChild(0);
                if (typeNode && typeNode->nodeType == ASTNodeType::TYPE_SPEC) {
                    if (typeNode->value == "int") varType = TokenType::KW_INT;
                    else if (typeNode->value == "float") varType = TokenType::KW_FLOAT;
                    else if (typeNode->value == "char") varType = TokenType::KW_CHAR;
                }
            }
            // 注册
            symTable.declareVariable(node->value, varType, node->line);
            // 递归检查子节点
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            break;
        }

        // 函数声明：重建参数作用域，让局部变量查找正确
        case ASTNodeType::FUNC_DECL: {
            symTable.enterScope();
            // 保存当前函数名，供 return 语句通过符号表查找返回类型
            std::string prevFuncName = currentFuncName;
            currentFuncName = node->value;

            // 重新声明形参
            if (node->childCount() >= 2) {
                auto paramListNode = node->getChild(1);
                if (paramListNode) {
                    for (int i = 0; i < paramListNode->childCount(); i++) {
                        auto param = paramListNode->getChild(i);
                        if (param && param->nodeType == ASTNodeType::PARAM_DECL) {
                            TokenType pType = TokenType::TOKEN_UNKNOWN;
                            // 从形参的类型说明子节点获取类型
                            if (param->childCount() >= 1) {
                                auto pt = param->getChild(0);
                                if (pt && pt->nodeType == ASTNodeType::TYPE_SPEC) {
                                    if (pt->value == "int") pType = TokenType::KW_INT;
                                    else if (pt->value == "float") pType = TokenType::KW_FLOAT;
                                    else if (pt->value == "char") pType = TokenType::KW_CHAR;
                                }
                            }
                            // 将形参声明为当前作用域的局部变量
                            symTable.declareVariable(param->value, pType, param->line);
                        }
                    }
                }
            }
            // 类型检查函数体——递归检查函数体内的所有语句和表达式
            if (node->childCount() >= 3) {
                typeCheck(node->getChild(2));
            }
            // 离开函数作用域
            currentFuncName = prevFuncName;
            symTable.exitScope();
            break;
        }

        // 复合语句：进入新作用域
        case ASTNodeType::COMPOUND_STMT: {
            symTable.enterScope();
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            symTable.exitScope();
            break;
        }

        case ASTNodeType::ASSIGN_EXPR: {
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            // 赋值语句必须有两个操作数
            if (node->childCount() >= 2) {
                TokenType leftType = checkExpressionType(node->getChild(0));
                TokenType rightType = checkExpressionType(node->getChild(1));
                // 只有双方类型都已知时才进行兼容性检查，避免对已报错的表达式重复报错
                if (leftType != TokenType::TOKEN_UNKNOWN &&
                    rightType != TokenType::TOKEN_UNKNOWN &&
                    !areTypesCompatible(leftType, rightType)) {
                    addError(node->line, node->column,
                             "Assignment type mismatch: " +
                             std::string(tokenTypeToString(leftType)) +
                             " = " + std::string(tokenTypeToString(rightType)));
                }
            }
            break;
        }

        case ASTNodeType::BINARY_EXPR: {
            // 二元运算：检查左右操作数类型
            // 先递归 typeCheck 子节点（检测未声明变量等错误）
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            // 二元运算需要左右两个操作数都存在
            if (node->childCount() >= 2) {
                TokenType leftType = checkExpressionType(node->getChild(0));
                TokenType rightType = checkExpressionType(node->getChild(1));
                // 仅当两边类型都有效时才检查兼容性（避免级联错误）
                if (leftType != TokenType::TOKEN_UNKNOWN &&
                    rightType != TokenType::TOKEN_UNKNOWN &&
                    !areTypesCompatible(leftType, rightType)) {
                    addError(node->line, node->column,
                             "Binary operator '" + node->value +
                             " operand type mismatch: " +
                             std::string(tokenTypeToString(leftType)) +
                             " and " + std::string(tokenTypeToString(rightType)));
                }
            }
            break;
        }

        case ASTNodeType::UNARY_EXPR: {
            // 一元运算：检查操作数类型 -(取负), !(逻辑非)
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            if (node->childCount() >= 1) {
                TokenType operandType = checkExpressionType(node->getChild(0));
                if (operandType != TokenType::TOKEN_UNKNOWN) {
                    if (node->value == "-" && !isNumericType(operandType)) {
                        addError(node->line, node->column,
                                 "Unary '-' requires numeric operand, got " +
                                 std::string(tokenTypeToString(operandType)));
                    }
                    // '!' 对任意标量类型都合法，无需额外检查
                }
            }
            break;
        }

        case ASTNodeType::FUNC_CALL: {
            // 先递归 typeCheck 实参（检测未声明变量等错误）
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            // 函数调用：检查函数是否存在 + 实参类型匹配
            const SymbolInfo* funcInfo = symTable.lookup(node->value);
            if (!funcInfo) {
                // 函数未声明：报告错误
                addError(node->line, node->column, "未声明的Function '" + node->value + "'");
            } else if (!funcInfo->isFunction) {
                // 名字存在但不是函数类型（可能是变量名被当作函数调用）
                addError(node->line, node->column, "'" + node->value + "' is not a function");
            } else {
                // 检查实参数量——形参个数与实参个数必须一致（不支持默认参数）
                int expectedParams = static_cast<int>(funcInfo->paramTypes.size());
                int actualArgs = node->childCount();
                if (actualArgs != expectedParams) {
                    addError(node->line, node->column,
                             "Function '" + node->value + " argument count mismatch: expected " +
                             std::to_string(expectedParams) + " got " +
                             std::to_string(actualArgs) + " 个");
                }
                // 检查每个实参类型——逐一对实参和形参做类型兼容性检查
                for (int i = 0; i < actualArgs && i < expectedParams; i++) {
                    TokenType argType = checkExpressionType(node->getChild(i));
                    if (!areTypesCompatible(funcInfo->paramTypes[i], argType)) {
                        addError(node->line, node->column, "Function '" + node->value + " arg " +
                                 std::to_string(i + 1) + " type mismatch");
                    }
                }
            }
            break;
        }

        case ASTNodeType::RETURN_STMT: {
            // return 语句：先递归检查子表达式，再检查返回类型
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }

            // 从符号表查找当前函数的返回类型
            const SymbolInfo* funcInfo = nullptr;
            if (!currentFuncName.empty()) {
                funcInfo = symTable.lookup(currentFuncName);
            }

            bool hasReturnValue = (node->childCount() >= 1);

            if (funcInfo && funcInfo->isFunction) {
                TokenType expectedType = funcInfo->dataType;
                bool isVoidFunc = (expectedType == TokenType::KW_VOID);

                if (isVoidFunc && hasReturnValue) {
                    // void 函数不应有返回值
                    addError(node->line, node->column, "Void function '" + currentFuncName +
                             "' should not return a value");
                } else if (!isVoidFunc && !hasReturnValue) {
                    // 非 void 函数缺少返回值
                    addError(node->line, node->column, "Non-void function '" + currentFuncName +
                             "' should return a value", true);  // warning
                } else if (!isVoidFunc && hasReturnValue) {
                    // 检查返回值类型是否与函数返回类型兼容
                    TokenType returnType = checkExpressionType(node->getChild(0));
                    if (returnType != TokenType::TOKEN_UNKNOWN &&
                        !areTypesCompatible(expectedType, returnType)) {
                        addError(node->line, node->column, "Return type mismatch: expected " +
                                 std::string(tokenTypeToString(expectedType)) +
                                 ", got " + std::string(tokenTypeToString(returnType)));
                    }
                }
            }
            break;
        }

        case ASTNodeType::WHILE_STMT:
        case ASTNodeType::FOR_STMT: {
            inLoopDepth++;
            // 递归类型检查循环体的所有子节点（条件表达式、循环体语句等）
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            // 离开循环，恢复循环深度计数
            inLoopDepth--;
            break;
        }

        case ASTNodeType::IF_STMT: {
            // 递归检查条件与分支
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            break;
        }

        case ASTNodeType::BREAK_STMT: {
            // break 必须在循环内——通过 inLoopDepth 计数器判断是否在循环上下文中
            if (inLoopDepth <= 0) {
                addError(node->line, node->column, "'break' not inside a loop");
            }
            break;
        }

        default:
            // 递归处理子节点,对于不需要特殊类型检查的节点类型（如空语句等），只递归遍历
            for (int i = 0; i < node->childCount(); i++) {
                typeCheck(node->getChild(i));
            }
            break;
    }
}

// 推导表达式的类型
TokenType SemanticAnalyzer::checkExpressionType(
    std::shared_ptr<ASTNode> node) {

    if (!node) return TokenType::TOKEN_UNKNOWN;

    switch (node->nodeType) {
        case ASTNodeType::INT_LITERAL:
            return TokenType::KW_INT;

        case ASTNodeType::FLOAT_LITERAL:
            return TokenType::KW_FLOAT;

        case ASTNodeType::CHAR_LITERAL:
            return TokenType::KW_CHAR;

        case ASTNodeType::ID_EXPR: {
            // 从符号表查找标识符类型——从当前作用域向外逐级搜索
            const SymbolInfo* info = symTable.lookup(node->value);
            if (info) {
                return info->dataType;
            }
            // 未找到标识符：返回 UNKNOWN
            return TokenType::TOKEN_UNKNOWN;
        }

        case ASTNodeType::UNARY_EXPR: {
            // 一元表达式类型推导
            if (node->value == "!") {
                return TokenType::KW_INT;
            }
            // 取负运算：返回操作数类型
            if (node->childCount() >= 1) {
                return checkExpressionType(node->getChild(0));
            }
            return TokenType::TOKEN_UNKNOWN;
        }

        case ASTNodeType::BINARY_EXPR: {
            // 二元表达式的结果类型取"较大"的类型
            TokenType leftType = checkExpressionType(node->getChild(0));
            TokenType rightType = checkExpressionType(node->getChild(1));
            if (leftType == TokenType::KW_FLOAT || rightType == TokenType::KW_FLOAT) {
                return TokenType::KW_FLOAT;
            }
            // 布尔运算返回 int（0 或 1）
            if (node->value == "==" || node->value == "!=" ||
                node->value == "<"  || node->value == ">"  ||
                node->value == "<=" || node->value == ">=" ||
                node->value == "&&" || node->value == "||") {
                return TokenType::KW_INT;
            }
            return leftType;
        }

        case ASTNodeType::FUNC_CALL: {
            // 从符号表查找函数信息，获取其返回类型
            const SymbolInfo* funcInfo = symTable.lookup(node->value);
            if (funcInfo && funcInfo->isFunction) {
                return funcInfo->dataType;
            }
            // 函数未找到或不是函数：返回 UNKNOWN，类型错误已在 typeCheck 中处理
            return TokenType::TOKEN_UNKNOWN;
        }

        default:
            // 递归检查第一个子节点（简化）——对于单操作数表达式，类型由子节点决定
            if (node->childCount() >= 1) {
                return checkExpressionType(node->getChild(0));
            }
            return TokenType::TOKEN_UNKNOWN;
    }
}

// 判断两种类型是否兼容
bool SemanticAnalyzer::areTypesCompatible(TokenType t1, TokenType t2) const {
    if (t1 == t2) return true;                       // 同类型

    // int and float 之间可以隐式转换
    if ((t1 == TokenType::KW_INT && t2 == TokenType::KW_FLOAT) ||
        (t1 == TokenType::KW_FLOAT && t2 == TokenType::KW_INT)) {
        return true;
    }

    // char and int 之间可以隐式转换
    if ((t1 == TokenType::KW_INT && t2 == TokenType::KW_CHAR) ||
        (t1 == TokenType::KW_CHAR && t2 == TokenType::KW_INT)) {
        return true;
    }

    return false;
}

// 判断是否为数值类型
bool SemanticAnalyzer::isNumericType(TokenType type) const {
    return type == TokenType::KW_INT ||
           type == TokenType::KW_FLOAT ||
           type == TokenType::KW_CHAR;
}

// 记录语义错误
void SemanticAnalyzer::addError(int line, int column, const std::string& msg,
                                  bool isWarning) {
    SemanticError err;
    err.line = line;
    err.column = column;
    err.message = msg;
    err.severity = isWarning ? "warning" : "error";
    errors.push_back(err);
}

// 获取只读的符号表引用
// 用于外部代码（如测试、调试输出）查看语义分析后的符号表状态
const SymbolTable& SemanticAnalyzer::getSymbolTable() const {
    return symTable;
}

// tac.cpp - 三地址码生成器
//   递归遍历 AST，按节点类型生成对应的 TAC 指令序列

#include "tac.h"
#include "../parser/ast.h"
#include <sstream>

TacGenerator::TacGenerator() : tempCount(0), labelCount(0) {}

std::string TacGenerator::newTemp()  { return "t" + std::to_string(tempCount++); }
std::string TacGenerator::newLabel() { return "L" + std::to_string(labelCount++); }

void TacGenerator::emitInstr(TacOp op, const std::string& a1,
                             const std::string& a2, const std::string& res) {
    instrs.emplace_back(op, a1, a2, res);
}

// 单条指令 → 文本
std::string TacInstr::toString() const {
    switch (op) {
        case TacOp::ASSIGN:     return "  " + result + " = " + arg1;
        case TacOp::IF_GOTO:    return "  if " + arg1 + " goto " + arg2;
        case TacOp::GOTO:       return "  goto " + result;
        case TacOp::LABEL:      return arg1 + ":";
        case TacOp::CALL:       return "  " + result + " = call " + arg1;
        case TacOp::PARAM:      return "  param " + arg1;
        case TacOp::RETURN:     return "  return " + arg1;
        case TacOp::FUNC_BEGIN: return "\n" + arg1 + ":";
        case TacOp::FUNC_END:   return "  end " + arg1;
    }
    return "";
}

// 指令序列 → 带行号的文本
std::string TacGenerator::toString(const std::vector<TacInstr>& instrs) {
    std::ostringstream oss;
    for (size_t i = 0; i < instrs.size(); i++) {
        if (instrs[i].op != TacOp::FUNC_BEGIN)
            oss << std::to_string(i) << ": ";
        else
            oss << "    ";                     // FUNC_BEGIN 不加行号，更清晰
        oss << instrs[i].toString() << "\n";
    }
    return oss.str();
}

// 主入口
std::vector<TacInstr> TacGenerator::generate(ASTNode* root) {
    instrs.clear();
    tempCount = labelCount = 0;
    if (!root) return instrs;

    for (int i = 0; i < root->childCount(); i++) {
        auto child = root->getChild(i);
        if (!child) continue;
        if (child->nodeType == ASTNodeType::FUNC_DECL)
            genDecl(child.get());              // 函数定义
        else
            genStmt(child.get());              // 全局变量声明等
    }
    return instrs;
}

// 函数定义 → FUNC_BEGIN + 函数体 + FUNC_END
void TacGenerator::genDecl(ASTNode* node) {
    emitInstr(TacOp::FUNC_BEGIN, node->value);
    // FUNC_DECL 子节点: [0]=返回类型 [1]=形参列表 [2]=函数体
    if (node->childCount() >= 3) {
        auto body = node->getChild(2);
        if (body) {
            for (int i = 0; i < body->childCount(); i++)
                genStmt(body->getChild(i).get());
        }
    }
    emitInstr(TacOp::FUNC_END, node->value);
}

// 语句 → 控制流 TAC
void TacGenerator::genStmt(ASTNode* node) {
    if (!node) return;

    switch (node->nodeType) {
        case ASTNodeType::VAR_DECL:
            break;                              // 变量声明不产生 TAC

        case ASTNodeType::RETURN_STMT: {
            std::string val = (node->childCount() >= 1)
                ? genExpr(node->getChild(0).get()) : "";
            emitInstr(TacOp::RETURN, val);
            break;
        }

        case ASTNodeType::IF_STMT: {
            std::string thenLbl = newLabel(), endLbl = newLabel();
            std::string cond = genExpr(node->getChild(0).get());
            emitInstr(TacOp::IF_GOTO, cond, thenLbl);     // cond=真 → then
            // else 分支
            if (node->childCount() >= 3)
                genStmt(node->getChild(2).get());
            emitInstr(TacOp::GOTO, "", "", endLbl);       // 跳过 then
            emitInstr(TacOp::LABEL, thenLbl);
            genStmt(node->childCount()>=2 ? node->getChild(1).get() : nullptr);
            emitInstr(TacOp::LABEL, endLbl);
            break;
        }

        case ASTNodeType::WHILE_STMT: {
            std::string begin = newLabel(), bodyLbl = newLabel(), endLbl = newLabel();
            emitInstr(TacOp::LABEL, begin);
            std::string cond = genExpr(node->getChild(0).get());
            emitInstr(TacOp::IF_GOTO, cond, bodyLbl);
            emitInstr(TacOp::GOTO, "", "", endLbl);
            emitInstr(TacOp::LABEL, bodyLbl);
            genStmt(node->childCount()>=2 ? node->getChild(1).get() : nullptr);
            emitInstr(TacOp::GOTO, "", "", begin);         // 跳回条件判断
            emitInstr(TacOp::LABEL, endLbl);
            break;
        }

        case ASTNodeType::FOR_STMT: {
            // 初始化表达式
            if (node->childCount()>=1 && node->getChild(0))
                genExpr(node->getChild(0).get());
            std::string begin = newLabel(), bodyLbl = newLabel(), endLbl = newLabel();
            emitInstr(TacOp::LABEL, begin);
            // 条件为空，恒真
            std::string cond = (node->childCount()>=2 && node->getChild(1))
                ? genExpr(node->getChild(1).get()) : "1";
            emitInstr(TacOp::IF_GOTO, cond, bodyLbl);
            emitInstr(TacOp::GOTO, "", "", endLbl);
            emitInstr(TacOp::LABEL, bodyLbl);
            if (node->childCount()>=4) genStmt(node->getChild(3).get());
            // 更新表达式
            if (node->childCount()>=3 && node->getChild(2))
                genExpr(node->getChild(2).get());
            emitInstr(TacOp::GOTO, "", "", begin);
            emitInstr(TacOp::LABEL, endLbl);
            break;
        }

        case ASTNodeType::COMPOUND_STMT:
            for (int i = 0; i < node->childCount(); i++)
                genStmt(node->getChild(i).get());
            break;

        case ASTNodeType::BREAK_STMT:
            break;                              // break 暂不生成 TAC

        default:
            genExpr(node);                      // 表达式语句
            break;
    }
}

// 表达式 → 返回存放结果的变量名或字面量
std::string TacGenerator::genExpr(ASTNode* node) {
    if (!node) return "";

    switch (node->nodeType) {
        // 叶子节点：直接返回字面量或变量名
        case ASTNodeType::ID_EXPR:
        case ASTNodeType::INT_LITERAL:
        case ASTNodeType::FLOAT_LITERAL:
        case ASTNodeType::CHAR_LITERAL:
            return node->value;

        // 赋值：x = rhs
        case ASTNodeType::ASSIGN_EXPR: {
            std::string rhs = genExpr(node->getChild(1).get());
            std::string lhs = node->getChild(0)
                ? node->getChild(0)->value : "?";
            emitInstr(TacOp::ASSIGN, rhs, "", lhs);
            return lhs;
        }

        // 二元运算：a op b → t = a op b
        case ASTNodeType::BINARY_EXPR: {
            std::string left  = genExpr(node->getChild(0).get());
            std::string right = genExpr(node->getChild(1).get());
            std::string t = newTemp();
            emitInstr(TacOp::ASSIGN, left + " " + node->value + " " + right, "", t);
            return t;
        }

        // 一元运算：-x 或 !x → t = op x
        case ASTNodeType::UNARY_EXPR: {
            std::string operand = genExpr(node->getChild(0).get());
            std::string t = newTemp();
            emitInstr(TacOp::ASSIGN, node->value + operand, "", t);
            return t;
        }

        // 函数调用：f(a1, a2, ...) → param a1; param a2; t = call f
        case ASTNodeType::FUNC_CALL: {
            for (int i = 0; i < node->childCount(); i++)
                emitInstr(TacOp::PARAM, genExpr(node->getChild(i).get()));
            std::string t = newTemp();
            emitInstr(TacOp::CALL, node->value, "", t);
            return t;
        }

        default:
            if (node->childCount() >= 1)
                return genExpr(node->getChild(0).get());
            return "";
    }
}

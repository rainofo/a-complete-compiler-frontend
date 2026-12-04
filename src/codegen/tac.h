// tac.h - 三地址码（Three-Address Code）
//   从 AST 生成四元式序列，作为中间表示，供 GUI 展示

#ifndef TAC_H
#define TAC_H

#include <string>
#include <vector>

// TAC 指令类型
enum class TacOp {
    ASSIGN,     // x = y op z
    IF_GOTO,    // if x goto L
    GOTO,       // goto L
    LABEL,      // L:
    CALL,       // x = call f
    PARAM,      // param x
    RETURN,     // return x
    FUNC_BEGIN, // 函数入口标记
    FUNC_END    // 函数出口标记
};

// 单条 TAC 指令（四元式）
struct TacInstr {
    TacOp op;
    std::string arg1;
    std::string arg2;
    std::string result;

    TacInstr(TacOp o = TacOp::ASSIGN, const std::string& a1 = "",
             const std::string& a2 = "", const std::string& res = "")
        : op(o), arg1(a1), arg2(a2), result(res) {}

    std::string toString() const;   // 格式化为可读字符串
};

// 遍历 AST，生成 TAC 指令序列
class TacGenerator {
public:
    TacGenerator();

    // 从 AST 根节点生成指令序列
    std::vector<TacInstr> generate(class ASTNode* root);

    // 将指令列表格式化为文本
    static std::string toString(const std::vector<TacInstr>& instrs);

private:
    std::vector<TacInstr> instrs;   // 生成的指令序列
    int tempCount;                  // 临时变量计数器（t0, t1, ...）
    int labelCount;                 // 标签计数器（L0, L1, ...）

    std::string newTemp();          // 生成新临时变量名
    std::string newLabel();         // 生成新标签名
    void emitInstr(TacOp op, const std::string& a1 = "",
                   const std::string& a2 = "", const std::string& res = "");

    std::string genExpr(class ASTNode* node);   // 表达式 → 返回存放结果的变量名
    void genStmt(class ASTNode* node);          // 语句 → 生成控制流 TAC
    void genDecl(class ASTNode* node);          // 函数定义
};

#endif

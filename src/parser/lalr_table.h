// lalr_table.h - LALR(1) 分析表构造
// 功能：从 LR(0) 项集族构建 LALR(1) 分析表（Action 表和 Goto 表）
// LALR(1) 与 LR(1) 的区别：
//   LR(1)：每个项附带一个前瞻符号集合，项集数量多
//   LALR(1)：先构造 LR(0) 项集族，再计算各规约项的前瞻符号
//            LALR(1) 状态数 = LR(0) 状态数，但分析能力强于 SLR(1)
// Action 表：
//
// Goto 表：
//
// 前瞻符号计算（LALR 高效构造）：
//   对于每个 LR(0) 项集中的规约项 A → α·，
//   计算其前瞻符号集合 LA = { a | 存在推导 S' ⇒* δAaω }
//   使用传播（propagation）和自发产生（spontaneous generation）方法

#ifndef LALR_TABLE_H
#define LALR_TABLE_H

#include "lr0_items.h"
#include "../lexer/token.h"
#include <vector>
#include <set>
#include <string>
#include <unordered_map>

// 分析动作类型
enum class ActionType {
    SHIFT,           // 移进：将下一个输入符号和状态入栈
    REDUCE,          // 规约：按产生式将栈顶符号串归约为非终结符
    ACCEPT,          // 接受
    ERROR            // 错误
};

// 分析动作
struct Action {
    ActionType type;                                 // 动作类型
    int value;                                       // 移进目标状态号，或规约产生式编号

    Action();
    Action(ActionType t, int val);

    std::string toString() const;
};

// LALR(1) 分析表
class LALRTable {
public:
    LALRTable();

    // 从文法构建 LALR(1) 分析表
    void build(const Grammar& grammar);

    // 获取 Action 表中指定状态的指定终结符的动作
    Action getAction(int state, int terminalIndex) const;

    // 获取 Goto 表中指定状态经非终结符转移的目标状态
    int getGoto(int state, int nonTerminalIndex) const;

    // 获取 Action 表的行数（状态数）
    int getStateCount() const;
private:
    int stateCount;                                  // 状态数
    std::vector<std::vector<Action>> actionTable;
    std::vector<std::vector<int>> gotoTable;

    // 为每个 LR(0) 项集的每个规约项计算 LALR(1) 前瞻符号
    // 返回前瞻符号集合的映射：项集编号 → (产生式编号 → 前瞻终结符集合)
    std::vector<std::unordered_map<int, std::set<int>>>
    computeLookaheads(const Grammar& grammar,
                       const LR0Collection& collection);

};

#endif // LALR_TABLE_H

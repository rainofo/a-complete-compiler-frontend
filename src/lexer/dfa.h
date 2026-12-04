#ifndef DFA_H
#define DFA_H

#include "nfa.h"
#include "token.h"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <set>
#include <string>

// DFA 的单个状态
struct DFAState {
    int id;                                          // 状态编号
    int transition[256];                             // 字符转移表：transition[c] = 目标状态编号（-1 表示无转移）
    bool isAccept;                                   // 是否为接受状态
    TokenType acceptTokenType;                       // 接受时返回的 Token 类型
    std::set<int> nfaStates;                         // 该 DFA 状态对应的 NFA 状态集合（用于子集构造和最小化）

    DFAState(int stateId);
};

// 确定有限自动机
class DFA {
public:
    int startState;                                  // 起始状态编号
    std::vector<DFAState> states;                    // 所有状态列表

    DFA();

    // 从 NFA 构建 DFA（子集构造法）
    void buildFromNFA(const NFA& nfa);

    // 模拟 DFA 运行：从 startState 出发，逐字符读入 input
    bool simulate(const std::string& input, TokenType& outTokenType) const;

    // 获取状态总数
    int stateCount() const;

    // 打印 DFA 转移表（用于调试）
    std::string toString() const;

private:
    // 计算 ε-闭包（ε-closure）
    std::set<int> epsilonClosure(const std::set<int>& states, const NFA& nfa) const;

    // 计算 move(T, c)
    std::set<int> move(const std::set<int>& states, char c, const NFA& nfa) const;
};

#endif // DFA_H

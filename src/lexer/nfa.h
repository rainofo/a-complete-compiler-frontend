// nfa.h - NFA（非确定有限自动机）数据结构定义
// 功能：定义 NFA 的数据结构以及构建 NFA 所需的基本操作
// 算法：Thompson 构造法
// NFA 通过以下方式从正则表达式构建：
//   正则表达式 → Thompson 构造法 → NFA → 子集构造法 → DFA

#ifndef NFA_H
#define NFA_H

#include "token.h"

#include <vector>
#include <set>
#include <string>
#include <memory>

// NFAState - NFA 的单个状态
struct NFAState {
    int id;                                          // 状态编号（唯一标识）
    std::vector<int> charTransition[256];            // 字符转移：charTransition[c] = 目标状态编号列表
    std::vector<int> epsilonTransition;              // ε 转移：空串可到达的状态编号列表（ε-边）
    bool isAccept;                                   // 是否为接受状态（终态）
    TokenType acceptTokenType;                       // 接受时返回的 Token 类型

    NFAState(int stateId);
};

// NFA - 非确定有限自动机，包含一个起始状态和一个接受状态
class NFA {
public:
    int startState;                                  // 起始状态编号
    int acceptState;                                 // 接受状态编号（单接受状态）
    std::vector<NFAState> states;                    // 所有状态列表（下标即状态编号）

    NFA();

    // 创建一个新的 NFA 状态并返回其编号
    int newState();

    // 添加字符转移
    void addCharTransition(int from, char c, int to);

    // 添加 ε 转移
    void addEpsilonTransition(int from, int to);

    // 设置某个状态为接受状态，关联的 Token 类型
    void setAcceptState(int stateId, TokenType tokenType);

    // 构造匹配单个字符 c 的 NFA：  start --c--> accept
    static NFA fromChar(char c, TokenType tokenType);

    // 连接运算 (Concatenation)：NFA1 · NFA2
    static NFA concat(const NFA& first, const NFA& second);

    // 选择运算 (Union)
    static NFA unionNFA(const NFA& left, const NFA& right);

    // 闭包运算 (Kleene Star)：NFA*
    static NFA kleeneStar(const NFA& nfa);

    // 正闭包运算 (Kleene Plus)：NFA+ （等价于 NFA · NFA*）
    static NFA kleenePlus(const NFA& nfa);

    // 可选运算 (Optional)
    // 等价于 NFA | ε（即可以跳过）
    static NFA optional(const NFA& nfa);
};

#endif // NFA_H

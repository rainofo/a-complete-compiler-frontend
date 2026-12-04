// dfa_minimizer.h - DFA 最小化模块
// 功能：对 DFA 进行状态数最小化，生成等价的状态数最少的 DFA
// 核心思想：
//   1. 将状态集初始划分为两个组：接受状态组 和 非接受状态组
//   2. 反复细化划分：如果同一组中的两个状态对某字符转移到不同组，则分裂
//   3. 直到无法再分裂（达到不动点），每个组即为最小化后的一个状态

#ifndef DFA_MINIMIZER_H
#define DFA_MINIMIZER_H

#include "dfa.h"
#include <vector>
#include <unordered_map>
#include <set>

// DFA 最小化器
class DFAMinimizer {
public:
    // 执行 DFA 最小化，返回最小化后的新 DFA
    static DFA minimize(const DFA& dfa);

private:
    // 移除不可达状态（从起始状态出发无法到达的状态）
    static std::vector<bool> findReachableStates(const DFA& dfa);

    // 根据等价类划分构建新的最小化 DFA
    // partition[i] = 状态 i 所属的等价类编号
    static DFA buildMinimizedDFA(const DFA& original,
                                  const std::vector<int>& partition,
                                  int numPartitions);
};

#endif // DFA_MINIMIZER_H

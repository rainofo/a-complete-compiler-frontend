// dfa_minimizer.cpp - DFA 最小化实现（划分细化算法）
// 算法步骤：
//   1. 移除不可达状态（从起始状态出发无法到达的状态）
//   2. 初始划分 P = {A, Q\A}，A = 接受状态集
//   3. 对每个输入字符 c，检查划分中的每个组是否一致：
//      如果组内状态经 c 转移到不同组，则分裂该组
//   4. 重复步骤 3 直到划分不再改变（不动点）
//   5. 每个等价类 → 最小化 DFA 的一个状态

#include "dfa_minimizer.h"
#include <queue>
#include <algorithm>
#include <unordered_set>

// DFA 最小化
DFA DFAMinimizer::minimize(const DFA& dfa) {
    int numStates = dfa.stateCount();
    if (numStates == 0) return DFA();

    // 步骤 1：移除不可达状态
    std::vector<bool> reachable = findReachableStates(dfa);

    // 步骤 2：初始划分
    // partition[stateId] = 等价类编号
    std::vector<int> partition(numStates, -1);

    // 接受状态按 Token 类型细分：不同 Token 类型放入不同组
    std::unordered_map<TokenType, int> tokenTypeToGroup;
    int nextGroup = 0;

    // 首先为每个不同的 Token 类型分配组号
    for (int i = 0; i < numStates; i++) {
        if (reachable[i] && dfa.states[i].isAccept) {
            TokenType tt = dfa.states[i].acceptTokenType;
            if (tokenTypeToGroup.find(tt) == tokenTypeToGroup.end()) {
                tokenTypeToGroup[tt] = nextGroup++;
            }
        }
    }

    // 非接受状态分配一个组
    int nonAcceptGroup = nextGroup++;
    // 不可达状态放在单独的组中（后面会丢弃）
    int deadGroup = nextGroup++;

    for (int i = 0; i < numStates; i++) {
        if (!reachable[i]) {
            partition[i] = deadGroup;                // 不可达状态
        } else if (dfa.states[i].isAccept) {
            partition[i] = tokenTypeToGroup[dfa.states[i].acceptTokenType];
        } else {
            partition[i] = nonAcceptGroup;           // 可达的非接受状态
        }
    }

    int numGroups = nextGroup;

    // 步骤 3：迭代细化划分
    bool changed = true;
    int iteration = 0;
    const int MAX_ITERATIONS = 1000;                 // 安全上限

    while (changed && iteration < MAX_ITERATIONS) {
        changed = false;
        iteration++;

        // 对每个输入字符
        for (int c = 0; c < 256; c++) {
            // 记录每个状态经字符 c 转移到的目标状态所属的组
            // targetGroup[stateId] = 转移目标状态的等价类编号（-1 表示无转移）
            std::vector<int> targetGroup(numStates, -1);

            for (int i = 0; i < numStates; i++) {
                if (!reachable[i]) continue;
                int target = dfa.states[i].transition[c];
                if (target >= 0 && reachable[target]) {
                    targetGroup[i] = partition[target];
                }
            }

            // 检查当前划分的每个组，看是否需要分裂
            // 分裂条件：同一组内有两个状态转移到不同的等价类
            std::vector<int> newPartition = partition;

            // 收集当前的所有等价类编号
            std::set<int> currentGroups;
            for (int i = 0; i < numStates; i++) {
                if (reachable[i]) currentGroups.insert(partition[i]);
            }

            for (int group : currentGroups) {
                // 收集该组内所有不同的 (转移目标组) 组合
                std::unordered_map<int, std::vector<int>> subGroups;

                for (int i = 0; i < numStates; i++) {
                    if (reachable[i] && partition[i] == group) {
                        subGroups[targetGroup[i]].push_back(i);
                    }
                }

                // 如果该组内存在不同的转移目标组，则需要分裂
                if (subGroups.size() > 1) {
                    // 保留第一个子组在原组号，其余的分配新组号
                    bool first = true;
                    for (const auto& m : subGroups) {
                        if (first) {
                            first = false;
                            continue;                // 保留在原组
                        }
                        // 为新子组分配新的组号
                        int newGroupId = numGroups++;
                        for (int stateId : m.second) {
                            newPartition[stateId] = newGroupId;
                        }
                        changed = true;
                    }
                }
            }

            partition = newPartition;
        }
    }

    // 步骤 4：构建最小化 DFA
    return buildMinimizedDFA(dfa, partition, numGroups);
}

// findReachableStates - 查找从起始状态出发可达的所有状态（BFS）
std::vector<bool> DFAMinimizer::findReachableStates(const DFA& dfa) {
    int numStates = dfa.stateCount();
    std::vector<bool> visited(numStates, false);

    if (numStates == 0 || dfa.startState < 0) return visited;

    // BFS 遍历
    std::queue<int> q;
    q.push(dfa.startState);
    visited[dfa.startState] = true;

    while (!q.empty()) {
        int current = q.front();
        q.pop();

        // 对所有字符，如果存在转移且目标状态未访问，加入队列
        for (int c = 0; c < 256; c++) {
            int target = dfa.states[current].transition[c];
            if (target >= 0 && !visited[target]) {
                visited[target] = true;
                q.push(target);
            }
        }
    }

    return visited;
}

// buildMinimizedDFA - 根据等价类划分构建最小化 DFA
DFA DFAMinimizer::buildMinimizedDFA(const DFA& original, const std::vector<int>& partition, int numPartitions) {
    DFA minimized;
    int numOriginal = original.stateCount();

    // 为每个等价类创建 DFA 状态
    std::vector<int> groupToDFAState(numPartitions, -1);

    // 找到包含原始起始状态的等价类
    int startGroup = partition[original.startState];

    // 创建各等价类对应的 DFA 状态
    for (int group = 0; group < numPartitions; group++) {
        // 检查该组是否包含可达状态
        bool hasReachableStates = false;
        for (int i = 0; i < numOriginal; i++) {
            if (partition[i] == group) {
                hasReachableStates = true;
                break;
            }
        }
        if (!hasReachableStates) continue;           // 跳过空组

        int newId = static_cast<int>(minimized.states.size());
        minimized.states.emplace_back(newId);
        groupToDFAState[group] = newId;

        // 确定新状态的接受属性
        // 如果该组包含原 DFA 的接受状态，则新状态为接受状态
        TokenType FTokenType = TokenType::TOKEN_UNKNOWN;
        bool isAccept = false;
        for (int i = 0; i < numOriginal; i++) {
            if (partition[i] == group && original.states[i].isAccept) {
                isAccept = true;
                // 取第一个找到的 Token 类型
                if (FTokenType == TokenType::TOKEN_UNKNOWN) {
                    FTokenType = original.states[i].acceptTokenType;
                }
                break;
            }
        }
        minimized.states.back().isAccept = isAccept;
        minimized.states.back().acceptTokenType = FTokenType;
    }

    // 设置转移规则
    for (int group = 0; group < numPartitions; group++) {
        if (groupToDFAState[group] < 0) continue;

        // 找到该组内任意一个可达状态作为代表
        int representative = -1;
        for (int i = 0; i < numOriginal; i++) {
            if (partition[i] == group) {
                representative = i;
                break;
            }
        }
        if (representative < 0) continue;

        int newStateId = groupToDFAState[group];

        // 复制代表的转移规则（组内所有状态转移行为一致）
        for (int c = 0; c < 256; c++) {
            int origTarget = original.states[representative].transition[c];
            if (origTarget >= 0) {
                int targetGroup = partition[origTarget];
                int newTarget = groupToDFAState[targetGroup];
                minimized.states[newStateId].transition[c] = newTarget;
            } else {
                minimized.states[newStateId].transition[c] = -1;
            }
        }
    }

    // 设置起始状态
    minimized.startState = groupToDFAState[startGroup];

    return minimized;
}

// dfa.cpp - DFA 实现及 NFA→DFA 子集构造法
#include "dfa.h"
#include <queue>
#include <sstream>
#include <algorithm>

// DFAState 实现

DFAState::DFAState(int stateId): id(stateId), isAccept(false), acceptTokenType(TokenType::TOKEN_UNKNOWN){
    // 初始化转移表：默认所有字符均无转移（-1 表示"死状态"或未定义）
    for (int i = 0; i < 256; i++) {
        transition[i] = -1;
    }
}

// DFA 实现
DFA::DFA() : startState(-1) {
}

// 子集构造法
void DFA::buildFromNFA(const NFA& nfa) {
    states.clear();

    // 步骤 1：计算 NFA 起始状态的 ε-闭包作为 DFA 的起始状态
    std::set<int> startSet = { nfa.startState };
    startSet = epsilonClosure(startSet, nfa);

    // 使用 map 将 NFA 状态集合映射到 DFA 状态编号，存已经处理过的子集
    // 键：排序后的 NFA 状态集合标识字符串
    // 值：对应的 DFA 状态编号
    std::unordered_map<std::string, int> subsetToDFAState;

    // 创建 DFA 的起始状态
    int dfaStartId = static_cast<int>(states.size());
    states.emplace_back(dfaStartId);
    states.back().nfaStates = startSet;
    startState = dfaStartId;

    // 生成起始状态的标识符
    std::string startSig;
    for (int s : startSet) startSig += std::to_string(s) + ","; // "0,1,2,3,"
    subsetToDFAState[startSig] = dfaStartId;

    // 检查起始状态是否包含 NFA 的接受状态
    for (int s : startSet) {
        if (nfa.states[s].isAccept) {
            states.back().isAccept = true;
            states.back().acceptTokenType = nfa.states[s].acceptTokenType;
            break;     // 取第一个匹配的 Token 类型
        }
    }

    // 步骤 2：迭代处理所有 DFA 状态（BFS 方式）
    // 使用队列存储待处理的 DFA 状态编号
    std::queue<int> workQueue;
    workQueue.push(dfaStartId);

    while (!workQueue.empty()) {
        int currentStateId = workQueue.front();
        workQueue.pop();

        // 步骤 3：对每个可能的输入字符，计算转移
        // 收集当前 NFA 状态集合中所有可能的转移字符
        std::set<char> possibleChars;
        for (int nfaState : states[currentStateId].nfaStates) {
            for (int c = 0; c < 256; c++) {
                if (!nfa.states[nfaState].charTransition[c].empty()) {
                    possibleChars.insert(static_cast<char>(c));
                }
            }
        }

        // 对每个可能的字符计算 move + ε-closure
        for (char c : possibleChars) {
            // 经过字符 c 一步转移
            std::set<int> moved = move(states[currentStateId].nfaStates, c, nfa);

            // 再计算 ε-闭包
            std::set<int> closure = epsilonClosure(moved, nfa);

            if (closure.empty()) continue;           // 空集无意义

            // 生成子集的标识字符串
            std::string sig;
            for (int s : closure) sig += std::to_string(s) + ",";

            // 如果是新的子集，则创建新的 DFA 状态
            if (subsetToDFAState.find(sig) == subsetToDFAState.end()) {
                int newDFAStateId = static_cast<int>(states.size());
                states.emplace_back(newDFAStateId);
                states.back().nfaStates = closure;

                // 检查新状态是否包含接受状态
                for (int s : closure) {
                    if (nfa.states[s].isAccept) {
                        states.back().isAccept = true;
                        states.back().acceptTokenType = nfa.states[s].acceptTokenType;
                        break;
                    }
                }

                subsetToDFAState[sig] = newDFAStateId;
                workQueue.push(newDFAStateId);       // 新状态需要继续处理
            }

            // 设置当前 DFA 状态经字符 c 的转移
            states[currentStateId].transition[static_cast<unsigned char>(c)] = subsetToDFAState[sig];
        }
    }
}

// ε-闭包计算
// 使用栈进行 DFS 遍历
std::set<int> DFA::epsilonClosure(const std::set<int>& inputStates,const NFA& nfa) const {
    std::set<int> result = inputStates;              // 初始集合包含自身
    std::vector<int> stack(inputStates.begin(), inputStates.end());

    while (!stack.empty()) {
        int state = stack.back();
        stack.pop_back();

        // 遍历当前状态的所有 ε 转移目标
        for (int nextState : nfa.states[state].epsilonTransition) {
            // 如果新状态不在结果集中，加入并继续搜索
            if (result.find(nextState) == result.end()) {
                result.insert(nextState);
                stack.push_back(nextState);
            }
        }
    }

    return result;
}

// move(T, c) 计算
// 从状态集合 T 出发，只经过一次字符 c 转移能到达的状态集合
std::set<int> DFA::move(const std::set<int>& states, char c, const NFA& nfa) const {
    std::set<int> result;
    unsigned char uc = static_cast<unsigned char>(c);

    for (int state : states) {
        // 对每个输入状态，收集经过字符 c 能到达的所有目标状态
        for (int target : nfa.states[state].charTransition[uc]) {
            result.insert(target);
        }
    }

    return result;
}

// 模拟 DFA 运行
bool DFA::simulate(const std::string& input, TokenType& outTokenType) const {
    if (startState < 0 || startState >= static_cast<int>(states.size())) {
        return false;                                // DFA 未正确初始化
    }

    int current = startState;

    for (char c : input) {
        unsigned char uc = static_cast<unsigned char>(c);
        int next = states[current].transition[uc];

        if (next == -1) {
            return false;                            // 无转移，拒绝
        }
        current = next;
    }

    // 所有字符处理完毕，检查当前状态是否为接受状态
    if (states[current].isAccept) {
        outTokenType = states[current].acceptTokenType;
        return true;
    }

    return false;
}

// 获取状态总数
int DFA::stateCount() const {
    return static_cast<int>(states.size());
}

// 打印 DFA 转移表（调试用）
std::string DFA::toString() const {
    std::ostringstream oss;
    oss << "DFA has " << states.size() << " states\n";
    for (const auto& state : states) {
        oss << "State " << state.id;
        if (state.isAccept) {
            oss << " [ACCEPT: " << tokenTypeToString(state.acceptTokenType) << "]";
        }
        oss << "\n  Transitions: ";
        bool hasTransition = false;
        for (int c = 0; c < 256; c++) {
            if (state.transition[c] != -1) {
                if (hasTransition) oss << ", ";
                // 只打印可打印字符
                if (c >= 32 && c <= 126) {
                    oss << "'" << static_cast<char>(c) << "' -> " << state.transition[c];
                } else {
                    oss << "0x" << std::hex << c << std::dec << " -> " << state.transition[c];
                }
                hasTransition = true;
            }
        }
        if (!hasTransition) oss << "(none)";
        oss << "\n";
    }
    return oss.str();
}

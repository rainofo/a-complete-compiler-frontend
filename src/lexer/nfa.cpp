// nfa.cpp - NFA 及其 Thompson 构造法实现
// Thompson 构造法的核心：
//   每个基本正则表达式片段都对应一个具有唯一入口和唯一出口的 NFA，
//   通过 ε 转移将子 NFA 组合成更复杂的 NFA。
//   五种基本构造：单字符、连接、选择、Kleene 闭包、正闭包

#include "nfa.h"
#include <algorithm>

// NFAState 实现
NFAState::NFAState(int stateId): id(stateId), isAccept(false), acceptTokenType(TokenType::TOKEN_UNKNOWN){
    // 初始化字符转移表：所有字符默认无转移
    for (int i = 0; i < 256; i++) {
        charTransition[i].clear();
    }
}

// NFA 实现
NFA::NFA(): startState(-1), acceptState(-1){    // 初始化列表
}

// 创建新状态并返回其编号
int NFA::newState() {
    int id = static_cast<int>(states.size());
    states.emplace_back(id); // 使用NFAState的构造函数，并且emplace_back函数直接在vector中构造，不用临时创建
    return id;
}

// 添加字符转移
void NFA::addCharTransition(int from, char c, int to) {
    states[from].charTransition[static_cast<unsigned char>(c)].push_back(to);
}

// 添加 ε 转移（ε-边，不消耗输入即可跨越）
void NFA::addEpsilonTransition(int from, int to) {
    states[from].epsilonTransition.push_back(to);
}

// 设置接受状态及其对应的 Token 类型
void NFA::setAcceptState(int stateId, TokenType tokenType) {
    states[stateId].isAccept = true;
    states[stateId].acceptTokenType = tokenType;
}

// 构造匹配单字符 c 的 NFA：
// 这是最基本的 NFA 构造单元
NFA NFA::fromChar(char c, TokenType tokenType) {
    NFA nfa;
    nfa.startState = nfa.newState();               // 创建起始状态
    nfa.acceptState = nfa.newState();              // 创建接受状态

    // 添加字符转移边：起始状态读到字符 c 转到接受状态
    nfa.addCharTransition(nfa.startState, c, nfa.acceptState);
    nfa.setAcceptState(nfa.acceptState, tokenType);

    return nfa;
}

// 连接运算：NFA1 · NFA2
// 将 NFA1 的接受状态通过 ε 转移到 NFA2 的起始状态
// NFA1 的接受状态不再作为接受状态
NFA NFA::concat(const NFA& first, const NFA& second) {
    NFA result;

    // 深拷贝第一个 NFA 的所有状态
    std::vector<int> offset1;
    for (const auto& s : first.states) {
        int newId = result.newState();
        offset1.push_back(newId);
        result.states[newId] = s;
        result.states[newId].id = newId;
        // 复制字符转移（需要重新映射状态编号）
        for (int c = 0; c < 256; c++) {
            result.states[newId].charTransition[c].clear();
        }
        result.states[newId].epsilonTransition.clear();
    }

    // 重映射第一个 NFA 的转移
    for (size_t i = 0; i < first.states.size(); i++) {
        int origFrom = static_cast<int>(i);
        int newFrom = offset1[origFrom];
        // 字符转移
        for (int c = 0; c < 256; c++) {
            for (int origTo : first.states[origFrom].charTransition[c]) {
                result.states[newFrom].charTransition[c].push_back(offset1[origTo]);
            }
        }
        // ε 转移
        for (int origTo : first.states[origFrom].epsilonTransition) {
            result.states[newFrom].epsilonTransition.push_back(offset1[origTo]);
        }
    }

    // 深拷贝第二个 NFA 的所有状态
    std::vector<int> offset2;
    for (const auto& s : second.states) {
        int newId = result.newState();
        offset2.push_back(newId);
        result.states[newId] = s;
        result.states[newId].id = newId;
        for (int c = 0; c < 256; c++) {
            result.states[newId].charTransition[c].clear();
        }
        result.states[newId].epsilonTransition.clear();
    }

    // 重映射第二个 NFA 的转移
    for (size_t i = 0; i < second.states.size(); i++) {
        int origFrom = static_cast<int>(i);
        int newFrom = offset2[origFrom];
        for (int c = 0; c < 256; c++) {
            for (int origTo : second.states[origFrom].charTransition[c]) {
                result.states[newFrom].charTransition[c].push_back(offset2[origTo]);
            }
        }
        for (int origTo : second.states[origFrom].epsilonTransition) {
            result.states[newFrom].epsilonTransition.push_back(offset2[origTo]);
        }
    }

    // 连接：first 的接受状态 → (ε) → second 的起始状态
    // first 的旧接受状态不再是接受态
    result.states[offset1[first.acceptState]].isAccept = false;
    result.addEpsilonTransition(offset1[first.acceptState], offset2[second.startState]);

    // 设定新的起始和接受状态
    result.startState = offset1[first.startState];
    result.acceptState = offset2[second.acceptState];
    result.states[result.acceptState].isAccept = true;
    result.states[result.acceptState].acceptTokenType = second.states[second.acceptState].acceptTokenType;

    return result;
}

// 选择运算：NFA1 | NFA2
// 创建新的起始/接受状态，通过 ε 转移并联两个子 NFA
NFA NFA::unionNFA(const NFA& left, const NFA& right) {
    NFA result;

    // 创建新的起始状态和接受状态
    int newStart = result.newState();
    int newAccept = result.newState();

    // 深拷贝 left NFA
    std::vector<int> leftOffsets;
    for (const auto& s : left.states) {
        int newId = result.newState();
        leftOffsets.push_back(newId);
        result.states[newId] = s;
        result.states[newId].id = newId;
        for (int c = 0; c < 256; c++) {
            result.states[newId].charTransition[c].clear();
        }
        result.states[newId].epsilonTransition.clear();
    }
    for (size_t i = 0; i < left.states.size(); i++) {
        for (int c = 0; c < 256; c++) {
            for (int to : left.states[i].charTransition[c]) {
                result.states[leftOffsets[i]].charTransition[c].push_back(leftOffsets[to]);
            }
        }
        for (int to : left.states[i].epsilonTransition) {
            result.states[leftOffsets[i]].epsilonTransition.push_back(leftOffsets[to]);
        }
    }

    // 深拷贝 right NFA
    std::vector<int> rightOffsets;
    for (const auto& s : right.states) {
        int newId = result.newState();
        rightOffsets.push_back(newId);
        result.states[newId] = s;
        result.states[newId].id = newId;
        for (int c = 0; c < 256; c++) {
            result.states[newId].charTransition[c].clear();
        }
        result.states[newId].epsilonTransition.clear();
    }
    for (size_t i = 0; i < right.states.size(); i++) {
        for (int c = 0; c < 256; c++) {
            for (int to : right.states[i].charTransition[c]) {
                result.states[rightOffsets[i]].charTransition[c].push_back(rightOffsets[to]);
            }
        }
        for (int to : right.states[i].epsilonTransition) {
            result.states[rightOffsets[i]].epsilonTransition.push_back(rightOffsets[to]);
        }
    }

    // 新起始状态 ε 转移到两个子 NFA 的起始状态
    result.addEpsilonTransition(newStart, leftOffsets[left.startState]);
    result.addEpsilonTransition(newStart, rightOffsets[right.startState]);

    // 两个子 NFA 的接受状态 ε 转移到新的接受状态
    result.states[leftOffsets[left.acceptState]].isAccept = false;
    result.states[rightOffsets[right.acceptState]].isAccept = false;
    result.addEpsilonTransition(leftOffsets[left.acceptState], newAccept);
    result.addEpsilonTransition(rightOffsets[right.acceptState], newAccept);

    result.startState = newStart;
    result.acceptState = newAccept;
    result.states[newAccept].isAccept = true;
    // 选择运算的接受 Token 类型设为未知（由上层（词法分析器）决定优先级）
    result.states[newAccept].acceptTokenType = TokenType::TOKEN_UNKNOWN;

    return result;
}

// Kleene 闭包：NFA*
// 零次或多次重复匹配 NFA
// 构造方式：新建起始/接受状态，添加 ε 边形成闭环
NFA NFA::kleeneStar(const NFA& nfa) {
    NFA result;

    int newStart = result.newState();
    int newAccept = result.newState();

    // 深拷贝原 NFA
    std::vector<int> offsets;
    for (const auto& s : nfa.states) {
        int newId = result.newState();
        offsets.push_back(newId);
        result.states[newId] = s;
        result.states[newId].id = newId;
        for (int c = 0; c < 256; c++) {
            result.states[newId].charTransition[c].clear();
        }
        result.states[newId].epsilonTransition.clear();
    }
    for (size_t i = 0; i < nfa.states.size(); i++) {
        for (int c = 0; c < 256; c++) {
            for (int to : nfa.states[i].charTransition[c]) {
                result.states[offsets[i]].charTransition[c].push_back(offsets[to]);
            }
        }
        for (int to : nfa.states[i].epsilonTransition) {
            result.states[offsets[i]].epsilonTransition.push_back(offsets[to]);
        }
    }

    // ε 转移结构（构成"循环"以实现零次或多次匹配）：
    //   新起始 ──ε──→ 原起始
    //   新起始 ──ε──→ 新接受（实现零次匹配）
    //   原接受 ──ε──→ 新接受
    //   原接受 ──ε──→ 原起始（实现多次匹配的回路）
    result.addEpsilonTransition(newStart, offsets[nfa.startState]);
    result.addEpsilonTransition(newStart, newAccept);
    result.states[offsets[nfa.acceptState]].isAccept = false;
    result.addEpsilonTransition(offsets[nfa.acceptState], newAccept);
    result.addEpsilonTransition(offsets[nfa.acceptState], offsets[nfa.startState]);

    result.startState = newStart;
    result.acceptState = newAccept;
    result.states[newAccept].isAccept = true;
    result.states[newAccept].acceptTokenType = nfa.states[nfa.acceptState].acceptTokenType;

    return result;
}

// 正闭包：NFA+（等价于 NFA · NFA*，一次或多次重复）
NFA NFA::kleenePlus(const NFA& nfa) {
    return concat(nfa, kleeneStar(nfa));
}

// 可选运算：NFA?（等价于 NFA | ε，出现零次或一次）
NFA NFA::optional(const NFA& nfa) {
    NFA result;

    int newStart = result.newState();
    int newAccept = result.newState();

    // 深拷贝原 NFA
    std::vector<int> offsets;
    for (const auto& s : nfa.states) {
        int newId = result.newState();
        offsets.push_back(newId);
        result.states[newId] = s;
        result.states[newId].id = newId;
        for (int c = 0; c < 256; c++) {
            result.states[newId].charTransition[c].clear();
        result.states[newId].epsilonTransition.clear();
        }
    }
    for (size_t i = 0; i < nfa.states.size(); i++) {
        for (int c = 0; c < 256; c++) {
            for (int to : nfa.states[i].charTransition[c]) {
                result.states[offsets[i]].charTransition[c].push_back(offsets[to]);
            }
        }
        for (int to : nfa.states[i].epsilonTransition) {
            result.states[offsets[i]].epsilonTransition.push_back(offsets[to]);
        }
    }

    // 新起始 ε 到原起始（匹配一次）和新接受（跳过/匹配零次）
    result.addEpsilonTransition(newStart, offsets[nfa.startState]);
    result.addEpsilonTransition(newStart, newAccept);
    result.states[offsets[nfa.acceptState]].isAccept = false;
    result.addEpsilonTransition(offsets[nfa.acceptState], newAccept);

    result.startState = newStart;
    result.acceptState = newAccept;
    result.states[newAccept].isAccept = true;
    result.states[newAccept].acceptTokenType = nfa.states[nfa.acceptState].acceptTokenType;

    return result;
}

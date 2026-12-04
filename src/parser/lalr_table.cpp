// lalr_table.cpp - LALR(1) 分析表构造实现
// 本实现采用基于前瞻传播的 LALR(1) 构造法：
//   使用内核项（kernel items）+ 传播/自发生成算法
//   无需构造完整 LR(1) 项集族即可得到精确的 LALR(1) 前瞻符号

#include "lalr_table.h"
#include <map>

// DUMMY_LOOKAHEAD: 虚拟前瞻符号 #
// 值 -2 不与任何终结符索引 (0..N-1) 或非终结符偏移键冲突
static const int DUMMY_LOOKAHEAD = -2;

// 计算 FIRST(β la)，返回终结符索引集合
static std::set<int> firstOfBetaLA(const std::vector<Symbol>& beta,
                                    const std::set<int>& lookaheads,
                                    const Grammar& grammar) {
    std::set<int> result;
    bool allCanBeEmpty = true;

    for (const Symbol& sym : beta) {
        if (sym.type == SymbolType::EPSILON) continue;

        if (sym.type == SymbolType::TERMINAL) {
            result.insert(sym.index);
            allCanBeEmpty = false;
            break;
        }

        // 非终结符：取其 FIRST 集
        std::set<Symbol> firstSym = grammar.getFirstSet(sym);
        bool hasEpsilon = false;
        for (const Symbol& s : firstSym) {
            if (s.type == SymbolType::EPSILON) {
                hasEpsilon = true;
            } else if (s.type == SymbolType::TERMINAL) {
                result.insert(s.index);
            }
        }
        if (!hasEpsilon) {
            allCanBeEmpty = false;
            break;
        }
    }

    // 若整个 β 都可推导出 ε，则包含原始前瞻（包括 #）
    if (allCanBeEmpty) {
        result.insert(lookaheads.begin(), lookaheads.end());
    }

    return result;
}

// 从单个内核项 [A→α·β, #] 计算 LR(1) 闭包
// 返回闭包中每个 LR(0) 项对应的前瞻符号集合
//   前瞻包含 DUMMY_LOOKAHEAD → 该项的向前看符号从源项传播而来
//   前瞻包含实际终结符索引 → 该项的向前看符号是自发生成的
static std::unordered_map<LR0Item, std::set<int>, LR0ItemHash>
lr1ClosureForDummy(const LR0Item& kernelItem, const Grammar& grammar) {
    std::unordered_map<LR0Item, std::set<int>, LR0ItemHash> result;
    result[kernelItem].insert(DUMMY_LOOKAHEAD);

    bool changed = true;
    while (changed) {
        changed = false;
        
        auto snapshot = result; // 复制一份便于修改

        for (const auto& [item, lookaheads] : snapshot) {
            const Symbol* nextSym = item.getNextSymbol(grammar);
            if (!nextSym || nextSym->type != SymbolType::NON_TERMINAL) continue;

            // 项 [B→γ·Cδ]，需要展开 C
            const Production& prod = grammar.getProductions()[item.productionIndex];
            std::vector<Symbol> beta(prod.rhs.begin() + item.dotPosition + 1, prod.rhs.end());

            // 计算 FIRST(δ la)
            std::set<int> newLA = firstOfBetaLA(beta, lookaheads, grammar);

            // 对 C 的每个产生式 C→η，添加 [C→·η, FIRST(δ la)]
            auto prodsOfC = grammar.getProductionsOf(*nextSym);
            for (int prodIdx : prodsOfC) {
                LR0Item newItem(prodIdx, 0);  // C → ·η
                for (int la : newLA) {
                    if (result[newItem].insert(la).second) {
                        changed = true;
                    }
                }
            }
        }
    }

    return result;
}

Action::Action() : type(ActionType::ERROR), value(-1) {}

Action::Action(ActionType t, int val) : type(t), value(val) {}

std::string Action::toString() const {
    switch (type) {
        case ActionType::SHIFT:  return "s" + std::to_string(value);
        case ActionType::REDUCE: return "r" + std::to_string(value);
        case ActionType::ACCEPT: return "acc";
        case ActionType::ERROR:  return "";
        default:                 return "?";
    }
}

LALRTable::LALRTable() : stateCount(0) {
}

// 构建 LALR(1) 分析表
void LALRTable::build(const Grammar& grammar) {
    // 步骤 1：构造 LR(0) 项集族
    LR0Collection collection;
    collection.build(grammar);
    stateCount = collection.size();

    int numTerminals = grammar.getTerminalCount();
    int numNonTerminals = grammar.getNonTerminalCount();

    // 初始化 Action 表和 Goto 表
    actionTable.assign(stateCount, std::vector<Action>(numTerminals, Action(ActionType::ERROR, -1)));
    gotoTable.assign(stateCount, std::vector<int>(numNonTerminals, -1));

    // 步骤 2：计算 LALR 前瞻符号
    auto lookaheads = computeLookaheads(grammar, collection);

    // 步骤 3：填充分析表
    for (int i = 0; i < stateCount; i++) {
        const LR0ItemSet& itemSet = collection.getItemSet(i);

        // 3a. SHIFT 动作
        int termCount = static_cast<int>(grammar.getTerminals().size());
        for (const auto& gt : itemSet.gotoTransitions) {
            int symKey = gt.first;
            int targetState = gt.second;

            // 解码唯一键：key < termCount → 终结符；key >= termCount → 非终结符
            if (symKey < termCount) {
                // 终结符 → SHIFT 动作（SHIFT 优先于 REDUCE）
                int termIdx = symKey;
                actionTable[i][termIdx] = Action(ActionType::SHIFT, targetState);
            } else {
                // 非终结符 → Goto 表
                int ntIdx = symKey - termCount;
                gotoTable[i][ntIdx] = targetState;
            }
        }

        // 3b. REDUCE 动作
        for (const auto& item : itemSet.items) {
            if (!item.isReduceItem(grammar)) continue;

            int prodIndex = item.productionIndex;

            // 获取该规约项的 LALR 前瞻符号集合
            auto it = lookaheads[i].find(prodIndex);
            if (it != lookaheads[i].end()) {
                for (int termIdx : it->second) {
                    Action& existing = actionTable[i][termIdx];
                    if (existing.type == ActionType::SHIFT) {
                        // SHIFT 优先：不覆盖已有的 SHIFT 动作
                        continue;
                    }
                    actionTable[i][termIdx] = Action(ActionType::REDUCE, prodIndex);
                }
            }
        }

        // 3c. ACCEPT 动作
        // 检查是否有 S' → S· 项（这里检查开始符号的规约项 + EOF 前瞻）
        Symbol startSym = grammar.getStartSymbol();
        for (const auto& item : itemSet.items) {
            if (!item.isReduceItem(grammar)) continue;
            const Production& prod = grammar.getProductions()[item.productionIndex];
            if (prod.lhs.name == startSym.name) {
                // 对该项的前瞻符号中查找 $
                auto it = lookaheads[i].find(item.productionIndex);
                if (it != lookaheads[i].end()) {
                    // 查找 EOF($) 的索引
                    for (size_t t = 0; t < grammar.getTerminals().size(); t++) {
                        if (grammar.getTerminals()[t].name == "$") {
                            if (it->second.find(static_cast<int>(t)) != it->second.end()) {
                                actionTable[i][static_cast<int>(t)] = Action(ActionType::ACCEPT, 0);
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
}

// 计算 LALR(1) 前瞻符号
std::vector<std::unordered_map<int, std::set<int>>>
LALRTable::computeLookaheads(const Grammar& grammar, const LR0Collection& collection) {
    const int NUM_STATES = collection.size();

    // 步骤 1：提取每个状态的内核项
    std::vector<std::set<LR0Item>> kernels(NUM_STATES);
    for (int i = 0; i < NUM_STATES; i++) {
        kernels[i] = collection.getItemSet(i).getKernelItems(grammar);
    }

    // 步骤 2：确定自发生成和传播
    // spontaneous[state][prodIndex] = 自发生成的终结符索引集合
    std::vector<std::unordered_map<int, std::set<int>>> spontaneous(NUM_STATES);

    // 从 (srcState, srcProdIdx) 的前瞻符号可以传播到 (dstState, dstProdIdx)
    std::map<std::pair<int,int>, std::vector<std::pair<int,int>>> propagation;

    // 收集所有文法符号（遍历 GOTO 用）
    std::vector<Symbol> allSymbols;
    for (const auto& t : grammar.getTerminals()) allSymbols.push_back(t);
    for (const auto& nt : grammar.getNonTerminals()) allSymbols.push_back(nt);

    int termCount = grammar.getTerminalCount();
    auto symKey = [termCount](const Symbol& s) {
        return (s.type == SymbolType::TERMINAL) ? s.index : (termCount + s.index);
    };

    // 终结符名称 → 索引（用于 $ 的查找）
    std::unordered_map<std::string, int> termNameToIdx;
    for (const auto& t : grammar.getTerminals()) {
        termNameToIdx[t.name] = t.index;
    }

    for (int s = 0; s < NUM_STATES; s++) {
        for (const LR0Item& kernelItem : kernels[s]) {
            int srcProdIdx = kernelItem.productionIndex;

            // 计算 CLOSURE({ [kernelItem, #] })
            auto closureResult = lr1ClosureForDummy(kernelItem, grammar);

            // 对每个文法符号 X，检查闭包中有哪些项以 X 为后继
            for (const Symbol& X : allSymbols) {
                // 查找 GOTO(s, X) 的目标状态
                const auto& transitions = collection.getItemSet(s).gotoTransitions;
                auto gtIt = transitions.find(symKey(X));
                if (gtIt == transitions.end()) continue;
                int targetState = gtIt->second;

                // 遍历闭包中所有以 X 为下一符号的项
                for (const auto& [closedItem, lookaheads] : closureResult) {
                    const Symbol* nextSym = closedItem.getNextSymbol(grammar);
                    if (!nextSym || !(*nextSym == X)) continue;

                    // 移位后的项
                    int dstProdIdx = closedItem.productionIndex;

                    // 自发生成：非 # 的终结符
                    for (int la : lookaheads) {
                        if (la != DUMMY_LOOKAHEAD) {
                            spontaneous[targetState][dstProdIdx].insert(la);
                        }
                    }

                    // 传播：若集合中有 #
                    if (lookaheads.count(DUMMY_LOOKAHEAD)) {
                        propagation[{s, srcProdIdx}].push_back({targetState, dstProdIdx});
                    }
                }
            }

            // 处理闭包中的规约项（无后继符号）
            for (const auto& [closedItem, lookaheads] : closureResult) {
                if (!closedItem.isReduceItem(grammar)) continue;

                int reduceProdIdx = closedItem.productionIndex;

                for (int la : lookaheads) {
                    if (la != DUMMY_LOOKAHEAD) {
                        spontaneous[s][reduceProdIdx].insert(la);
                    }
                }

                if (lookaheads.count(DUMMY_LOOKAHEAD)) {
                    propagation[{s, srcProdIdx}].push_back({s, reduceProdIdx});
                }
            }
        }
    }

    // 特殊情况：初始内核项 S'→·S 自发生成 $
    // （在我们的文法中：Program → ·StmtList 在状态 0）
    if (!kernels[0].empty()) {
        const LR0Item& initialItem = *kernels[0].begin();
        int initialProdIdx = initialItem.productionIndex;
        auto eofIt = termNameToIdx.find("$");
        if (eofIt != termNameToIdx.end()) {
            spontaneous[0][initialProdIdx].insert(eofIt->second);
        }
    }

    // 步骤 3：初始化并迭代传播
    // 用自发生成的向前看符号初始化
    std::vector<std::unordered_map<int, std::set<int>>> lookaheads(NUM_STATES);
    for (int s = 0; s < NUM_STATES; s++) {
        for (const auto& [prodIdx, laSet] : spontaneous[s]) {
            for (int la : laSet) {
                lookaheads[s][prodIdx].insert(la);
            }
        }
    }

    // 迭代传播至不动点
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& [srcKey, dstList] : propagation) {
            int srcState = srcKey.first;
            int srcProdIdx = srcKey.second;
            const auto& srcLA = lookaheads[srcState][srcProdIdx];

            for (const auto& [dstState, dstProdIdx] : dstList) {
                for (int la : srcLA) {
                    if (lookaheads[dstState][dstProdIdx].insert(la).second) {
                        changed = true;
                    }
                }
            }
        }
    }

    // 步骤 4：转换为返回格式（仅保留规约项的前瞻）
    std::vector<std::unordered_map<int, std::set<int>>> result(NUM_STATES);
    for (int s = 0; s < NUM_STATES; s++) {
        for (const auto& [prodIdx, laSet] : lookaheads[s]) {
            // 检查该产生式在此状态是否确实是规约项
            bool isReduce = false;
            for (const LR0Item& item : kernels[s]) {
                if (item.productionIndex == prodIdx && item.isReduceItem(grammar)) {
                    isReduce = true;
                    break;
                }
            }
            // 同时检查非内核的规约项（由闭包引入的）
            if (!isReduce) {
                for (const LR0Item& item : collection.getItemSet(s).items) {
                    if (item.productionIndex == prodIdx && item.isReduceItem(grammar)) {
                        isReduce = true;
                        break;
                    }
                }
            }
            if (isReduce) {
                result[s][prodIdx] = laSet;
            }
        }
    }

    return result;
}

// 访问器
Action LALRTable::getAction(int state, int terminalIndex) const {
    if (state < 0 || state >= stateCount) {
        return Action(ActionType::ERROR, -1);
    }
    if (terminalIndex < 0 ||
        terminalIndex >= static_cast<int>(actionTable[state].size())) {
        return Action(ActionType::ERROR, -1);
    }
    return actionTable[state][terminalIndex];
}

int LALRTable::getGoto(int state, int nonTerminalIndex) const {
    if (state < 0 || state >= stateCount) return -1;
    if (nonTerminalIndex < 0 ||
        nonTerminalIndex >= static_cast<int>(gotoTable[state].size())) {
        return -1;
    }
    return gotoTable[state][nonTerminalIndex];
}

int LALRTable::getStateCount() const {
    return stateCount;
}


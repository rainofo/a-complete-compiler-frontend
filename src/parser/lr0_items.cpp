// lr0_items.cpp - LR(0) 项集族构造实现
// 构造步骤：
//   1. 拓展文法：添加新开始符号 S' 和产生式 S' → S
//   2. 初始项集 I0 = CLOSURE({ S' → ·S })
//   3. 对每个未处理的项集 I 和每个文法符号 X：
//      计算 GOTO(I, X)，若为非空且为新项集，加入族
//   4. 重复步骤 3 直到没有新项集产生

#include "lr0_items.h"
#include <queue>

// LR0Item 实现

LR0Item::LR0Item(int prodIdx, int dotPos) : productionIndex(prodIdx), dotPosition(dotPos) {}

bool LR0Item::operator==(const LR0Item& other) const {
    return productionIndex == other.productionIndex &&
           dotPosition == other.dotPosition;
}

bool LR0Item::operator<(const LR0Item& other) const {
    if (productionIndex != other.productionIndex) {
        return productionIndex < other.productionIndex;
    }
    return dotPosition < other.dotPosition;
}

// 获取点号后面的符号
const Symbol* LR0Item::getNextSymbol(const Grammar& grammar) const {
    if (productionIndex < 0) return nullptr;
    const auto& prod = grammar.getProductions()[productionIndex];
    if (dotPosition >= static_cast<int>(prod.rhs.size())) {
        return nullptr;                              // 规约项，没有下一符号
    }
    return &prod.rhs[dotPosition];
}

// 是否为规约项：点号在所有符号之后
bool LR0Item::isReduceItem(const Grammar& grammar) const {
    if (productionIndex < 0) return false;
    const auto& prod = grammar.getProductions()[productionIndex];
    return dotPosition >= static_cast<int>(prod.rhs.size());
}

std::size_t LR0ItemHash::operator()(const LR0Item& item) const {
    return std::hash<int>()(item.productionIndex) ^ (std::hash<int>()(item.dotPosition) << 1);
}

// LR0ItemSet 实现
LR0ItemSet::LR0ItemSet(int /*setId*/) {}

// 获取核心项（kernel items）：
//   初始项 S' → ·S 以及所有点号不在最左端的项
std::set<LR0Item> LR0ItemSet::getKernelItems(const Grammar& grammar) const {
    std::set<LR0Item> kernels;
    for (const auto& item : items) {
        // 规约项（点在最右）和点号不在最左的项是核心项
        if (item.dotPosition > 0 || item.isReduceItem(grammar)) {
            kernels.insert(item);
        }
        // 初始项 S' → ·S 也是核心项（dotPosition == 0 且 productionIndex == 0）
        if (item.productionIndex == 0 && item.dotPosition == 0) {
            kernels.insert(item);
        }
    }
    return kernels;
}

// LR0Collection 实现
LR0Collection::LR0Collection() {
}

// 构建规范 LR(0) 项集族
void LR0Collection::build(const Grammar& grammar) {
    itemSets.clear();
    std::set<LR0Item> initialItems;

    // 添加 S' → ·S
    Symbol startSym = grammar.getStartSymbol();
    auto startProductions = grammar.getProductionsOf(startSym);

    // 用第一个开始符号的产生式作为初始项
    for (int prodIdx : startProductions) {
        initialItems.insert(LR0Item(prodIdx, 0));    // 点号在最左端
    }

    // 计算初始闭包
    std::set<LR0Item> closure0 = closure(initialItems, grammar);

    // 创建 I0
    LR0ItemSet i0(0);
    i0.items = closure0;
    itemSets.push_back(i0);

    // 步骤 3：BFS 构建所有项集
    // 收集所有文法符号（用于 GOTO 遍历）
    std::vector<Symbol> allSymbols;
    for (const auto& t : grammar.getTerminals()) allSymbols.push_back(t);
    for (const auto& nt : grammar.getNonTerminals()) allSymbols.push_back(nt);

    // 计算唯一符号键
    int termCount = static_cast<int>(grammar.getTerminals().size());
    auto symKey = [termCount](const Symbol& s) -> int {
        return (s.type == SymbolType::TERMINAL) ? s.index : (termCount + s.index);
    };

    std::queue<int> workQueue;
    workQueue.push(0);                               // 从 I0 开始

    while (!workQueue.empty()) {
        int currentSetId = workQueue.front();
        workQueue.pop();

        // 对每个文法符号 X，计算 GOTO(I_current, X)
        for (const Symbol& X : allSymbols) {
            std::set<LR0Item> gotoResult = goTo(itemSets[currentSetId].items, X, grammar);

            if (gotoResult.empty()) continue;        // GOTO 结果为空，跳过

            // 检查是否产生新项集（与已有项集比较）
            int targetSetId = -1;
            for (size_t i = 0; i < itemSets.size(); i++) {
                if (itemSets[i].items == gotoResult) {
                    targetSetId = static_cast<int>(i);
                    break;
                }
            }

            if (targetSetId < 0) {
                // 新的项集，创建并加入队列
                targetSetId = static_cast<int>(itemSets.size());
                LR0ItemSet newSet(targetSetId);
                newSet.items = gotoResult;
                itemSets.push_back(newSet);
                workQueue.push(targetSetId);
            }

            // 设置 GOTO 转移
            itemSets[currentSetId].gotoTransitions[symKey(X)] = targetSetId;
        }
    }
}

// CLOSURE 函数
// 若 A → α·Bβ ∈ I，则对所有产生式 B → γ，将 B → ·γ 加入 I
std::set<LR0Item> LR0Collection::closure(const std::set<LR0Item>& items, const Grammar& grammar) {
    std::set<LR0Item> result = items;

    bool changed = true;
    while (changed) {
        changed = false;

        // 收集当前结果集中所有需要展开的非终结符
        std::set<LR0Item> toAdd;

        for (const auto& item : result) {
            const Symbol* nextSym = item.getNextSymbol(grammar);
            if (nextSym != nullptr && nextSym->type == SymbolType::NON_TERMINAL) {
                // 点号后是一个非终结符 B，需要将所有 B → γ 加入闭包
                auto prods = grammar.getProductionsOf(*nextSym);
                for (int prodIdx : prods) {
                    LR0Item newItem(prodIdx, 0);     // B → ·γ
                    if (result.find(newItem) == result.end()) {
                        toAdd.insert(newItem);
                    }
                }
            }
        }

        // 批量添加新项
        for (const auto& item : toAdd) {
            result.insert(item);
            changed = true;
        }
    }

    return result;
}

// GOTO 函数
std::set<LR0Item> LR0Collection::goTo(const std::set<LR0Item>& items, const Symbol& X, const Grammar& grammar) {
    std::set<LR0Item> kernel;

    for (const auto& item : items) {
        const Symbol* nextSym = item.getNextSymbol(grammar);
        if (nextSym != nullptr && *nextSym == X) {
            // 点号后恰好是符号 X，将点号右移一位
            LR0Item shiftedItem(item.productionIndex, item.dotPosition + 1);
            kernel.insert(shiftedItem);
        }
    }

    // 对 kernel 取闭包
    return closure(kernel, grammar);
}

// 访问器

int LR0Collection::size() const {
    return static_cast<int>(itemSets.size());
}

const LR0ItemSet& LR0Collection::getItemSet(int id) const {
    return itemSets[id];
}

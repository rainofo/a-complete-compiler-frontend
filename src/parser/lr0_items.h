// lr0_items.h - LR(0) 项集族构造
// 功能：构造 LR(0) 项 (Item) 和 LR(0) 项集族 (Canonical Collection)
// LR(0) 项 (Item)：一个带"点号"的产生式，如 A → α·β
//   点号表示"已经分析到的位置"，点号左边是已处理符号，右边是待处理符号
// 规范 LR(0) 项集族：
//   从初始项 S' → ·S 的闭包开始，对每个可能的转移符号
//   计算 GOTO 函数生成新项集，直到不再产生新项集
//   若 A → α·Bβ ∈ I，则对所有 B → γ，将 B → ·γ 加入 I
//   重复直到不再增大
//   对于 I 中所有形如 A → α·Xβ 的项，取 A → αX·β 的闭包

#ifndef LR0_ITEMS_H
#define LR0_ITEMS_H

#include "grammar.h"
#include <vector>
#include <set>
#include <string>
#include <unordered_map>

// LR(0) 项
// 例如 production index = 3 (E → E + T), dotPosition = 2 → E → E + · T
struct LR0Item {
    int productionIndex;                             // 产生式编号
    int dotPosition;                                 // 点号位置（0 = 最左，rhs.size() = 最右/规约项）

    LR0Item(int prodIdx, int dotPos);

    bool operator==(const LR0Item& other) const;
    bool operator<(const LR0Item& other) const;      // 用于 std::set

    // 获取点号后面的符号（如果存在），用于判断转移/规约
    // 返回 nullptr 表示没有下一个符号（规约项）
    const Symbol* getNextSymbol(const Grammar& grammar) const;

    // 是否为规约项（点号在最右端）
    bool isReduceItem(const Grammar& grammar) const;
};

struct LR0ItemHash {
    std::size_t operator()(const LR0Item& item) const;
};

// LR(0) 项集
struct LR0ItemSet {
    std::set<LR0Item> items;                         // 该项集中的所有 LR(0) 项
    // GOTO 转移：对于符号 X → 目标项集编号
    std::unordered_map<int, int> gotoTransitions;    // key = 符号 index, value = 目标项集编号

    LR0ItemSet(int setId);

    // 获取项集的"核心"（kernel items）：不含由闭包引入的项
    std::set<LR0Item> getKernelItems(const Grammar& grammar) const;
};

// 规范 LR(0) 项集族
class LR0Collection {
public:
    LR0Collection();

    // 为指定文法构建规范 LR(0) 项集族
    void build(const Grammar& grammar);

    // 获取项集总数
    int size() const;

    // 获取指定编号的项集
    const LR0ItemSet& getItemSet(int id) const;

private:
    std::vector<LR0ItemSet> itemSets;                // 所有项集

    // CLOSURE(I)
    std::set<LR0Item> closure(const std::set<LR0Item>& items, const Grammar& grammar);

    // GOTO(I, X)
    std::set<LR0Item> goTo(const std::set<LR0Item>& items, const Symbol& X, const Grammar& grammar);
};

#endif // LR0_ITEMS_H

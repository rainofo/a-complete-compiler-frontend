# A Complete Compiler Frontend

一个使用 C++17 和 Qt 实现的类 C 语言编译器前端。项目包含 DFA 词法分析、LALR(1) 语法分析、AST 构建、作用域符号表、语义检查、三地址码生成，以及带实时分析的图形界面。

## 功能概览

- **词法分析**：通过 Thompson 构造生成 NFA，使用子集构造生成 DFA，并在合并后执行状态最小化；支持最长匹配、双缓冲输入、注释和字符字面量。
- **语法分析**：定义 70 条类 C 文法产生式，构造 LR(0) 项集族，通过前瞻传播生成 LALR(1) Action/Goto 表。
- **AST 构建**：移进-规约分析过程中根据产生式规则生成抽象语法树。
- **语义分析**：使用作用域栈符号表，检查重复声明、未声明标识符、表达式类型、函数调用和返回类型。
- **三地址码**：从 AST 生成临时变量、标签、条件跳转、函数调用和返回指令。
- **图形界面**：基于 Qt 的代码编辑器、行号、语法高亮、错误面板，以及 Token、AST 和 TAC 视图。
- **后台分析**：编译流水线运行在工作线程中，输入停止 300 ms 后自动触发分析。

## 源语言范围

支持以下类型：

```text
int  float  char  void
```

支持以下语句和表达式：

- `if` / `else`
- `while`
- `for`
- `break`
- `return`
- 算术、关系、相等、逻辑和赋值运算
- 多参数函数定义、函数调用和递归

当前实现是类 C 语言子集，不支持数组、指针、结构体、预处理指令和标准库。

## 系统架构

```text
源代码
  │
  ▼
Lexer: NFA → DFA → 最小化 DFA → Token 流
  │
  ▼
Parser: LR(0) 项集族 → LALR(1) 分析表 → AST
  │
  ▼
Semantic Analyzer: 作用域符号表 + 类型检查
  │
  ▼
TAC Generator: AST → 三地址码
```

更详细的算法、数据结构和测试说明见 [技术设计文档](doc/design.md)。

## 环境要求

- Linux 或 WSL
- g++ 7.0 或更高版本
- GNU Make
- C++17
- Qt5 或 Qt6 开发库

Ubuntu/WSL 安装命令：

```bash
# Qt5
sudo apt install build-essential qtbase5-dev

# 或 Qt6
sudo apt install build-essential qt6-base-dev
```

Windows 用户建议在 VS Code 中通过 **WSL Remote** 打开项目。项目中的 Makefile 和现有构建产物面向 Linux，不适合直接使用 Windows MinGW 编译。

## 构建与运行

```bash
git clone <repository-url>
cd a-complete-compiler-frontend

make -j
make run
```

其他命令：

```bash
make clean                 # 删除 build/ 和 compiler
make QT_VERSION=6 -j       # 使用 Qt6
```

成功构建后可直接启动：

```bash
./compiler
```

## 在 VS Code 中运行

1. 安装 VS Code 的 WSL 和 C/C++ 扩展。
2. 使用 `WSL: Connect to WSL using Distro...` 连接 Ubuntu。
3. 打开项目根目录。
4. 按 `Ctrl+Shift+B` 执行默认构建任务。
5. 在终端运行 `make run`，或使用 `./compiler`。

项目已经提供 [VS Code 构建任务](.vscode/tasks.json)和 [C/C++ 配置](.vscode/c_cpp_properties.json)。

## 项目结构

```text
.
├── README.md
├── Makefile
├── src/
│   ├── main.cpp
│   ├── lexer/
│   ├── parser/
│   ├── semantic/
│   ├── codegen/
│   └── gui/
├── tests/
│   ├── README.md
│   └── test_cases/
│       ├── small.c
│       ├── medium.c
│       ├── large.c
│       └── errors.c
└── doc/
    ├── design.md
    └── images/
```

## 测试

目前提供四组手动测试程序：

- `small.c`：基础控制流、函数调用、递归和逻辑表达式。
- `medium.c`：嵌套控制流、浮点、字符和 `void` 函数。
- `large.c`：较大规模的组合函数与控制流测试。
- `errors.c`：重复声明、未声明变量、参数数量错误、返回类型错误和非法 `break`。

测试目前通过 GUI 加载文件或粘贴源码执行，还没有自动化测试脚本和基准输出。具体说明见 [tests/README.md](tests/README.md)。

## 已知限制

以下问题在当前源码中保留，尚未修复：

1. `parser.cpp` 中 `PrimaryExpr → ( Expr )` 附近的 AST 规则编号存在错位，括号表达式可能被错误地构造成左括号占位节点。
2. `break` 虽然能通过语法和语义检查，但 `TacGenerator` 尚未为它生成跳转标签和 `goto` 指令。
3. DFA 最小化采用反复划分细化法，能够生成等价的最小化结果，但不是标准 Hopcroft 队列算法。
4. LALR 表构造在 SHIFT/REDUCE 冲突时直接保留 SHIFT，没有显式报告冲突。
5. 语义分析没有真正跟踪变量的初始化状态，因此文档中提到的未初始化变量警告尚未实现。
6. `for` 文法当前要求初始化、条件和更新三部分都存在。
7. 测试用例暂时没有自动化预期结果，性能数据也不会在每次修改后自动更新。
8. `parser.cpp` 中部分 `ASTRule` 聚合初始化会产生 `-Wmissing-field-initializers` 警告，但不影响当前构建。

## 界面截图

![编译器前端主界面](doc/images/small.png)

其他界面视图：

- [Token 列表](doc/images/Tokens.png)
- [AST 视图](doc/images/AST.png)
- [三地址码](doc/images/TAC.png)
- [错误诊断](doc/images/error.png)
- [中等规模测试](doc/images/medium.png)
- [大规模测试](doc/images/large.png)

## 参考资料

- Alfred V. Aho, Monica S. Lam, Ravi Sethi, Jeffrey D. Ullman. *Compilers: Principles, Techniques, and Tools (Second Edition)*. Pearson, 2006.

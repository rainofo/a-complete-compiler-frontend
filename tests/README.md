# 测试用例说明

当前测试通过图形界面加载或粘贴源码执行，尚未提供自动化测试运行器和预期输出文件。

| 文件 | 用途 |
|------|------|
| `test_cases/small.c` | 基础函数、递归、分支和循环 |
| `test_cases/medium.c` | 嵌套控制流、浮点、字符和 `void` 函数 |
| `test_cases/large.c` | 较大规模的组合程序 |
| `test_cases/errors.c` | 语义错误检测 |

## 手动测试

1. 启动编译器：

   ```bash
   make run
   ```

2. 从界面打开 `tests/test_cases` 中的文件。
3. 检查 Output/Errors、Tokens、AST View 和 Three-Address Code 面板。
4. `errors.c` 应当产生重复声明、未声明标识符、参数数量和类型错误、非法返回以及循环外 `break` 等诊断。

## 尚未覆盖

- 自动比较 Token、AST、错误列表和 TAC 的预期输出。
- 回归测试脚本。
- GitHub Actions 或其他持续集成配置。
- 当前版本中括号表达式 AST 规则和 `break` TAC 的已知缺陷。

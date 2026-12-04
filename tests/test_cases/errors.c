// 错误示例
// 1. 变量重复声明
int testRedeclare(int n) {
    int x;
    int x;
    return n;
}

// 2. 使用未声明的标识符
int testUndeclared(int n) {
    int a;
    a = b;
    return a;
}

// 3. 函数实参数量不匹配
int add(int a, int b) {
    return a + b;
}

int testArgCount() {
    int x;
    x = add(1);
    x = add(1, 2, 3);
    return x;
}

// 4. 调用未声明的函数
int testUndeclaredFunc() {
    int x;
    x = foo(10);
    return x;
}

// 5. 把变量当函数调用
int testVarAsFunc() {
    int x;
    x = 5;
    x = x(10);
    return x;
}

// 6. void 函数有返回值
void testVoidReturn() {
    return 0;
}

// 7. 非 void 函数 return 不带值
int testBareReturn() {
    int x;
    x = 10;
    return;
}

// 8. break 不在循环内
int testBreakOutside() {
    int x;
    x = 0;
    if (x > 0) {
        break;
    }
    return x;
}
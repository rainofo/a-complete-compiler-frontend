// 小规模测试 (~100 lines)
// 涵盖：变量声明、if/else、while、for、break、函数调用、递归、逻辑运算符

int globalX;
int globalY;

int max2(int a, int b) {
    if (a > b) {
        return a;
    }
    return b;
}

int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int fibonacci(int n) {
    int a;
    int b;
    int temp;
    int i;

    if (n <= 0) {
        return 0;
    }
    if (n == 1) {
        return 1;
    }

    a = 0;
    b = 1;
    i = 2;
    while (i <= n) {
        temp = a + b;
        a = b;
        b = temp;
        i = i + 1;
    }
    return b;
}

int isEven(int x) {
    if (x % 2 == 0) {
        return 1;
    }
    return 0;
}

int sumRange(int start, int end) {
    int sum;
    int i;
    sum = 0;
    i = start;
    while (i <= end) {
        sum = sum + i;
        i = i + 1;
    }
    return sum;
}

int compute(int x, int y, int z) {
    int result;
    int temp;

    temp = max2(x, y);
    temp = temp + z;

    if (temp > 100) {
        if (isEven(temp)) {
            result = temp / 2;
        } else {
            result = temp - 1;
        }
    } else {
        result = temp * 2;
    }

    return result;
}

int main() {
    int a;
    int b;
    int c;
    int result;
    float f;
    char ch;

    a = 10;
    b = 25;
    c = 7;
    f = 3.14;
    ch = 'A';
    globalX = 100;
    globalY = 200;

    result = max2(a, b);

    result = factorial(5);

    result = fibonacci(10);

    result = sumRange(1, 10);

    result = compute(a, b, c);

    if (result > 50 && a > 0) {
        globalX = globalX + 1;
    }

    if (isEven(b) || isEven(c)) {
        globalY = globalY + 10;
    }

    if (!isEven(result)) {
        globalX = globalX - 1;
    }

    for (a = 0; a < 10; a = a + 1) {
        b = b + a;
        if (b > 50) {
            break;
        }
    }

    return result;
}

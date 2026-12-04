// 中规模测试 (~500 lines)
// 涵盖全部语言特性：控制流嵌套、逻辑表达式、递归与迭代、浮点/字符运算、void函数

int globalCount;
float globalValue;
char globalFlag;

// 基础函数

int add(int a, int b) {
    return a + b;
}

int sub(int a, int b) {
    return a - b;
}

int mul(int a, int b) {
    int i;
    int r;
    r = 0;
    i = 0;
    while (i < b) {
        r = r + a;
        i = i + 1;
    }
    return r;
}

int divide(int a, int b) {
    int q;
    q = 0;
    while (a >= b) {
        a = a - b;
        q = q + 1;
    }
    return q;
}

int mod(int a, int b) {
    while (a >= b) {
        a = a - b;
    }
    return a;
}

int max2(int a, int b) {
    if (a > b) {
        return a;
    }
    return b;
}

int min2(int a, int b) {
    if (a < b) {
        return a;
    }
    return b;
}

int absVal(int x) {
    if (x < 0) {
        return 0 - x;
    }
    return x;
}

// 递归函数

int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int fibonacci(int n) {
    if (n <= 0) {
        return 0;
    }
    if (n == 1) {
        return 1;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int gcd(int a, int b) {
    if (b == 0) {
        return a;
    }
    return gcd(b, mod(a, b));
}

int power(int base, int exp) {
    if (exp == 0) {
        return 1;
    }
    return base * power(base, exp - 1);
}

// 迭代算法

int sumToN(int n) {
    int sum;
    int i;
    sum = 0;
    i = 1;
    while (i <= n) {
        sum = sum + i;
        i = i + 1;
    }
    return sum;
}

int countDigits(int n) {
    int count;
    count = 0;
    if (n == 0) {
        return 1;
    }
    while (n > 0) {
        n = n / 10;
        count = count + 1;
    }
    return count;
}

int reverseNumber(int n) {
    int rev;
    rev = 0;
    while (n > 0) {
        rev = rev * 10 + mod(n, 10);
        n = n / 10;
    }
    return rev;
}

int isPalindrome(int n) {
    int rev;
    rev = reverseNumber(n);
    if (n == rev) {
        return 1;
    }
    return 0;
}

int isEven(int x) {
    if (mod(x, 2) == 0) {
        return 1;
    }
    return 0;
}

int isPrime(int n) {
    int i;
    if (n <= 1) {
        return 0;
    }
    if (n == 2) {
        return 1;
    }
    if (isEven(n)) {
        return 0;
    }
    i = 3;
    while (i * i <= n) {
        if (mod(n, i) == 0) {
            return 0;
        }
        i = i + 2;
    }
    return 1;
}

// 嵌套控制流

int nestedLoops(int n) {
    int i;
    int j;
    int sum;
    sum = 0;
    i = 0;
    while (i < n) {
        j = 0;
        while (j < n) {
            if (i == j) {
                sum = sum + i;
            }
            if (i > j) {
                sum = sum + 1;
            }
            j = j + 1;
        }
        i = i + 1;
    }
    return sum;
}

int conditionalChain(int a, int b, int c, int d) {
    if (a > b && c > d) {
        return 1;
    }
    if (a > b || c > d) {
        if (a > c && b > d) {
            return 2;
        }
        if (!(a < d) || b != c) {
            return 3;
        }
        return 4;
    }
    if (a <= b && c <= d) {
        if (a == c || b == d) {
            return 5;
        }
        if (a != d && b != c) {
            return 6;
        }
        return 7;
    }
    return 0;
}

int logicTest(int a, int b, int c) {
    int result;
    result = 0;

    if (a > 0 && b > 0 && c > 0) {
        result = result + 1;
    }
    if (a < 0 || b < 0 || c < 0) {
        result = result + 2;
    }
    if (!(a == 0) && !(b == 0)) {
        result = result + 4;
    }
    if ((a > b && b > c) || (c > b && b > a)) {
        result = result + 8;
    }
    if (a == b && b == c) {
        result = result + 16;
    }
    return result;
}

int deepNesting(int a, int b, int c) {
    if (a > 0) {
        if (b > 0) {
            if (c > 0) {
                while (a > 0) {
                    a = a - 1;
                    if (a == 5) {
                        break;
                    }
                }
                return a + b + c;
            }
            while (b > 0) {
                while (c < 10) {
                    c = c + 1;
                    if (c == b) {
                        break;
                    }
                }
                b = b - 1;
            }
            return b + c;
        }
        return a;
    }
    return 0;
}

// for 循环与 break

int sumWithFor(int n) {
    int sum;
    int i;
    sum = 0;
    for (i = 0; i <= n; i = i + 1) {
        sum = sum + i;
        if (sum > 1000) {
            break;
        }
    }
    return sum;
}

int nestedBreak(int limit) {
    int i;
    int j;
    int sum;
    sum = 0;
    for (i = 0; i < limit; i = i + 1) {
        for (j = 0; j < limit; j = j + 1) {
            sum = sum + i + j;
            if (sum > 1000) {
                break;
            }
        }
        if (sum > 1000) {
            break;
        }
    }
    return sum;
}

// 表达式求值

int expressionTest(int x, int y) {
    int a;
    int b;
    int c;
    int d;
    a = x + y * 2;
    b = (x + y) * 2;
    c = x * y + x / (y + 1) - mod(x, 3);
    d = max2(a, b);
    if (a > b && c < d || a == b) {
        return a + b + c + d;
    }
    return d;
}

int classifyTriangle(int x, int y, int z) {
    if (x <= 0 || y <= 0 || z <= 0) {
        return -1;
    }
    if (x + y <= z || x + z <= y || y + z <= x) {
        return 0;
    }
    if (x == y && y == z) {
        return 3;
    }
    if (x == y || y == z || x == z) {
        return 2;
    }
    return 1;
}

// 浮点与字符

float floatCalc(float x, float y) {
    float result;
    result = x + y;
    if (x > y) {
        result = x - y;
    }
    return result;
}

int charTest(char c) {
    if (c == 'A') {
        return 1;
    }
    if (c == 'Z') {
        return 26;
    }
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 1;
    }
    return 0;
}

// void 函数

void earlyReturn(int x) {
    int i;
    if (x <= 0) {
        return;
    }
    i = 0;
    while (i < x) {
        if (i == x / 2) {
            return;
        }
        i = i + 1;
    }
}

void processData(int size) {
    int i;
    int val;
    i = 0;
    while (i < size) {
        val = i * i;
        if (isEven(i)) {
            if (isPrime(i)) {
                globalCount = globalCount + val;
            }
            globalCount = globalCount + i;
        } else {
            if (val % 3 == 0) {
                globalCount = globalCount + val;
            }
        }
        i = i + 1;
    }
}

// 组合计算

int calculate(int x, int y, int z) {
    int a;
    int b;
    int c;
    int result;

    a = add(x, y);
    b = mul(a, z);
    c = sub(b, x);

    if (c > 100) {
        if (isPrime(c)) {
            result = c + factorial(mod(c, 5));
        } else {
            result = c - sumToN(mod(c, 10));
        }
    } else {
        if (isEven(c) || c < 0) {
            result = mul(c, 2);
        } else {
            result = divide(c, 2);
        }
    }

    return result;
}

// main

int main() {
    int a;
    int b;
    int c;
    int result;
    float x;
    float y;
    char ch;

    a = 12;
    b = 8;
    c = 15;
    x = 3.5;
    y = 2.5;
    ch = 'X';
    globalCount = 0;
    globalValue = 1.0;
    globalFlag = 'G';

    result = add(a, b);
    result = sub(c, a);
    result = mul(a, b);
    result = divide(c, b);
    result = mod(c, a);

    result = max2(a, b);
    result = min2(a, b);
    result = absVal(0 - a);

    result = factorial(6);
    result = fibonacci(8);
    result = gcd(a, c);
    result = power(2, 5);

    result = sumToN(20);
    result = countDigits(12345);
    result = reverseNumber(1234);
    result = isPalindrome(121);
    result = isEven(17);
    result = isPrime(17);
    result = isPrime(100);

    result = nestedLoops(5);
    result = conditionalChain(1, 2, 3, 4);
    result = logicTest(1, -1, 2);
    result = deepNesting(3, 5, 7);

    result = sumWithFor(30);
    result = nestedBreak(20);

    result = expressionTest(3, 7);
    result = classifyTriangle(3, 4, 5);
    result = classifyTriangle(5, 5, 8);
    result = classifyTriangle(5, 5, 5);

    x = floatCalc(x, y);
    result = charTest('A');
    result = charTest('m');

    earlyReturn(10);
    processData(20);

    result = calculate(a, b, c);

    for (a = 0; a < 5; a = a + 1) {
        for (b = 0; b < 3; b = b + 1) {
            c = c + a * b;
            if (c > 200) {
                break;
            }
        }
        if (c > 200) {
            break;
        }
    }

    return result;
}

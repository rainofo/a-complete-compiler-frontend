// 大规模测试 (~2000 lines)

int globalCounter;
int globalAccum;
float globalFloat;
char globalChar;
int globalFlag;
int globalIndex;
int globalMax;
int globalMin;
int globalSum;
int globalProduct;

int add2(int a, int b) {
    return a + b;
}

int add3(int a, int b, int c) {
    return a + b + c;
}

int add4(int a, int b, int c, int d) {
    int t1;
    int t2;
    t1 = a + b;
    t2 = c + d;
    return t1 + t2;
}

int sub2(int a, int b) {
    return a - b;
}

int sub3(int a, int b, int c) {
    return a - b - c;
}

int mul2(int a, int b) {
    return a * b;
}

int mul3(int a, int b, int c) {
    return a * b * c;
}

int div2(int a, int b) {
    return a / b;
}

int mod2(int a, int b) {
    return a % b;
}

int negate(int x) {
    return 0 - x;
}

int absValue(int x) {
    if (x < 0) {
        return 0 - x;
    }
    return x;
}

int max2(int a, int b) {
    if (a > b) {
        return a;
    }
    return b;
}

int max3(int a, int b, int c) {
    int m;
    m = a;
    if (b > m) {
        m = b;
    }
    if (c > m) {
        m = c;
    }
    return m;
}

int max4(int a, int b, int c, int d) {
    int m1;
    int m2;
    m1 = max2(a, b);
    m2 = max2(c, d);
    return max2(m1, m2);
}

int min2(int a, int b) {
    if (a < b) {
        return a;
    }
    return b;
}

int min3(int a, int b, int c) {
    int m;
    m = a;
    if (b < m) {
        m = b;
    }
    if (c < m) {
        m = c;
    }
    return m;
}

int min4(int a, int b, int c, int d) {
    int m1;
    int m2;
    m1 = min2(a, b);
    m2 = min2(c, d);
    return min2(m1, m2);
}

int clamp(int val, int lo, int hi) {
    if (val < lo) {
        return lo;
    }
    if (val > hi) {
        return hi;
    }
    return val;
}

int sign(int x) {
    if (x > 0) {
        return 1;
    }
    if (x < 0) {
        return -1;
    }
    return 0;
}

int isEven(int x) {
    if (x % 2 == 0) {
        return 1;
    }
    return 0;
}

int isOdd(int x) {
    if (x % 2 != 0) {
        return 1;
    }
    return 0;
}

int isPositive(int x) {
    if (x > 0) {
        return 1;
    }
    return 0;
}

int isNegative(int x) {
    if (x < 0) {
        return 1;
    }
    return 0;
}

int isZero(int x) {
    if (x == 0) {
        return 1;
    }
    return 0;
}

int isNonZero(int x) {
    if (x != 0) {
        return 1;
    }
    return 0;
}

int isDivisibleBy(int n, int d) {
    if (n % d == 0) {
        return 1;
    }
    return 0;
}

int inRange(int x, int lo, int hi) {
    if (x >= lo && x <= hi) {
        return 1;
    }
    return 0;
}

int isLeapYear(int year) {
    if (year % 400 == 0) {
        return 1;
    }
    if (year % 100 == 0) {
        return 0;
    }
    if (year % 4 == 0) {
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
    if (n == 3) {
        return 1;
    }
    if (isEven(n)) {
        return 0;
    }
    i = 3;
    while (i * i <= n) {
        if (n % i == 0) {
            return 0;
        }
        i = i + 2;
    }
    return 1;
}

int countPrimes(int start, int end) {
    int count;
    int i;
    count = 0;
    i = start;
    while (i <= end) {
        if (isPrime(i)) {
            count = count + 1;
        }
        i = i + 1;
    }
    return count;
}

int nthPrime(int n) {
    int count;
    int candidate;
    count = 0;
    candidate = 2;
    while (count < n) {
        if (isPrime(candidate)) {
            count = count + 1;
            if (count == n) {
                return candidate;
            }
        }
        candidate = candidate + 1;
    }
    return -1;
}

int sumPrimes(int start, int end) {
    int sum;
    int i;
    sum = 0;
    i = start;
    while (i <= end) {
        if (isPrime(i)) {
            sum = sum + i;
        }
        i = i + 1;
    }
    return sum;
}

int largestPrimeFactor(int n) {
    int factor;
    int max;
    max = 1;
    factor = 2;
    while (factor * factor <= n) {
        if (n % factor == 0) {
            if (isPrime(factor)) {
                max = factor;
            }
            n = n / factor;
        } else {
            factor = factor + 1;
        }
    }
    if (n > 1 && isPrime(n)) {
        max = n;
    }
    return max;
}

int gcd(int a, int b) {
    if (b == 0) {
        return a;
    }
    return gcd(b, a % b);
}

int lcm(int a, int b) {
    return a / gcd(a, b) * b;
}

int gcd3(int a, int b, int c) {
    int d;
    d = gcd(a, b);
    return gcd(d, c);
}

int lcm3(int a, int b, int c) {
    int d;
    d = lcm(a, b);
    return lcm(d, c);
}

int countDivisors(int n) {
    int count;
    int i;
    count = 0;
    i = 1;
    while (i <= n) {
        if (n % i == 0) {
            count = count + 1;
        }
        i = i + 1;
    }
    return count;
}

int sumDivisors(int n) {
    int sum;
    int i;
    sum = 0;
    i = 1;
    while (i < n) {
        if (n % i == 0) {
            sum = sum + i;
        }
        i = i + 1;
    }
    return sum;
}

int isPerfectNumber(int n) {
    int sum;
    sum = sumDivisors(n);
    if (sum == n) {
        return 1;
    }
    return 0;
}

int isAbundantNumber(int n) {
    int sum;
    sum = sumDivisors(n);
    if (sum > n) {
        return 1;
    }
    return 0;
}

int isDeficientNumber(int n) {
    int sum;
    sum = sumDivisors(n);
    if (sum < n) {
        return 1;
    }
    return 0;
}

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

int ackermann(int m, int n) {
    if (m == 0) {
        return n + 1;
    }
    if (n == 0) {
        return ackermann(m - 1, 1);
    }
    return ackermann(m - 1, ackermann(m, n - 1));
}

int power(int base, int exp) {
    if (exp == 0) {
        return 1;
    }
    return base * power(base, exp - 1);
}

int sumRecursive(int n) {
    if (n <= 1) {
        return n;
    }
    return n + sumRecursive(n - 1);
}

int productRecursive(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * productRecursive(n - 1);
}

int binomialCoeff(int n, int k) {
    if (k == 0 || k == n) {
        return 1;
    }
    return binomialCoeff(n - 1, k - 1) + binomialCoeff(n - 1, k);
}

int tribonacci(int n) {
    if (n <= 0) {
        return 0;
    }
    if (n == 1) {
        return 0;
    }
    if (n == 2) {
        return 1;
    }
    return tribonacci(n - 1) + tribonacci(n - 2) + tribonacci(n - 3);
}

int digitalRoot(int n) {
    if (n < 10 && n >= 0) {
        return n;
    }
    return digitalRoot(n / 10 + n % 10);
}

int sumToN(int n) {
    int sum;
    int i;
    sum = 0;
    for (i = 1; i <= n; i = i + 1) {
        sum = sum + i;
    }
    return sum;
}

int sumSquares(int n) {
    int sum;
    int i;
    sum = 0;
    i = 1;
    while (i <= n) {
        sum = sum + i * i;
        i = i + 1;
    }
    return sum;
}

int sumCubes(int n) {
    int sum;
    int i;
    sum = 0;
    i = 1;
    while (i <= n) {
        sum = sum + i * i * i;
        i = i + 1;
    }
    return sum;
}

int productRange(int start, int end) {
    int prod;
    int i;
    prod = 1;
    for (i = start; i <= end; i = i + 1) {
        prod = prod * i;
    }
    return prod;
}

int sumRange(int start, int end) {
    int sum;
    int i;
    sum = 0;
    for (i = start; i <= end; i = i + 1) {
        sum = sum + i;
    }
    return sum;
}

int countDigits(int n) {
    int count;
    count = 0;
    if (n == 0) {
        return 1;
    }
    if (n < 0) {
        n = 0 - n;
    }
    while (n > 0) {
        n = n / 10;
        count = count + 1;
    }
    return count;
}

int reverseNumber(int n) {
    int rev;
    int sign;
    rev = 0;
    sign = 1;
    if (n < 0) {
        sign = -1;
        n = 0 - n;
    }
    while (n > 0) {
        rev = rev * 10 + n % 10;
        n = n / 10;
    }
    return sign * rev;
}

int isPalindrome(int n) {
    int rev;
    rev = reverseNumber(n);
    if (rev == n) {
        return 1;
    }
    return 0;
}

int powerIter(int base, int exp) {
    int result;
    int i;
    result = 1;
    i = 0;
    while (i < exp) {
        result = result * base;
        i = i + 1;
    }
    return result;
}

int fastPower(int base, int exp) {
    int result;
    result = 1;
    while (exp > 0) {
        if (exp % 2 == 1) {
            result = result * base;
        }
        base = base * base;
        exp = exp / 2;
    }
    return result;
}

int sqrtFloor(int n) {
    int x;
    x = 0;
    while (x * x <= n) {
        x = x + 1;
    }
    return x - 1;
}

int isSquare(int n) {
    int s;
    s = sqrtFloor(n);
    if (s * s == n) {
        return 1;
    }
    return 0;
}

int triangularNumber(int n) {
    int i;
    int sum;
    sum = 0;
    for (i = 1; i <= n; i = i + 1) {
        sum = sum + i;
    }
    return sum;
}

int collatzSteps(int n) {
    int steps;
    steps = 0;
    while (n != 1) {
        if (n % 2 == 0) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        steps = steps + 1;
    }
    return steps;
}

int collatzMax(int n) {
    int max;
    max = n;
    while (n != 1) {
        if (n % 2 == 0) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        if (n > max) {
            max = n;
        }
    }
    return max;
}

int nestedForLoops(int n) {
    int i;
    int j;
    int k;
    int sum;
    sum = 0;
    for (i = 0; i < n; i = i + 1) {
        for (j = 0; j < n; j = j + 1) {
            for (k = 0; k < n; k = k + 1) {
                sum = sum + i * j * k;
                if (sum > 10000) {
                    break;
                }
            }
            if (sum > 10000) {
                break;
            }
        }
        if (sum > 10000) {
            break;
        }
    }
    return sum;
}

int nestedWhileLoops(int n) {
    int i;
    int j;
    int count;
    count = 0;
    i = 0;
    while (i < n) {
        j = 0;
        while (j < i) {
            count = count + 1;
            j = j + 1;
        }
        i = i + 1;
    }
    return count;
}

int mixedLoops(int n) {
    int i;
    int j;
    int sum;
    sum = 0;
    for (i = 0; i < n; i = i + 1) {
        j = i;
        while (j > 0) {
            sum = sum + j;
            j = j - 1;
        }
    }
    return sum;
}

int nestedIfElse(int a, int b, int c) {
    if (a > 0) {
        if (b > 0) {
            if (c > 0) {
                return 111;
            }
            return 110;
        }
        if (c > 0) {
            return 101;
        }
        return 100;
    }
    if (b > 0) {
        if (c > 0) {
            return 11;
        }
        return 10;
    }
    if (c > 0) {
        return 1;
    }
    return 0;
}

int pyramidSum(int n) {
    int i;
    int j;
    int sum;
    sum = 0;
    i = 1;
    while (i <= n) {
        j = 1;
        while (j <= i) {
            sum = sum + j;
            j = j + 1;
        }
        i = i + 1;
    }
    return sum;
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

int gradeToLetter(int score) {
    if (score >= 90) {
        return 'A';
    }
    if (score >= 80) {
        return 'B';
    }
    if (score >= 70) {
        return 'C';
    }
    if (score >= 60) {
        return 'D';
    }
    return 'F';
}

int daysInMonth(int month, int year) {
    if (month == 2) {
        if (isLeapYear(year)) {
            return 29;
        }
        return 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        return 30;
    }
    return 31;
}

int isVowel(char ch) {
    if (ch == 'a' || ch == 'e' || ch == 'i' || ch == 'o' || ch == 'u') {
        return 1;
    }
    if (ch == 'A' || ch == 'E' || ch == 'I' || ch == 'O' || ch == 'U') {
        return 1;
    }
    return 0;
}

int isConsonant(char ch) {
    if (isVowel(ch)) {
        return 0;
    }
    if (ch >= 'a' && ch <= 'z') {
        return 1;
    }
    if (ch >= 'A' && ch <= 'Z') {
        return 1;
    }
    return 0;
}

char toUpperCase(char ch) {
    if (ch >= 'a' && ch <= 'z') {
        return ch - 'a' + 'A';
    }
    return ch;
}

char toLowerCase(char ch) {
    if (ch >= 'A' && ch <= 'Z') {
        return ch - 'A' + 'a';
    }
    return ch;
}

int logicCombinations(int a, int b, int c, int d) {
    int score;
    score = 0;

    if (a > 0 && b > 0 && c > 0 && d > 0) {
        score = score + 1;
    }
    if (a < 0 || b < 0 || c < 0 || d < 0) {
        score = score + 2;
    }
    if (!(a == 0) && b > 0) {
        score = score + 4;
    }
    if ((a > b && c > d) || (a < b && c < d)) {
        score = score + 8;
    }
    if (a == b && c == d) {
        score = score + 16;
    }
    if (a != b || c != d) {
        score = score + 32;
    }
    if (a >= 0 && b >= 0 && !(c < 0) && !(d < 0)) {
        score = score + 64;
    }
    if ((a > 0 || b > 0) && (c > 0 || d > 0)) {
        score = score + 128;
    }

    return score;
}

int exprTest1(int x, int y) {
    return x + y * 2 - x / 3 + x % 5;
}

int exprTest2(int a, int b, int c) {
    return a * b + c * a - b / (a + 1);
}

int exprTest3(int x, int y, int z) {
    return x + y + z * x - y / (z + 1) + x % (y + 1);
}

int exprTest4(int a, int b) {
    return a * a + 2 * a * b + b * b;
}

int exprTest5(int a, int b, int c, int d) {
    return a * b + c * d - a * c + b * d;
}

int exprTest6(int x) {
    return x * x * x + 3 * x * x + 3 * x + 1;
}

int logicalExprTest1(int a, int b, int c) {
    int result;
    result = 0;
    if (a > 0 && b > 0 && c > 0) {
        result = 1;
    }
    if (a < 0 || b < 0 || c < 0) {
        result = result * 10 + 2;
    }
    if (!(a == 0) && b != 0) {
        result = result * 10 + 3;
    }
    return result;
}

int logicalExprTest2(int x, int y) {
    if (x > 0 && (y > 0 || y == 0)) {
        return 1;
    }
    if (x < 0 || (y < 0 && x != y)) {
        return 2;
    }
    if (!(x == y) && !(x == 0) && !(y == 0)) {
        return 3;
    }
    return 4;
}

int compareChain(int a, int b, int c) {
    if (a < b && b < c) {
        return 1;
    }
    if (a > b && b > c) {
        return 2;
    }
    if (a == b && b == c) {
        return 3;
    }
    if (a != b && b != c && a != c) {
        return 4;
    }
    return 0;
}

int compose2(int x) {
    return add2(x, mul2(x, x));
}

int compose3(int x) {
    int a;
    int b;
    a = max2(x, 10);
    b = min2(x, 20);
    return add2(a, b);
}

int pipeline1(int x) {
    int y;
    y = absValue(x);
    y = sumToN(y);
    y = factorial(y % 6);
    return y;
}

int pipeline2(int a, int b, int c) {
    int m;
    int s;
    int p;
    m = max3(a, b, c);
    s = sumRange(a, b);
    p = isPrime(m);
    return m + s + p;
}

int pipeline3(int n) {
    int r;
    int c;
    r = reverseNumber(n);
    c = countDigits(n);
    if (isPalindrome(n)) {
        return r * c;
    }
    return r + c;
}

int findFirstEven(int start, int end) {
    int i;
    i = start;
    while (i <= end) {
        if (isEven(i)) {
            return i;
        }
        i = i + 1;
    }
    return -1;
}

int searchInRange(int target, int lo, int hi) {
    int i;
    i = lo;
    while (i <= hi) {
        if (i == target) {
            return i;
        }
        i = i + 1;
    }
    return -1;
}

int sumUntilNegative(int a, int b, int c, int d) {
    int sum;
    sum = 0;

    if (a < 0) {
        return sum;
    }
    sum = sum + a;

    if (b < 0) {
        return sum;
    }
    sum = sum + b;

    if (c < 0) {
        return sum;
    }
    sum = sum + c;

    if (d < 0) {
        return sum;
    }
    sum = sum + d;

    return sum;
}

int forLoopWithBreak(int n) {
    int i;
    int sum;
    sum = 0;
    for (i = 0; i < n; i = i + 1) {
        sum = sum + i;
        if (sum > 500) {
            break;
        }
    }
    return sum;
}

int nestedBreak1(int n) {
    int i;
    int j;
    int sum;
    sum = 0;
    for (i = 0; i < n; i = i + 1) {
        for (j = 0; j < n; j = j + 1) {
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

int nestedBreak2(int limit) {
    int i;
    int j;
    int k;
    int count;
    count = 0;
    i = 0;
    while (i < limit) {
        j = 0;
        while (j < limit) {
            k = 0;
            while (k < limit) {
                count = count + 1;
                if (count >= 500) {
                    break;
                }
                k = k + 1;
            }
            if (count >= 500) {
                break;
            }
            j = j + 1;
        }
        if (count >= 500) {
            break;
        }
        i = i + 1;
    }
    return count;
}

void resetGlobals() {
    globalCounter = 0;
    globalAccum = 0;
    globalFloat = 0.0;
    globalChar = ' ';
    globalFlag = 0;
    globalIndex = 0;
    globalMax = 0;
    globalMin = 0;
    globalSum = 0;
    globalProduct = 1;
}

void incrementCounter(int n) {
    int i;
    i = 0;
    while (i < n) {
        globalCounter = globalCounter + 1;
        i = i + 1;
    }
}

void accumulateRange(int start, int end) {
    int i;
    for (i = start; i <= end; i = i + 1) {
        globalAccum = globalAccum + i;
        if (globalAccum > 10000) {
            globalAccum = 10000;
            return;
        }
    }
}

void setGlobalChar(char c) {
    globalChar = c;
}

void setGlobalFloat(float f) {
    globalFloat = f;
}

void toggleFlag() {
    if (globalFlag == 0) {
        globalFlag = 1;
        return;
    }
    globalFlag = 0;
}

void updateMinMax(int val) {
    if (val < globalMin) {
        globalMin = val;
    }
    if (val > globalMax) {
        globalMax = val;
    }
}

void processBatch(int a, int b, int c, int d) {
    updateMinMax(a);
    updateMinMax(b);
    updateMinMax(c);
    updateMinMax(d);
    globalSum = a + b + c + d;
    globalProduct = a * b * c * d;
}

int getGlobalCounter() {
    return globalCounter;
}

int getGlobalAccum() {
    return globalAccum;
}

float getGlobalFloat() {
    return globalFloat;
}

char getGlobalChar() {
    return globalChar;
}

int sumOfPrimes(int n) {
    int sum;
    int i;
    sum = 0;
    i = 2;
    while (i <= n) {
        if (isPrime(i)) {
            sum = sum + i;
        }
        i = i + 1;
    }
    return sum;
}

int productOfPrimes(int n) {
    int prod;
    int i;
    prod = 1;
    i = 2;
    while (i <= n) {
        if (isPrime(i)) {
            prod = prod * i;
        }
        i = i + 1;
    }
    return prod;
}

int countPerfectNumbers(int start, int end) {
    int count;
    int i;
    count = 0;
    i = start;
    while (i <= end) {
        if (isPerfectNumber(i)) {
            count = count + 1;
        }
        i = i + 1;
    }
    return count;
}

int findFirstPalindrome(int start, int end) {
    int i;
    i = start;
    while (i <= end) {
        if (isPalindrome(i)) {
            return i;
        }
        i = i + 1;
    }
    return -1;
}

int findLargestPrime(int start, int end) {
    int max;
    int i;
    max = -1;
    i = start;
    while (i <= end) {
        if (isPrime(i)) {
            max = i;
        }
        i = i + 1;
    }
    return max;
}

int divideSafe(int a, int b) {
    if (b == 0) {
        return 0;
    }
    return a / b;
}

int modSafe(int a, int b) {
    if (b == 0) {
        return 0;
    }
    return a % b;
}

int identity(int x) {
    return x;
}

int constantFunc() {
    return 42;
}

void noop() {
    return;
}

int earlyExit(int x) {
    if (x < 0) {
        return -1;
    }
    if (x == 0) {
        return 0;
    }
    if (x == 1) {
        return 1;
    }
    if (x == 2) {
        return 2;
    }
    return x;
}

int multipleReturns(int x) {
    if (x <= 0) {
        return 0;
    }
    if (x <= 10) {
        return 1;
    }
    if (x <= 100) {
        return 2;
    }
    if (x <= 1000) {
        return 3;
    }
    return 4;
}

float floatAdd(float a, float b) {
    return a + b;
}

float floatSub(float a, float b) {
    return a - b;
}

float floatMul(float a, float b) {
    float result;
    result = a * b;
    return result;
}

float floatDiv(float a, float b) {
    return a / b;
}

float floatNeg(float x) {
    return 0.0 - x;
}

int floatCompare(float a, float b) {
    if (a > b) {
        return 1;
    }
    if (a < b) {
        return -1;
    }
    return 0;
}

float floatAbs(float x) {
    if (x < 0.0) {
        return 0.0 - x;
    }
    return x;
}

float floatMax(float a, float b) {
    if (a > b) {
        return a;
    }
    return b;
}

float floatMin(float a, float b) {
    if (a < b) {
        return a;
    }
    return b;
}

float floatClamp(float val, float lo, float hi) {
    if (val < lo) {
        return lo;
    }
    if (val > hi) {
        return hi;
    }
    return val;
}

char charToUpper(char c) {
    return toUpperCase(c);
}

char charToLower(char c) {
    return toLowerCase(c);
}

int charIsLetter(char c) {
    if (c >= 'a' && c <= 'z') {
        return 1;
    }
    if (c >= 'A' && c <= 'Z') {
        return 1;
    }
    return 0;
}

int charIsDigit(char c) {
    if (c >= '0' && c <= '9') {
        return 1;
    }
    return 0;
}

int charToInt(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    return -1;
}

char intToChar(int n) {
    if (n >= 0 && n <= 9) {
        return n + '0';
    }
    return '?';
}

int processEvenOdd(int x) {
    if (isEven(x)) {
        return x / 2;
    }
    return 3 * x + 1;
}

int processChain(int x) {
    int steps;
    steps = 0;
    while (x != 1 && steps < 100) {
        x = processEvenOdd(x);
        steps = steps + 1;
    }
    return steps;
}

int aggregateRange(int start, int end) {
    int sumEven;
    int sumOdd;
    int i;
    sumEven = 0;
    sumOdd = 0;
    for (i = start; i <= end; i = i + 1) {
        if (isEven(i)) {
            sumEven = sumEven + i;
        } else {
            sumOdd = sumOdd + i;
        }
    }
    return sumEven - sumOdd;
}

int scoreNumber(int x) {
    int score;
    score = 0;
    if (isPrime(x)) {
        score = score + 10;
    }
    if (isEven(x)) {
        score = score + 5;
    }
    if (isPalindrome(x)) {
        score = score + 20;
    }
    if (isSquare(x)) {
        score = score + 15;
    }
    return score;
}

int findBestNumber(int start, int end) {
    int best;
    int bestScore;
    int i;
    int s;
    best = start;
    bestScore = 0;
    i = start;
    while (i <= end) {
        s = scoreNumber(i);
        if (s > bestScore) {
            bestScore = s;
            best = i;
        }
        i = i + 1;
    }
    return best;
}

int complexCalc1(int a, int b, int c) {
    int x;
    int y;
    int z;
    x = max2(a, b);
    y = min2(b, c);
    z = absValue(a - c);
    if (x > y && x > z) {
        return x + y * z;
    }
    if (y > z) {
        return y + x * z;
    }
    return z + x * y;
}

int complexCalc2(int n) {
    int i;
    int result;
    result = 0;
    for (i = 1; i <= n; i = i + 1) {
        if (isPrime(i)) {
            result = result + power(2, i % 10);
        } else if (isEven(i)) {
            result = result + sumToN(i % 20);
        } else {
            result = result + fibonacci(i % 15);
        }
        if (result > 100000) {
            break;
        }
    }
    return result;
}

int complexCalc3(int x, int y) {
    int a;
    int b;
    int c;
    a = gcd(x, y);
    b = lcm(x, y);
    c = a * b;
    if (c == x * y) {
        return a + b;
    }
    return c;
}

int complexCalc4(int n) {
    int i;
    int j;
    int s;
    s = 0;
    i = 1;
    while (i <= n) {
        j = 1;
        while (j <= i) {
            if (i % j == 0) {
                if (isPrime(j)) {
                    s = s + j;
                }
            }
            j = j + 1;
        }
        i = i + 1;
    }
    return s;
}

int complexCalc5(int a, int b, int c) {
    int maxAB;
    int minBC;
    int gcdAC;
    int lcmAB;
    int result;
    maxAB = max2(a, b);
    minBC = min2(b, c);
    gcdAC = gcd(a, c);
    lcmAB = lcm(a, b);
    result = maxAB + minBC + gcdAC + lcmAB;
    if (result > 1000) {
        result = result / 10;
    }
    if (result < 0) {
        result = 0 - result;
    }
    return result;
}

int countSolutions(int target) {
    int x;
    int y;
    int count;
    count = 0;
    x = 1;
    while (x <= target) {
        y = 1;
        while (y <= target) {
            if (x * x + y * y == target) {
                count = count + 1;
            }
            y = y + 1;
        }
        x = x + 1;
    }
    return count;
}

int findPythagoreanTriple(int limit) {
    int a;
    int b;
    int c;
    int count;
    count = 0;
    a = 1;
    while (a <= limit) {
        b = a;
        while (b <= limit) {
            c = 1;
            while (c <= limit) {
                if (a * a + b * b == c * c) {
                    count = count + 1;
                }
                c = c + 1;
            }
            b = b + 1;
        }
        a = a + 1;
    }
    return count;
}

int range(int a, int b, int c, int d) {
    int mx;
    int mn;
    mx = max4(a, b, c, d);
    mn = min4(a, b, c, d);
    return mx - mn;
}

int mid3(int a, int b, int c) {
    int mx;
    int mn;
    mx = max3(a, b, c);
    mn = min3(a, b, c);
    return a + b + c - mx - mn;
}

int mean4(int a, int b, int c, int d) {
    return (a + b + c + d) / 4;
}

int median3(int a, int b, int c) {
    return mid3(a, b, c);
}

int main() {
    int a;
    int b;
    int c;
    int d;
    int result;
    int i;
    int j;
    float fa;
    float fb;
    float fc;
    char ca;
    char cb;
    char cc;

    a = 10;
    b = 25;
    c = 7;
    d = 42;
    fa = 3.14;
    fb = 2.71;
    fc = 1.41;
    ca = 'A';
    cb = 'z';
    cc = '5';

    result = add2(a, b);
    result = add3(a, b, c);
    result = add4(a, b, c, d);
    result = sub2(b, a);
    result = sub3(d, c, a);
    result = mul2(a, b);
    result = mul3(a, b, c);
    result = div2(b, a);
    result = mod2(b, a);
    result = negate(a);
    result = absValue(0 - 100);

    result = max2(a, b);
    result = max3(a, b, c);
    result = max4(a, b, c, d);
    result = min2(a, b);
    result = min3(a, b, c);
    result = min4(a, b, c, d);
    result = clamp(50, 0, 100);
    result = clamp(-10, 0, 100);
    result = clamp(150, 0, 100);
    result = sign(-50);
    result = sign(0);
    result = sign(75);

    result = isEven(10);
    result = isEven(7);
    result = isOdd(9);
    result = isOdd(12);
    result = isPositive(5);
    result = isNegative(-5);
    result = isZero(0);
    result = isNonZero(1);
    result = isDivisibleBy(100, 4);
    result = isDivisibleBy(100, 7);
    result = inRange(50, 10, 100);
    result = inRange(200, 10, 100);
    result = isLeapYear(2000);
    result = isLeapYear(2024);
    result = isLeapYear(1900);
    result = isLeapYear(2023);

    result = isPrime(2);
    result = isPrime(17);
    result = isPrime(100);
    result = countPrimes(1, 100);
    result = nthPrime(10);
    result = sumPrimes(1, 50);
    result = largestPrimeFactor(13195);

    result = gcd(48, 18);
    result = lcm(12, 18);
    result = gcd3(24, 36, 48);
    result = lcm3(2, 3, 5);
    result = countDivisors(36);
    result = sumDivisors(28);
    result = isPerfectNumber(28);
    result = isPerfectNumber(12);
    result = isAbundantNumber(12);
    result = isDeficientNumber(10);

    result = factorial(7);
    result = fibonacci(12);
    result = ackermann(1, 3);
    result = power(3, 4);
    result = sumRecursive(10);
    result = productRecursive(6);
    result = binomialCoeff(5, 2);
    result = tribonacci(8);
    result = digitalRoot(9876);

    result = sumToN(50);
    result = sumSquares(10);
    result = sumCubes(5);
    result = productRange(1, 8);
    result = sumRange(10, 30);
    result = countDigits(123456);
    result = reverseNumber(12345);
    result = isPalindrome(12321);
    result = powerIter(2, 10);
    result = fastPower(2, 10);
    result = sqrtFloor(50);
    result = isSquare(49);
    result = isSquare(50);
    result = triangularNumber(10);
    result = collatzSteps(13);
    result = collatzMax(27);

    result = nestedForLoops(5);
    result = nestedWhileLoops(10);
    result = mixedLoops(8);
    result = nestedIfElse(1, 1, 1);
    result = nestedIfElse(-1, 1, 1);
    result = nestedIfElse(-1, -1, -1);
    result = pyramidSum(7);

    result = classifyTriangle(3, 3, 3);
    result = classifyTriangle(3, 3, 5);
    result = classifyTriangle(3, 4, 5);
    result = classifyTriangle(1, 2, 10);
    result = gradeToLetter(95);
    result = gradeToLetter(72);
    result = gradeToLetter(55);
    result = daysInMonth(2, 2024);
    result = daysInMonth(2, 2023);
    result = daysInMonth(7, 2024);
    result = isVowel('e');
    result = isVowel('X');
    result = isConsonant('B');
    result = isConsonant('a');
    result = toUpperCase('g');
    result = toLowerCase('K');
    result = logicCombinations(1, 2, 3, 4);
    result = logicCombinations(-1, 0, 5, -2);

    result = exprTest1(10, 5);
    result = exprTest2(3, 6, 2);
    result = exprTest3(4, 7, 3);
    result = exprTest4(3, 5);
    result = exprTest5(1, 2, 3, 4);
    result = exprTest6(2);
    result = logicalExprTest1(1, 2, 3);
    result = logicalExprTest1(0, -1, 5);
    result = logicalExprTest2(5, -3);
    result = logicalExprTest2(0, 0);
    result = compareChain(1, 2, 3);
    result = compareChain(5, 5, 5);
    result = compareChain(3, 1, 2);

    result = compose2(5);
    result = compose3(7);
    result = pipeline1(15);
    result = pipeline2(3, 10, 25);
    result = pipeline3(12321);

    result = findFirstEven(3, 20);
    result = searchInRange(42, 1, 100);
    result = sumUntilNegative(1, 2, -1, 4);
    result = sumUntilNegative(1, 2, 3, 4);
    result = forLoopWithBreak(100);
    result = nestedBreak1(20);
    result = nestedBreak2(20);

    resetGlobals();
    incrementCounter(10);
    result = getGlobalCounter();
    accumulateRange(1, 100);
    result = getGlobalAccum();
    setGlobalChar('Q');
    result = getGlobalChar();
    setGlobalFloat(5.5);
    fc = getGlobalFloat();
    toggleFlag();
    toggleFlag();
    processBatch(10, 20, -5, 30);
    result = getGlobalAccum();

    result = sumOfPrimes(100);
    result = productOfPrimes(10);
    result = countPerfectNumbers(1, 50);
    result = findFirstPalindrome(100, 200);
    result = findLargestPrime(1, 100);

    result = divideSafe(10, 0);
    result = divideSafe(10, 2);
    result = modSafe(10, 0);
    result = modSafe(10, 3);
    result = identity(42);
    result = constantFunc();
    noop();
    result = earlyExit(-5);
    result = earlyExit(0);
    result = earlyExit(2);
    result = earlyExit(99);
    result = multipleReturns(-1);
    result = multipleReturns(5);
    result = multipleReturns(50);
    result = multipleReturns(500);
    result = multipleReturns(5000);

    fc = floatAdd(fa, fb);
    fc = floatSub(fa, fb);
    fc = floatMul(fa, fb);
    fc = floatDiv(fa, fb);
    fc = floatNeg(fa);
    result = floatCompare(fa, fb);
    fc = floatAbs(0.0 - fa);
    fc = floatMax(fa, fb);
    fc = floatMin(fa, fb);
    fc = floatClamp(fc, 0.0, 10.0);

    ca = charToUpper('m');
    cb = charToLower('P');
    result = charIsLetter('t');
    result = charIsLetter('!');
    result = charIsDigit('8');
    result = charIsDigit('W');
    result = charToInt('3');
    ca = intToChar(7);

    result = processEvenOdd(16);
    result = processChain(27);
    result = aggregateRange(1, 20);
    result = scoreNumber(121);
    result = findBestNumber(1, 100);

    result = complexCalc1(10, 25, 7);
    result = complexCalc2(30);
    result = complexCalc3(12, 18);
    result = complexCalc4(20);
    result = complexCalc5(10, 20, 30);

    result = countSolutions(50);
    result = findPythagoreanTriple(15);

    result = range(5, 10, 20, 3);
    result = mid3(10, 30, 20);
    result = mean4(1, 2, 3, 4);
    result = median3(100, 200, 50);

    globalSum = 0;
    for (i = 1; i <= 20; i = i + 1) {
        for (j = 1; j <= 10; j = j + 1) {
            if ((i + j) % 2 == 0) {
                globalSum = globalSum + i * j;
            }
            if (globalSum > 5000) {
                break;
            }
        }
        if (globalSum > 5000) {
            break;
        }
    }
    result = globalSum;

    return result;
}

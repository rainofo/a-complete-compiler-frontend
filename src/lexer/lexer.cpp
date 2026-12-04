// lexer.cpp - 词法分析器主实现
#include "lexer.h"
#include <cctype>
#include <algorithm>
#include <cstring>
#include <istream>
#include <sstream>

// 双缓冲大小（4096 字节）
static const int BUF_SIZE = 4096;

// LexerBuffer - 词法分析双缓冲输入
class LexerBuffer {
public:
    char buf[2][BUF_SIZE + 1];       // 两个缓冲区，+1 放置哨兵
    int  currentBuf;                  // 当前活跃的缓冲区编号 (0 或 1)
    int  forward;                     // 前向指针在当前缓冲区内的偏移
    int  line;                        // 当前行号
    int  column;                      // 当前列号
    std::istream& input;              // 输入流（可以是 ifstream 或 istringstream）
    bool eofReached;                  // 是否已读完所有输入
    int  eofBuf;                      // EOF 哨兵所在的缓冲区编号

    // 构造函数：从输入流读取第一块数据到 buf[0]
    LexerBuffer(std::istream& in): currentBuf(0), forward(0), line(1), column(1)
        , input(in), eofReached(false), eofBuf(-1)
    {
        memset(buf, 0, sizeof(buf));
        loadBuffer(0);
    }

    // 装载编号为 bufIdx 的缓冲区：从输入流读取最多 BUF_SIZE 个字符
    void loadBuffer(int bufIdx) {
        input.read(buf[bufIdx], BUF_SIZE);
        int bytesRead = static_cast<int>(input.gcount());

        if (bytesRead < BUF_SIZE) {
            // 不足 BUF_SIZE → 已到达流末尾
            buf[bufIdx][bytesRead] = '\0';   // 哨兵：'\0' 作为 EOF 标记
            eofReached = true;
            eofBuf = bufIdx;
        }
    }

    // 获取前向指针当前指向的字符，不移动指针
    char peek() const {
        return buf[currentBuf][forward];
    }

    // 前进一个字符，返回新的当前字符
    // 当 forward 到达缓冲区末尾时，自动切换到另一缓冲区并填充新数据
    char advance() {
        char c = buf[currentBuf][forward];
        if (c == '\n') { line++; column = 1; }
        else if (c != '\0') { column++; }

        forward++;
        if (forward >= BUF_SIZE) {
            // 跨缓冲区：当前缓冲区耗尽，切换到另一个
            int otherBuf = 1 - currentBuf;
            loadBuffer(otherBuf);        // 从流中加载下一块数据
            currentBuf = otherBuf;
            forward = 0;
        }
        return peek();
    }

    // 检测是否已到达输入末尾：指针指向哨兵 '\0'
    bool atEnd() const {
        return eofReached && currentBuf == eofBuf && buf[currentBuf][forward] == '\0';
    }

    // 获取当前指针位置的字符
    char current() const { return peek(); }

    // 保存/恢复位置（用于最长匹配回退） 
    struct Bookmark {
        int bufIdx;
        int fwd;
        int ln;
        int col;
    };
    Bookmark save() const { // 保存
        return {currentBuf, forward, line, column};
    }   
    void restore(const Bookmark& bm) {  // 回退
        currentBuf = bm.bufIdx;
        forward = bm.fwd;
        line = bm.ln;
        column = bm.col;
    }
};

// 构建匹配字符集合中任一字符的 NFA
static NFA buildCharSetNFA(const std::string& chars, TokenType type) {
    NFA nfa;
    nfa.startState = nfa.newState();
    nfa.acceptState = nfa.newState();
    for (char c : chars) {
        nfa.addCharTransition(nfa.startState, c, nfa.acceptState);
    }
    nfa.setAcceptState(nfa.acceptState, type);
    return nfa;
}

Lexer::Lexer() {
}

Lexer::~Lexer() {
}

// 构建多字符运算符 NFA)
//   op:          运算符字符串（如 "==", "<=", "++"）
//   prefixTypes: 每个前缀（除最后一个字符外）对应的 Token 类型
//   finalType:   完整运算符对应的 Token 类型
NFA Lexer::buildMultiCharOpNFA(const std::string& op, const std::vector<TokenType>& prefixTypes, TokenType finalType) {
    NFA nfa;
    int prevState = nfa.newState();
    nfa.startState = prevState;

    for (size_t i = 0; i < op.size(); i++) {
        int nextState = nfa.newState();
        nfa.addCharTransition(prevState, op[i], nextState);

        // 中间状态设为较短运算符的接受状态
        if (i < prefixTypes.size()) {
            nfa.setAcceptState(nextState, prefixTypes[i]);
        }
        prevState = nextState;
    }

    nfa.acceptState = prevState;
    nfa.setAcceptState(prevState, finalType);
    return nfa;
}


// 将所有子 NFA 合并为一个大 NFA
NFA Lexer::unionAllNFAs(const std::vector<NFA>& nfaList) {
    NFA result;
    int newStart = result.newState();
    result.startState = newStart;

    for (const NFA& nfa : nfaList) {
        if (nfa.states.empty()) continue;  // 跳过空 NFA

        // 深拷贝子 NFA 的所有状态
        std::vector<int> offset;
        for (const auto& s : nfa.states) {
            int newId = result.newState();
            offset.push_back(newId);
            result.states[newId] = s;
            result.states[newId].id = newId;
            // 清空转移表（后续重新映射）
            for (int c = 0; c < 256; c++) {
                result.states[newId].charTransition[c].clear();
            }
            result.states[newId].epsilonTransition.clear();
        }

        // 重映射子 NFA 内部转移
        for (size_t i = 0; i < nfa.states.size(); i++) {
            int newFrom = offset[i];
            for (int c = 0; c < 256; c++) {
                for (int to : nfa.states[i].charTransition[c]) {
                    result.states[newFrom].charTransition[c].push_back(offset[to]);
                }
            }
            for (int to : nfa.states[i].epsilonTransition) {
                result.states[newFrom].epsilonTransition.push_back(offset[to]);
            }
        }

        // 从新的起始状态 ε 转移到子 NFA 的起始状态
        result.addEpsilonTransition(newStart, offset[nfa.startState]);
    }

    return result;
}

// 初始化词法分析器
// 流程：构建所有 Token 类型的 NFA → 合并为一个大 NFA → 子集构造法转 DFA → 最小化
void Lexer::initialize() {
    std::vector<NFA> nfaList;

    // 标识符：[a-zA-Z_][a-zA-Z0-9_]*
    // 标识符和关键字共享同一模式，在 extractNextToken 中通过查关键字表区分
    {
        std::string firstChars;
        for (char c = 'a'; c <= 'z'; c++) firstChars += c;
        for (char c = 'A'; c <= 'Z'; c++) firstChars += c;
        firstChars += '_';

        std::string restChars = firstChars;
        for (char c = '0'; c <= '9'; c++) restChars += c;

        NFA first = buildCharSetNFA(firstChars, TokenType::IDENTIFIER);
        NFA rest  = buildCharSetNFA(restChars, TokenType::TOKEN_UNKNOWN);
        NFA restStar = NFA::kleeneStar(rest);
        NFA idNFA = NFA::concat(first, restStar);
        idNFA.states[idNFA.acceptState].acceptTokenType = TokenType::IDENTIFIER;
        nfaList.push_back(idNFA);
    }

    // 整型常量：[0-9]+
    {
        std::string digits;
        for (char c = '0'; c <= '9'; c++) digits += c;
        NFA digit = buildCharSetNFA(digits, TokenType::TOKEN_UNKNOWN);
        NFA intNFA = NFA::kleenePlus(digit);
        intNFA.states[intNFA.acceptState].acceptTokenType = TokenType::LIT_INTEGER;
        nfaList.push_back(intNFA);
    }

    // 浮点常量：[0-9]+\.[0-9]+
    {
        std::string digits;
        for (char c = '0'; c <= '9'; c++) digits += c;
        NFA digitSet = buildCharSetNFA(digits, TokenType::TOKEN_UNKNOWN);
        NFA intPart = NFA::kleenePlus(digitSet);
        NFA dot = NFA::fromChar('.', TokenType::TOKEN_UNKNOWN);
        NFA fracPart = NFA::kleenePlus(digitSet);
        NFA floatNFA = NFA::concat(NFA::concat(intPart, dot), fracPart);
        floatNFA.states[floatNFA.acceptState].acceptTokenType = TokenType::LIT_FLOAT;
        nfaList.push_back(floatNFA);
    }

    // 单字符运算符和分隔符
    const std::vector<std::pair<char, TokenType>> singleCharOps = {
        {'+', TokenType::OP_PLUS},
        {'-', TokenType::OP_MINUS},
        {'*', TokenType::OP_MULTIPLY},
        {'/', TokenType::OP_DIVIDE},
        {'%', TokenType::OP_MODULO},
        {'=', TokenType::OP_ASSIGN},
        {'<', TokenType::OP_LT},
        {'>', TokenType::OP_GT},
        {'!', TokenType::OP_NOT},
        {'(', TokenType::DELIM_LPAREN},
        {')', TokenType::DELIM_RPAREN},
        {'{', TokenType::DELIM_LBRACE},
        {'}', TokenType::DELIM_RBRACE},
        {';', TokenType::DELIM_SEMICOLON},
        {',', TokenType::DELIM_COMMA},
    };
    for (const auto& op : singleCharOps) {
        nfaList.push_back(NFA::fromChar(op.first, op.second));
    }

    // 双字符运算符
    const struct {
        std::string op;
        std::vector<TokenType> prefixTypes;
        TokenType finalType;
    } multiCharOps[] = {
        {"==", {TokenType::OP_ASSIGN},       TokenType::OP_EQ},
        {"!=", {TokenType::OP_NOT},          TokenType::OP_NEQ},
        {"<=", {TokenType::OP_LT},           TokenType::OP_LE},
        {">=", {TokenType::OP_GT},           TokenType::OP_GE},
        {"&&", {TokenType::TOKEN_ERROR},     TokenType::OP_AND},
        {"||", {TokenType::TOKEN_ERROR},     TokenType::OP_OR},
    };
    for (const auto& mop : multiCharOps) {
        nfaList.push_back(buildMultiCharOpNFA(mop.op, mop.prefixTypes, mop.finalType));
    }

    // 核心：合并所有 NFA 后一次性构建 DFA
    NFA bigNFA = unionAllNFAs(nfaList);
    combinedDFA.buildFromNFA(bigNFA);
    combinedDFA = DFAMinimizer::minimize(combinedDFA);
}

// 主词法分析入口
std::vector<Token> Lexer::tokenize(std::istream& input) {
    std::vector<Token> tokens;

    // 初始化双缓冲输入（从流中加载第一块数据）
    LexerBuffer buf(input);

    while (!buf.atEnd()) {
        // 跳过空白字符
        while (!buf.atEnd() && isWhitespace(buf.current())) {
            buf.advance();
        }
        if (buf.atEnd()) break;

        // 提取下一个 Token（DFA 驱动）
        Token token = extractNextToken(buf);
        if (token.type != TokenType::TOKEN_ERROR) {
            tokens.push_back(token);
        } else {
            // 遇到非法字符：记录错误 Token，跳过该字符
            tokens.push_back(token);
            buf.advance();
        }
    }

    // 添加文件结束标记
    tokens.emplace_back(TokenType::TOKEN_EOF, "", buf.line, buf.column);
    return tokens;
}

std::vector<Token> Lexer::tokenize(const std::string& source) {
    std::istringstream iss(source);
    return tokenize(iss);
}


// 使用 DFA 驱动 + 最长匹配提取下一个 Token
Token Lexer::extractNextToken(LexerBuffer& buf) {
    // 步骤 1：跳过前导空白
    while (!buf.atEnd() && isWhitespace(buf.current())) {
        buf.advance();
    }
    if (buf.atEnd()) {
        return Token(TokenType::TOKEN_EOF, "", buf.line, buf.column);
    }

    int startLine = buf.line;
    int startColumn = buf.column;
    char firstChar = buf.current();

    // 步骤 2：手动检测注释
    if (firstChar == '/') {
        auto bm = buf.save();
        buf.advance();
        if (!buf.atEnd()) {
            char next = buf.current();
            if (next == '/') {
                // 单行注释 // ... \n
                buf.advance();
                while (!buf.atEnd() && buf.current() != '\n') {
                    buf.advance();
                }
                if (!buf.atEnd()) buf.advance();  // 跳过 '\n'
                return extractNextToken(buf);     // 递归获取下一个 Token
            }
            if (next == '*') {
                // 多行注释 /* ... */
                buf.advance();
                while (!buf.atEnd()) {
                    if (buf.current() == '*') {
                        buf.advance();
                        if (!buf.atEnd() && buf.current() == '/') {
                            buf.advance();
                            break;
                        }
                    } else {
                        buf.advance();
                    }
                }
                return extractNextToken(buf);     // 递归获取下一个 Token
            }
        }
        buf.restore(bm);  // 不是注释，回退到 '/'
    }

    // 步骤 3：手动检测字符常量
    if (firstChar == '\'') {
        std::string lexeme;
        lexeme += buf.current();
        buf.advance();
        if (!buf.atEnd() && buf.current() == '\\') {
            lexeme += buf.current();
            buf.advance();
            if (!buf.atEnd()) { lexeme += buf.current(); buf.advance(); }
        } else if (!buf.atEnd()) {
            lexeme += buf.current();
            buf.advance();
        }
        if (!buf.atEnd() && buf.current() == '\'') {
            lexeme += buf.current();
            buf.advance();
        }
        return Token(TokenType::LIT_CHAR, lexeme, startLine, startColumn);
    }

    // 步骤 5：DFA 驱动识别（核心）
    // 使用合并后的 DFA 进行最长匹配词法分析
    int currentState = combinedDFA.startState;
    std::string lexeme;

    // 最长匹配记录
    int lastAcceptLen = -1;
    TokenType lastAcceptType = TokenType::TOKEN_UNKNOWN;
    LexerBuffer::Bookmark lastAcceptBM = buf.save();    // 起始位置

    while (!buf.atEnd()) {
        char ch = buf.current();
        unsigned char uc = static_cast<unsigned char>(ch);
        int nextState = combinedDFA.states[currentState].transition[uc];

        if (nextState == -1) {
            break;  // 无转移，停止
        }

        lexeme += ch;
        currentState = nextState;

        // 记录接受状态（用于最长匹配回退）
        if (combinedDFA.states[currentState].isAccept) {
            lastAcceptLen = static_cast<int>(lexeme.size());
            lastAcceptType = combinedDFA.states[currentState].acceptTokenType;
            // 保存接受状态之后的位置（即下一个字符的起始位置）
            buf.advance();
            lastAcceptBM = buf.save();
            // 继续尝试读取（可能匹配更长的 Token）
            continue;
        }

        buf.advance();
    }

    // 步骤 6：根据 DFA 结果返回 Token
    if (lastAcceptLen < 0) {
        // 从未到达接受状态：非法字符
        return Token(TokenType::TOKEN_ERROR, std::string(1, firstChar),
                     startLine, startColumn);
    }

    // 回退到最后一个接受状态之后的位置
    buf.restore(lastAcceptBM);

    // 截取被接受的词素
    lexeme = lexeme.substr(0, lastAcceptLen);

    // 步骤 7：识别关键字
    if (lastAcceptType == TokenType::IDENTIFIER) {
        const auto& keywords = getKeywordMap();
        auto it = keywords.find(lexeme);
        if (it != keywords.end()) {
            return Token(it->second, lexeme, startLine, startColumn);
        }
    }

    return Token(lastAcceptType, lexeme, startLine, startColumn);
}


// 辅助判断函数
bool Lexer::isWhitespace(char c) const {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool Lexer::isAlpha(char c) const {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool Lexer::isDigit(char c) const {
    return c >= '0' && c <= '9';
}

const DFA& Lexer::getDFA() const {
    return combinedDFA;
}

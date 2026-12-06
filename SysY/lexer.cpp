#include "lexer.h"

#include <cstdlib>
#include <map>

//  字符分类
static bool isAlpha(char c)      { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static bool isDigit(char c)      { return c >= '0' && c <= '9'; }
static bool isIdentStart(char c) { return isAlpha(c) || c == '_'; }
static bool isIdentBody(char c)  { return isIdentStart(c) || isDigit(c); }

// 关键字表
static const std::map<std::string, TokType>& keywords() {
    static const std::map<std::string, TokType> kw = {
        {"main",     MAINTK},    {"const",  CONSTTK}, {"int",    INTTK},
        {"break",    BREAKTK},   {"continue", CONTINUETK}, {"if", IFTK},
        {"else",     ELSETK},    {"void",   VOIDTK},  {"while",  WHILETK},
        {"getint",   GETINTTK},  {"printf", PRINTFTK},{"return", RETURNTK}
    };
    return kw;
}

// 双字符运算符：必须先于单字符判断，才能实现"最长匹配"
static const std::map<std::string, TokType>& twoCharOps() {
    static const std::map<std::string, TokType> ops = {
        {"&&", AND}, {"||", OR}, {"<=", LEQ}, {">=", GEQ}, {"==", EQL}, {"!=", NEQ}
    };
    return ops;
}

static const std::map<char, TokType>& oneCharOps() {
    static const std::map<char, TokType> ops = {
        {'+', PLUS},    {'-', MINU},    {'*', MULT},   {'/', DIV},     {'%', MOD},
        {'=', ASSIGN},  {';', SEMICN},  {',', COMMA},  {'!', NOT},
        {'<', LSS},     {'>', GRE},
        {'(', LPARENT}, {')', RPARENT}, {'[', LBRACK}, {']', RBRACK},
        {'{', LBRACE},  {'}', RBRACE}
    };
    return ops;
}

Lexer::Lexer(const std::string& src) : src_(src), pos_(0), line_(1) {}

// ============================================================
//  扫描全部单词
// ============================================================
std::vector<Token> Lexer::scan() {
    std::vector<Token> out;

    while (true) {
        skipBlankAndComment();          // 空白与注释不产生单词，但换行要计行号
        if (isEof()) break;

        char c = cur();
        if (isIdentStart(c))      out.push_back(scanIdentOrKeyword());
        else if (isDigit(c))      out.push_back(scanNumber());
        else if (c == '"')        out.push_back(scanFormatString());
        else                      out.push_back(scanOperator());
    }

    Token eof;
    eof.type = END_OF_FILE;
    eof.line = line_;
    out.push_back(eof);
    return out;
}

// ============================================================
//  跳过空白与注释
//  "//" 到行尾；"/* ... */" 可以跨行，内部的 '\n' 必须计行号
// ============================================================
void Lexer::skipBlankAndComment() {
    while (!isEof()) {
        char c = cur();

        if (c == ' ' || c == '\t' || c == '\r') {       // Windows 的 \r\n 里的 \r 也当空白
            ++pos_;
        } else if (c == '\n') {
            ++pos_;
            ++line_;
        } else if (c == '/' && at(1) == '/') {
            pos_ += 2;
            while (!isEof() && cur() != '\n') ++pos_;   // 行尾换行留给下一轮统一计数
        } else if (c == '/' && at(1) == '*') {
            pos_ += 2;
            bool closed = false;
            while (!isEof()) {
                if (cur() == '*' && at(1) == '/') { pos_ += 2; closed = true; break; }
                if (cur() == '\n') ++line_;
                ++pos_;
            }
            if (!closed) {
                LexError e;
                e.line = line_;
                e.kind = LexError::UNCLOSED_COMMENT;
                e.detail = "块注释缺少 */";
                errors_.push_back(e);
            }
        } else {
            break;                                      // 不是空白/注释，交给单词扫描
        }
    }
}

// ============================================================
//  标识符 / 关键字
// ============================================================
Token Lexer::scanIdentOrKeyword() {
    Token t;
    t.line = line_;

    size_t start = pos_;
    while (!isEof() && isIdentBody(cur())) ++pos_;
    t.text = src_.substr(start, pos_ - start);

    const std::map<std::string, TokType>& kw = keywords();
    std::map<std::string, TokType>::const_iterator it = kw.find(t.text);
    t.type = (it != kw.end()) ? it->second : IDENFR;
    return t;
}

// ============================================================
//  整数常量（本项目文法只支持十进制）
//  text 原样保留（如 "007"），真正的值放在 ival 里
// ============================================================
Token Lexer::scanNumber() {
    Token t;
    t.type = INTCON;
    t.line = line_;

    size_t start = pos_;
    while (!isEof() && isDigit(cur())) ++pos_;
    t.text = src_.substr(start, pos_ - start);

    t.ival = std::strtoll(t.text.c_str(), NULL, 10);
    return t;
}

// ============================================================
//  格式字符串
//  从 '"' 开始，一直读到下一个未被转义的 '"'，中间不再分词
//  （否则 "output is %d" 会被错误地拆出 MOD '%' 和 IDENFR d）
// ============================================================
Token Lexer::scanFormatString() {
    Token t;
    t.type = STRCON;
    t.line = line_;

    size_t start = pos_;
    ++pos_;                                     // 跳过左引号

    std::string val;
    while (!isEof() && cur() != '"') {
        if (cur() == '\\' && !isEof() && pos_ + 1 < src_.size()) {
            char n = src_[pos_ + 1];            // '\n' 之类的转义，整体跳过两个字符
            val += (n == 'n') ? '\n' : n;
            pos_ += 2;
            continue;
        }
        if (cur() == '\n') ++line_;             // 文法上不允许真换行，容错仍需计行号
        val += cur();
        ++pos_;
    }

    if (isEof()) {
        LexError e;
        e.line = t.line;
        e.kind = LexError::UNCLOSED_STRING;
        e.detail = "字符串缺少右引号";
        errors_.push_back(e);
    } else {
        ++pos_;                                 // 跳过右引号
    }

    t.text = src_.substr(start, pos_ - start);  // 原样：含两侧双引号
    t.sval = val;                               // 单词值：不含引号
    return t;
}

// ============================================================
//  运算符 / 界符 / 非法字符
// ============================================================
Token Lexer::scanOperator() {
    Token t;
    t.line = line_;

    // 1) 先试双字符（最长匹配）
    if (!isEof() && pos_ + 1 < src_.size()) {
        std::string two = src_.substr(pos_, 2);
        const std::map<std::string, TokType>& ops2 = twoCharOps();
        std::map<std::string, TokType>::const_iterator it = ops2.find(two);
        if (it != ops2.end()) {
            t.type = it->second;
            t.text = two;
            pos_ += 2;
            return t;
        }
    }

    // 2) 再试单字符
    const std::map<char, TokType>& ops1 = oneCharOps();
    std::map<char, TokType>::const_iterator it = ops1.find(cur());
    if (it != ops1.end()) {
        t.type = it->second;
        t.text = std::string(1, cur());
        ++pos_;
        return t;
    }

    // 3) 都不是：非法字符，记录后跳过，保证扫描不中断
    t.type = ILLEGAL;
    t.text = std::string(1, cur());
    LexError e;
    e.line = line_;
    e.kind = LexError::ILLEGAL_CHAR;
    e.detail = "非法字符: " + t.text;
    errors_.push_back(e);
    ++pos_;
    return t;
}

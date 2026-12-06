#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>

#include "token.h"

//  词法错误（预留接口，目前不做处理）
struct LexError {
    enum Kind {
        ILLEGAL_CHAR,       // 非法字符
        UNCLOSED_STRING,    // 字符串缺少右引号
        UNCLOSED_COMMENT    // 块注释缺少 */
    };

    int         line;       // 出错行号
    Kind        kind;
    std::string detail;     // 出错内容/说明
};

//  词法分析器
class Lexer {
public:
    explicit Lexer(const std::string& src);

    std::vector<Token> scan();

    const std::vector<LexError>& errors() const { return errors_; }

private:
    void  skipBlankAndComment();     // 跳过空白、'//' 行注释、'/* */' 块注释
    Token scanIdentOrKeyword();      // 标识符 / 关键字
    Token scanNumber();              // 整数常量
    Token scanFormatString();        // 格式字符串
    Token scanOperator();            // 运算符、界符、非法字符

    bool isEof() const { return pos_ >= src_.size(); }
    char cur()   const { return pos_ < src_.size() ? src_[pos_] : '\0'; }
    char at(size_t k) const { return pos_ + k < src_.size() ? src_[pos_ + k] : '\0'; }

    std::string              src_;
    size_t                   pos_;
    int                      line_;
    std::vector<LexError>    errors_;
};

//  给语法分析用的"单词流游标"
class TokenStream {
public:
    explicit TokenStream(const std::vector<Token>& toks) : toks_(toks), pos_(0) {}

    const Token& peek(size_t k = 0) const {
        size_t i = pos_ + k;
        if (i >= toks_.size()) i = toks_.size() - 1;   // 越界时停在 END_OF_FILE
        return toks_[i];
    }
    const Token& get() {
        const Token& t = peek(0);
        if (pos_ + 1 < toks_.size()) ++pos_;
        return t;
    }
    bool is(TokType t) const { return peek(0).type == t; }
    bool atEnd() const { return peek(0).type == END_OF_FILE; }
    size_t index() const { return pos_; }

private:
    const std::vector<Token>& toks_;
    size_t                    pos_;
};

#endif // LEXER_H

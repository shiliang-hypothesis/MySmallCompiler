#ifndef TOKEN_H
#define TOKEN_H

#include <string>

//  单词类别码
enum TokType {
    // 用户自定义单词
    IDENFR, INTCON, STRCON,

    // 关键字
    MAINTK, CONSTTK, INTTK, BREAKTK, CONTINUETK, IFTK, ELSETK,
    VOIDTK, WHILETK, GETINTTK, PRINTFTK, RETURNTK,

    // 运算符
    NOT, AND, OR, PLUS, MINU, MULT, DIV, MOD,
    LSS, LEQ, GRE, GEQ, EQL, NEQ,

    // 界符
    ASSIGN, SEMICN, COMMA,
    LPARENT, RPARENT, LBRACK, RBRACK, LBRACE, RBRACE,

    // 内部使用（不输出）
    END_OF_FILE, ILLEGAL
};

// 类别码 -> 输出用的字符串
inline const char* tokName(TokType t) {
    static const char* names[] = {
        "IDENFR", "INTCON", "STRCON",
        "MAINTK", "CONSTTK", "INTTK", "BREAKTK", "CONTINUETK", "IFTK", "ELSETK",
        "VOIDTK", "WHILETK", "GETINTTK", "PRINTFTK", "RETURNTK",
        "NOT", "AND", "OR", "PLUS", "MINU", "MULT", "DIV", "MOD",
        "LSS", "LEQ", "GRE", "GEQ", "EQL", "NEQ",
        "ASSIGN", "SEMICN", "COMMA",
        "LPARENT", "RPARENT", "LBRACK", "RBRACK", "LBRACE", "RBRACE",
        "EOF", "ILLEGAL"
    };
    return names[(int)t];
}

struct Token {
    TokType     type;
    std::string text;// 原样字符串
    int         line;// 单词所在行号
    long long   ival;// INTCON 的"单词值"
    std::string sval;// STRCON 的"单词值"

    Token() : type(ILLEGAL), line(0), ival(0) {}
};

#endif // TOKEN_H

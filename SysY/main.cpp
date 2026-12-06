#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "lexer.h"

//  生成 output.txt输出开关
#ifndef LEX_DUMP
#define LEX_DUMP 1
#endif

// 额外调试开关：把带行号的单词流打到 stderr，不影响 output.txt
#ifndef LEX_DEBUG
#define LEX_DEBUG 0
#endif

//  把单词流打印：每行 "类别码 单词原样串"
static void dumpTokens(const std::vector<Token>& toks, std::ostream& os) {
    for (size_t i = 0; i < toks.size(); ++i) {
        if (toks[i].type == END_OF_FILE) break;
        os << tokName(toks[i].type) << ' ' << toks[i].text << '\n';
    }
}

int main() {
    // 1) 读入源文件（二进制读，避免换行符被转换，也避免编码问题）
    std::ifstream in("testfile.txt", std::ios::binary);
    if (!in) {
        std::cerr << "无法打开 testfile.txt" << std::endl;
        return 1;
    }
    std::string src((std::istreambuf_iterator<char>(in)),
                     std::istreambuf_iterator<char>());
    in.close();

    // 2) 词法分析
    Lexer lexer(src);
    std::vector<Token> toks = lexer.scan();

    // 3) 输出（可开关）
#if LEX_DUMP
    std::ofstream out("output.txt", std::ios::binary);
    if (!out) {
        std::cerr << "无法创建 output.txt" << std::endl;
        return 1;
    }
    dumpTokens(toks, out);
    out.close();
#endif

#if LEX_DEBUG
    for (size_t i = 0; i < toks.size(); ++i) {
        std::cerr << toks[i].line << "\t" << tokName(toks[i].type)
                  << "\t" << toks[i].text << "\n";
    }
#endif

    // 4) 错误信息（本次作业只处理正确程序，正常情况下这里不会输出）
    const std::vector<LexError>& errs = lexer.errors();
    for (size_t i = 0; i < errs.size(); ++i) {
        std::cerr << "词法错误（第 " << errs[i].line << " 行）："
                  << errs[i].detail << std::endl;
    }

    // 5) 下一阶段接口：把 toks 交给语法分析即可
    //    TokenStream ts(toks);
    //    Parser parser(ts);
    //    parser.parseCompUnit();
    return 0;
}

#include <cstdio>
#include <iostream>
#include <string>
#include "../common.hpp"
#include "../build/parser.tab.h"

extern FILE* yyin;
extern int yylineno;
extern int yylex();

static std::string token_label(int tok) {
    switch (tok) {
        case KW_INT: return "KW_INT";
        case KW_BOOL: return "KW_BOOL";
        case KW_TRUE: return "KW_TRUE";
        case KW_FALSE: return "KW_FALSE";
        case KW_IF: return "KW_IF";
        case KW_ELSE: return "KW_ELSE";
        case KW_WHILE: return "KW_WHILE";
        case KW_AND: return "KW_AND";
        case KW_OR: return "KW_OR";
        case KW_NOT: return "KW_NOT";
        case KW_IMPLIES: return "KW_IMPLIES";
        case EQ: return "EQ";
        case NEQ: return "NEQ";
        case LE: return "LE";
        case GE: return "GE";
        case LT: return "LT";
        case GT: return "GT";
        case ASSIGN: return "ASSIGN";
        case SEMI: return "SEMI";
        case LPAREN: return "LPAREN";
        case RPAREN: return "RPAREN";
        case LBRACE: return "LBRACE";
        case RBRACE: return "RBRACE";
        case INT_LIT: return "INT_LIT";
        case ID: return "ID";
        default: return "OTHER";
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: ./build/test_scanner <file.t5>\n";
        return 1;
    }

    yyin = std::fopen(argv[1], "r");
    if (!yyin) {
        std::cerr << "Cannot open file: " << argv[1] << "\n";
        return 1;
    }

    reset_error_state();

    int tok;
    while ((tok = yylex()) != 0) {
        std::cout << "line " << yylineno << ": " << token_label(tok);
        if (tok == INT_LIT) {
            std::cout << " (" << yylval.ival << ")";
        } else if (tok == ID && yylval.sval != nullptr) {
            std::cout << " (" << *yylval.sval << ")";
            delete yylval.sval;
            yylval.sval = nullptr;
        }
        std::cout << "\n";
    }

    std::fclose(yyin);
    return has_compile_errors() ? 1 : 0;
}
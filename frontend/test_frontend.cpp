/*
 * Standalone test program for checking the Flex scanner on its own.
 * It opens a .t5 file, calls yylex() repeatedly until end-of-file (0),
 * and prints each token along with its line number and stored value.
 */
#include <cstdio>
#include <iostream>
#include <string>
#include "../common.hpp"
#include "../build/parser.tab.h"

/* Global variables provided by the Flex-generated scanner */
extern FILE* yyin;
extern int yylineno;
extern int yylex();

/* Convert numeric token codes into readable names for printing */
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
        std::cerr << "Usage: ./build/test_scanner <source_file.t5>\n";
        return 1;
    }

    /* Point Flex's input stream (yyin) to the file passed on the command line */
    yyin = std::fopen(argv[1], "r");
    if (!yyin) {
        std::cerr << "Could not open file: " << argv[1] << "\n";
        return 1;
    }

    reset_error_state();

    /* yylex() returns 0 when it reaches the end of the file */
    int tok;
    while ((tok = yylex()) != 0) {
        std::cout << "line " << yylineno << ": " << token_label(tok);

        if (tok == INT_LIT) {
            std::cout << " (" << yylval.ival << ")";
        } else if (tok == ID && yylval.sval != nullptr) {
            std::cout << " (" << *yylval.sval << ")";
            /* Free the string once we have printed it in this standalone test */
            delete yylval.sval;
            yylval.sval = nullptr;
        }

        std::cout << "\n";
    }

    std::fclose(yyin);
    return has_compile_errors() ? 1 : 0;
}
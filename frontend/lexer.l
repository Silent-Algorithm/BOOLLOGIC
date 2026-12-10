%{
/*
 * Scanner (lexer) for the T5 language using Flex.
 * Its job is to read raw characters from the source file and group them
 * into named tokens (such as KW_IF, ID, INT_LIT, LT) for the parser.
 */
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../common.hpp"
#include "parser.tab.h"

/* Line counter shared across the lexer, parser, and error reporter */
extern int yylineno;
%}

/* noyywrap: do not ask for extra input files when reaching end-of-file */
/* yylineno: keep track of the current line number automatically */
/* nounput / noinput: silence compiler warnings for unused Flex helpers */
%option noyywrap
%option yylineno
%option nounput noinput

/* Small helper patterns so the rules below are easier to read */
DIGIT   [0-9]
LETTER  [a-zA-Z_]
IDCHAR  [a-zA-Z0-9_]
SPACE   [ \t\r]+

%%

/* Whitespace and comments do not produce tokens, so we just skip them */
{SPACE}           { /* Ignore spaces, tabs, and carriage returns */ }
\n                { /* yylineno increases automatically on each new line */ }
"//".*            { /* Ignore comments from // to the end of the line */ }

/*
 * Keywords come BEFORE the identifier rule below.
 * If a word matches both a keyword and an identifier (like "while" or "and"),
 * Flex picks the rule that appears first in the file.
 */
"int"             { return KW_INT; }
"bool"            { return KW_BOOL; }
"true"            { return KW_TRUE; }
"false"           { return KW_FALSE; }
"if"              { return KW_IF; }
"else"            { return KW_ELSE; }
"while"           { return KW_WHILE; }
"and"             { return KW_AND; }
"or"              { return KW_OR; }
"not"             { return KW_NOT; }
"implies"         { return KW_IMPLIES; }

/*
 * Two-character operators come BEFORE single-character ones so input like
 * "<=" becomes one LE token instead of LT followed by ASSIGN.
 */
"=="              { return EQ; }
"!="              { return NEQ; }
"<="              { return LE; }
">="              { return GE; }
"<"               { return LT; }
">"               { return GT; }

/* Single-character assignment and punctuation symbols */
"="               { return ASSIGN; }
";"               { return SEMI; }
"("               { return LPAREN; }
")"               { return RPAREN; }
"{"               { return LBRACE; }
"}"               { return RBRACE; }

/*
 * Numbers and variable names store extra details in `yylval` so the parser
 * knows WHICH number (e.g., 20) or WHICH variable name (e.g., y) was read.
 */
{DIGIT}+          {
                    yylval.ival = std::atoi(yytext);
                    return INT_LIT;
                  }

{LETTER}{IDCHAR}* {
                    /* Allocate a new string so the name stays valid after yylex() returns */
                    yylval.sval = new std::string(yytext);
                    return ID;
                  }

/* Catch-all rule for any character that does not match valid T5 syntax */
.                 {
                    std::string msg = "Unexpected character '";
                    msg += yytext;
                    msg += "'.";
                    report_error("lexer", yylineno, msg);
                  }

%%
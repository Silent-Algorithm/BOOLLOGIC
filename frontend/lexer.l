%{
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../common.hpp"
#include "parser.tab.h"

/* Shared line counter used by the scanner, parser, and error reporter */
extern int yylineno;
%}

%option noyywrap
%option yylineno

/* Reusable pattern building blocks */
DIGIT   [0-9]
LETTER  [a-zA-Z_]
IDCHAR  [a-zA-Z0-9_]
SPACE   [ \t\r]+

%%

{SPACE}           { /* Skip spaces, tabs, and Windows carriage returns */ }
\n                { /* Flex increments yylineno automatically on each newline */ }
"//".*            { /* Skip single-line comments up to end of line */ }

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

"=="              { return EQ; }
"!="              { return NEQ; }
"<="              { return LE; }
">="              { return GE; }
"<"               { return LT; }
">"               { return GT; }

"="               { return ASSIGN; }
";"               { return SEMI; }
"("               { return LPAREN; }
")"               { return RPAREN; }
"{"               { return LBRACE; }
"}"               { return RBRACE; }

{DIGIT}+          {
                    yylval.ival = std::atoi(yytext);
                    return INT_LIT;
                  }

{LETTER}{IDCHAR}* {
                    /* Allocate a copy so Bison can keep the identifier name */
                    yylval.sval = new std::string(yytext);
                    return ID;
                  }

.                 {
                    /* Report stray symbols with line number rather than ignoring them */
                    std::string msg = "Unexpected character '";
                    msg += yytext;
                    msg += "'.";
                    report_error("lexer", yylineno, msg);
                  }

%%
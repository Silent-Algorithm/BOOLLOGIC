%{
/*
 * Scanner (lexer) for the T5 language using Flex.
 * Reads source characters and returns token codes (like KW_IF, ID, INT_LIT)
 * defined by Bison in parser.tab.h.
 */
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../common.hpp"
#include "parser.tab.h"

/* Current line number shared across lexer, parser, and error reporter */
extern int yylineno;
%}

%option noyywrap
%option yylineno
%option nounput noinput

/* Shorthand character patterns */
DIGIT   [0-9]
LETTER  [a-zA-Z_]
IDCHAR  [a-zA-Z0-9_]
SPACE   [ \t\r]+

%%

{SPACE}           { /* Ignore spaces, tabs, and carriage returns */ }
\n                { /* yylineno increments automatically on each newline */ }
"//".*            { /* Ignore single-line comments starting with // */ }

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

{DIGIT}+          { yylval.ival = std::atoi(yytext); return INT_LIT; }

{LETTER}{IDCHAR}* { yylval.sval = new std::string(yytext); return ID; }

.                 { std::string msg = std::string("Unexpected character '") + yytext + "'."; report_error("lexer", yylineno, msg); }

%%
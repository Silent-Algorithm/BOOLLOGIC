%{
/*
 * Parser (Bison grammar and AST builder) for the T5 language.
 * Reads tokens from yylex() (generated from frontend/lexer.l), checks
 * grammar rules and operator precedence, and builds a Node* tree using
 * helpers declared in common.hpp.
 */
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "../common.hpp"

/* Provided by Flex scanner */
extern int yylex();
extern int yylineno;
extern char* yytext;

/* Root of the syntax tree built for the whole program */
Node* g_ast_root = nullptr;

/* Called automatically by Bison when a grammar/syntax error occurs */
void yyerror(const char* s) {
    std::string msg = s ? std::string(s) : std::string("Syntax error");
    report_error("parser", yylineno, msg);
}
%}

/*
 * Semantic value types carried by tokens and grammar non-terminals:
 *   ival : integer literal value (from INT_LIT)
 *   sval : heap-allocated identifier name (from ID)
 *   node : pointer to a syntax tree Node
 */
%union {
    int ival;
    std::string* sval;
    Node* node;
}

/* Tokens returned by lexer.l (must match lexer.l token names) */
%token KW_INT KW_BOOL KW_TRUE KW_FALSE
%token KW_IF KW_ELSE KW_WHILE
%token KW_AND KW_OR KW_NOT KW_IMPLIES
%token EQ NEQ LE GE LT GT
%token ASSIGN SEMI LPAREN RPAREN LBRACE RBRACE
%token <ival> INT_LIT
%token <sval> ID

/* Non-terminal grammar rules that produce a tree Node* */
%type <node> program item_list item decl stmt block stmt_list opt_else expr

/*
 * Operator precedence from LOWEST (top) to HIGHEST (bottom).
 * In Bison, rules listed lower bind more tightly than rules listed higher.
 * - implies is right-associative (standard logical implication grouping)
 * - or binds tighter than implies
 * - and binds tighter than or
 * - comparisons sit above logical connectives
 * - not is unary and binds tightly before binary boolean operators
 */
%right KW_IMPLIES
%left KW_OR
%left KW_AND
%nonassoc EQ NEQ LT GT LE GE
%right KW_NOT
%nonassoc LOWER_THAN_ELSE
%nonassoc KW_ELSE

%start program

%%

program
    : item_list {
        /* Top-level program node holding all declarations and statements */
        $$ = make_node("program", "", 1, { $1 });
        g_ast_root = $$;
    }
    ;

item_list
    : /* empty program is allowed */ {
        $$ = make_node("item_list", "", yylineno, {});
    }
    | item_list item {
        /* Append each new declaration or statement to the same list node */
        $1->children.push_back($2);
        $$ = $1;
    }
    ;

item
    : decl { $$ = $1; }
    | stmt { $$ = $1; }
    ;

decl
    : KW_INT ID SEMI {
        /* Store variable name in text and type hint in child/kind for semantic check */
        Node* var_node = make_node("id", *$2, yylineno, {});
        delete $2; /* Free string allocated in lexer.l after copying into Node */
        $$ = make_node("decl_int", "int", yylineno, { var_node });
    }
    | KW_BOOL ID SEMI {
        Node* var_node = make_node("id", *$2, yylineno, {});
        delete $2;
        $$ = make_node("decl_bool", "bool", yylineno, { var_node });
    }
    ;

block
    : LBRACE stmt_list RBRACE {
        $$ = make_node("block", "", yylineno, { $2 });
    }
    ;

stmt_list
    : /* empty block */ {
        $$ = make_node("stmt_list", "", yylineno, {});
    }
    | stmt_list stmt {
        $1->children.push_back($2);
        $$ = $1;
    }
    ;

stmt
    : ID ASSIGN expr SEMI {
        Node* target = make_node("id", *$1, yylineno, {});
        delete $1;
        $$ = make_node("assign", "=", yylineno, { target, $3 });
    }
    | KW_IF LPAREN expr RPAREN stmt opt_else {
        /* Children: condition expression, then-branch statement, optional else node */
        $$ = make_node("if", "if", yylineno, { $3, $5, $6 });
    }
    | KW_WHILE LPAREN expr RPAREN stmt {
        /* Children: loop condition expression, loop body statement */
        $$ = make_node("while", "while", yylineno, { $3, $5 });
    }
    | block {
        $$ = $1;
    }
    ;

opt_else
    : /* no else branch */ %prec LOWER_THAN_ELSE {
        /* Placeholder node so 'if' always has a predictable 3rd child */
        $$ = make_node("no_else", "", yylineno, {});
    }
    | KW_ELSE stmt {
        $$ = make_node("else", "else", yylineno, { $2 });
    }
    ;

expr
    : LPAREN expr RPAREN {
        /* Parentheses force explicit grouping; return inner expression node */
        $$ = $2;
    }
    | KW_NOT expr {
        $$ = make_node("not", "not", yylineno, { $2 });
    }
    | expr KW_AND expr {
        $$ = make_node("and", "and", yylineno, { $1, $3 });
    }
    | expr KW_OR expr {
        $$ = make_node("or", "or", yylineno, { $1, $3 });
    }
    | expr KW_IMPLIES expr {
        $$ = make_node("implies", "implies", yylineno, { $1, $3 });
    }
    | expr LT expr {
        $$ = make_node("lt", "<", yylineno, { $1, $3 });
    }
    | expr LE expr {
        $$ = make_node("le", "<=", yylineno, { $1, $3 });
    }
    | expr GT expr {
        $$ = make_node("gt", ">", yylineno, { $1, $3 });
    }
    | expr GE expr {
        $$ = make_node("ge", ">=", yylineno, { $1, $3 });
    }
    | expr EQ expr {
        $$ = make_node("eq", "==", yylineno, { $1, $3 });
    }
    | expr NEQ expr {
        $$ = make_node("neq", "!=", yylineno, { $1, $3 });
    }
    | KW_TRUE {
        $$ = make_node("bool_lit", "true", yylineno, {});
    }
    | KW_FALSE {
        $$ = make_node("bool_lit", "false", yylineno, {});
    }
    | INT_LIT {
        $$ = make_node("int_lit", std::to_string($1), yylineno, {});
    }
    | ID {
        $$ = make_node("id", *$1, yylineno, {});
        delete $1;
    }
    ;

%%
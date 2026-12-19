%{
/*
 * UC parser (bison)
 *
 * DESIGN OPTIONS (decide these yourself):
 *   [ ] AST nodes or direct codegen from actions?
 *   [ ] what counts as an external declaration?
 *       functions, globals, structs/unions, %struc, extern blocks?
 *   [ ] statement set: if/else, while, for, switch, break, continue, return?
 *   [ ] expression set: assignment, comparison, calls, indexing, member access, casts?
 *   [ ] precedence table (see the %left/%right block below)
 *   [ ] error recovery: 'error' token? panic mode?
 *   [ ] type syntax: C-style (int *x) or UC-style (x u64*)? declarator grammar?
 */

#include <stdio.h>
#include <stdlib.h>

/* TODO: #include "ast.h" (or wherever your nodes live) */

int yylex(void);
void yyerror(const char *s);
extern int yylineno;
extern char *yytext;
%}

%union {
    long  int_val;   /* TODO: rename to your spelling (s64?) once types settle */
    char *str_val;   /* TODO: state the ownership rule */
    /* TODO: AST node pointers, e.g. struct ast_node *node; */
}

%token <int_val> INT_LIT
%token <str_val> IDENT STRING_LIT
%token RETURN
%token STRUCT
%token EXTERN
%token CONST
%token STATIC

/* TODO: %type declarations once expressions/statements carry values */

/* TODO: full precedence table. Starting point: */
%left  '+' '-'
%left  '*' '/'
%right UMINUS

%start program

%%

program
    : /* empty */
    | program external_decl
    ;

external_decl
    : declaration
    | function_definition
    ;

declaration
    : type_name IDENT ';'                    { /* TODO: build a declaration */ }
    ;

function_definition
    : type_name IDENT '(' ')' compound_stmt  { /* TODO: build a function */ }
    ;

type_name
    : IDENT                                  { /* TODO: replace with real type specifiers (vd, s32, ...) */ }
    ;

compound_stmt
    : '{' '}'
    | '{' statement_list '}'
    ;

statement_list
    : statement
    | statement_list statement
    ;

statement
    : ';'
    | expression ';'                         { /* TODO: expression statement */ }
    | RETURN expression ';'                  { /* TODO: return node */ }
    | compound_stmt
    ;

expression
    : IDENT
    | INT_LIT
    | STRING_LIT
    | expression '+' expression
    | expression '-' expression
    | expression '*' expression
    | expression '/' expression
    | '(' expression ')'
    /* TODO: assignment, comparison, function calls, indexing,
     *       member access, casts, unary ops, ... */
    ;

%%

void
yyerror(const char *s)
{
	/*prints fatal in red*/
    fprintf(stderr, "ucc: \033[31;1;4mfatal\033[0m: line %d: %s at '%s'\n", yylineno, s, yytext);
	return;
}

int
main(void)
{
    return yyparse() != 0;
}

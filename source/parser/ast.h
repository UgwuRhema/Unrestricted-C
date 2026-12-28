#ifndef UC_AST_H
#define UC_AST_H

#include <stddef.h>

enum expr_type_t
{
    /*num, string and ident expressions*/
    NUM_E, STR_E, IDENT_E,
    /*binary and unary expressions and func expressions*/
    BO_E, UO_E, FC_E,
};

enum op_t
{
    ADD, SUB, MUL, DIV, MOD,
    LT, GT, LE, GE, EQ, NE,
    LAND, LOR, BAND, BOR, BXOR,
    SHL, SHR, ASSIGN
};

enum op2_t
{
    POS, NEG, LNOT, BNOT, DEREF, ADDR
};

/*represent various expressions*/
struct ast_expr_t
{
    enum expr_type_t type;
    int line; /*line tracker, gotten from the parser's scanner*/
    union {
        long v_num;
        char *str_val; /*STR_E: string-literal, 
        IDENT_E: name (owned)*/
        struct {
            enum op_t op;
            struct ast_expr_t *left;
            struct ast_expr_t *right;
        } bin_expr;
        struct {
            enum op2_t op;
            struct ast_expr_t *opr;
        } un_expr;
        struct {
            struct ast_expr_t *fn; /*callee: IDENT_E, 
            or any expr for function pointers*/
            struct ast_expr_t **args;
            size_t argc;
        } fnc_call_expr;
    } vrnt;
};

#endif /* UC_AST_H */

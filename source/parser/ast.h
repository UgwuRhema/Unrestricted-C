#ifndef UC_AST_H
#define UC_AST_H

#include <stddef.h>
#include <stdlib.h>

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

/*constructors: take ownership of child nodes (and the args array for calls)*/
struct ast_expr_t *crt_num_expr(long, int);
struct ast_expr_t *crt_str_expr(const char *, int);
struct ast_expr_t *crt_ident_expr(const char *, int);
struct ast_expr_t *crt_bin_expr(enum op_t,
                               struct ast_expr_t *,
                               struct ast_expr_t *,
                               int);
struct ast_expr_t *crt_u_expr(enum op2_t,
                             struct ast_expr_t *,
                             int);
struct ast_expr_t *crt_fc_expr(struct ast_expr_t *,
                              struct ast_expr_t **,
                              size_t,
                              int);
void del_expr(struct ast_expr_t *);

#endif /* UC_AST_H */

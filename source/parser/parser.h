#ifndef UC_PARSER_H
#define UC_PARSER_H

#include "../scanner/scanner.h"
#include "ast.h"

struct psr_t
{
    struct scnr_t *scnr;
    struct token curr;
    /*one-token pushback for a resolved binary op*/
    enum op_t pend_op;
    int pend_line;
    int has_pend;
};

int creat_psr(struct psr_t *, struct scnr_t *);
void dstry_psr(struct psr_t *);
void __adv_tok(struct psr_t *);
int __has_kind(struct psr_t *, enum tok_kind);
int __cons(struct psr_t *, enum tok_kind, struct token *);

/* TODO: parse a program (a list of external declarations) */
/* TODO: parse an external declaration */
/* TODO: parse a declaration */
/* TODO: parse a function definition */
/* TODO: parse a type name (primitive or named, plus pointer stars) */
/* TODO: parse a compound statement */
/* TODO: parse a statement */
struct ast_expr_t *prs_prim_expr(struct psr_t *);
struct ast_expr_t *prs_unary_expr(struct psr_t *);
struct ast_expr_t *prs_bin_expr(struct psr_t *);

#endif /* UC_PARSER_H */

#include "ast.h"

#include <stdio.h>
#include <string.h>

static struct ast_expr_t *
__mk_expr(enum expr_type_t type, int line)
{
    struct ast_expr_t *e = malloc(sizeof *e);
    if (!e) {
        fprintf(stderr, "ucc: ast: out of memory\n");
        abort();
    }
    memset(e, 0, sizeof *e);
    e->type = type;
    e->line = line;
    return e;
}

static char *
__dup_str(const char *s)
{
    size_t len;
    char *copy;
    if (!s) return NULL;
    len = strlen(s) + 1;
    copy = malloc(len);
    if (!copy) {
        fprintf(stderr, "ucc: ast: out of memory\n");
        abort();
    }
    memcpy(copy, s, len);
    return copy;
}

struct ast_expr_t *
crt_num_expr(long v, int line)
{
    struct ast_expr_t *e = __mk_expr(NUM_E, line);
    e->vrnt.v_num = v;
    return e;
}

struct ast_expr_t *
crt_str_expr(const char *s, int line)
{
    struct ast_expr_t *e = __mk_expr(STR_E, line);
    e->vrnt.str_val = __dup_str(s);
    return e;
}

struct ast_expr_t *
crt_ident_expr(const char *s, int line)
{
    struct ast_expr_t *e = __mk_expr(IDENT_E, line);
    e->vrnt.str_val = __dup_str(s);
    return e;
}

struct ast_expr_t *
crt_bin_expr(enum op_t op,
             struct ast_expr_t *left,
             struct ast_expr_t *right,
             int line)
{
    struct ast_expr_t *e = __mk_expr(BO_E, line);
    e->vrnt.bin_expr.op = op;
    e->vrnt.bin_expr.left = left;
    e->vrnt.bin_expr.right = right;
    return e;
}

struct ast_expr_t *
crt_u_expr(enum op2_t op,
           struct ast_expr_t *opr,
           int line)
{
    struct ast_expr_t *e = __mk_expr(UO_E, line);
    e->vrnt.un_expr.op = op;
    e->vrnt.un_expr.opr = opr;
    return e;
}

struct ast_expr_t *
crt_fc_expr(struct ast_expr_t *fn,
            struct ast_expr_t **args,
            size_t argc,
            int line)
{
    struct ast_expr_t *e = __mk_expr(FC_E, line);
    e->vrnt.fnc_call_expr.fn = fn;
    e->vrnt.fnc_call_expr.args = args;
    e->vrnt.fnc_call_expr.argc = argc;
    return e;
}

void
del_expr(struct ast_expr_t *e)
{
    size_t i;
    if (!e) return;
    switch (e->type) {
    case STR_E:
    case IDENT_E:
        free(e->vrnt.str_val);
        break;
    case BO_E:
        del_expr(e->vrnt.bin_expr.left);
        del_expr(e->vrnt.bin_expr.right);
        break;
    case UO_E:
        del_expr(e->vrnt.un_expr.opr);
        break;
    case FC_E:
        del_expr(e->vrnt.fnc_call_expr.fn);
        for (i = 0; i < e->vrnt.fnc_call_expr.argc; i++)
            del_expr(e->vrnt.fnc_call_expr.args[i]);
        free(e->vrnt.fnc_call_expr.args);
        break;
    case NUM_E:
        break;
    }
    free(e);
}

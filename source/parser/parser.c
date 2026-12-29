#include "parser.h"
#include "ast.h"

static void
__p_err(const struct psr_t *p,
		const char *ft,
		...)
{
	va_list a;
	if (!p || !ft || !p->scnr) return;
	fprintf(stderr, "ucc: parser: line %d: ",
			p->scnr->line);
	va_start(a, ft);
	vfprintf(stderr, ft, a);
	fputc('\n', stderr);
	va_end(a);
	abort();
}

int
creat_psr(struct psr_t *p, 
		struct scnr_t *s)
{
	if (!p || !s) return -1;
	p->scnr = s;
	p->curr = next_token(s);
	return 0;
}

void
dstry_psr(struct psr_t *p)
{
	if (!p) return;
    if (p->curr.str_val) free(p->curr.str_val);
	memset(&p->curr, 0, sizeof p->curr);
	p->scnr = NULL; /*discard the scanner*/
}

void 
__adv_tok(struct psr_t *p)
{
    if (!p || !p->scnr)
        return;
    if (p->curr.str_val)
        free(p->curr.str_val); /*parser owns curr, unless __cons transferred it via out*/
    p->curr = next_token(p->scnr);
}

int
__has_kind(struct psr_t *p,
           enum tok_kind kind)
{
    if (!p) return 0;
    return p->curr.kind == kind;
}

int
__cons(struct psr_t *p,
       enum tok_kind kind,
       struct token *out)
{
    if (!p) return 0;
    if (__has_kind(p, kind)) {
        if (out) {
            *out = p->curr;
            p->curr.str_val = NULL; /*transfer ownership to *out*/
        }
       __adv_tok(p);
        return 1; /*true*/
    }
    __p_err(p, "unknown type %d", kind);
    return 0;
}

struct ast_expr_t *
prs_expr(struct psr_t *p)
{
    size_t ac; struct ast_expr_t **av;
    struct ast_expr_t *e, *nm;
    struct token tmp_tok, tmp_tok2;
    if (!p) return NULL;
    /*first let's parse number expressions*/
    if (__has_kind(p, TOK_INT_LIT)) {
        /*consume the token and advance*/
        __cons(p, TOK_INT_LIT, &tmp_tok);
        e = crt_num_expr(p->curr.int_val, p->scnr->line);
        return e;
    }
    /*for string literals*/
    if (__has_kind(p, TOK_STRING_LIT)) {
        __cons(p, TOK_STRING_LIT, &tmp_tok);
        e = crt_str_expr(p->curr.str_val, p->scnr->line);
        free(tmp_tok.str_val);
        return e;
    }
    /*function calls and identifiers*/
    if (__has_kind(p, TOK_IDENT)) {
        __cons(p, TOK_IDENT, &tmp_tok);
        if (__has_kind(p, '(')) {
            __cons(p, '(', &tmp_tok2);
            /*this is a function call*/
            /*first eval the function name*/
            nm = prs_expr(p);
            av = (struct ast_expr_t **)malloc(sizeof(struct ast_expr_t *));
            ac = 0;
            if (!av){
                free(tmp_tok.str_val);
                return NULL;
            }
            e = crt_fc_expr(nm, av, ac, p->scnr->line);
            return e;
        }
        e = crt_ident_expr(p->curr.str_val, p->scnr->line);
        free(tmp_tok.str_val);
        return e;
    }
    __p_err(p, "unknown/undefined expression");
    return NULL;
}

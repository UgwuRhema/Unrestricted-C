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
	p->pend_op = ADD;
	p->pend_line = 0;
	p->has_pend = 0;
	return 0;
}

void
dstry_psr(struct psr_t *p)
{
	if (!p) return;
    if (p->curr.str_val) free(p->curr.str_val);
	memset(&p->curr, 0, sizeof p->curr);
	p->has_pend = 0;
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
prs_prim_expr(struct psr_t *p)
{
    size_t ac, cap; struct ast_expr_t **av;
    struct ast_expr_t *e, *nm;
    struct token tmp_tok, tmp_tok2;
    if (!p) {
        __p_err(p, "null parser input");
        return NULL;
    }
    /*first let's parse number expressions*/
    if (__has_kind(p, TOK_INT_LIT)) {
        /*consume the token and advance*/
        __cons(p, TOK_INT_LIT, &tmp_tok);
        e = crt_num_expr(tmp_tok.int_val, tmp_tok.line);
        return e;
    }
    /*for string literals*/
    if (__has_kind(p, TOK_STRING_LIT)) {
        __cons(p, TOK_STRING_LIT, &tmp_tok);
        e = crt_str_expr(tmp_tok.str_val, tmp_tok.line);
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
            nm = crt_ident_expr(tmp_tok.str_val, tmp_tok.line);
            free(tmp_tok.str_val); /*crt_* strdup'd its own copy*/
            av = NULL; ac = 0, cap = 0;
            if (!__has_kind(p, ')')) {
                do {
                    if (ac == cap) {
                        cap = cap ? cap*2 : 4;
                        /*allocate the new args*/
                        av = realloc(av, cap * sizeof *av);
                        if (!av) {
                            __p_err(p, "function args realloc failed");
                            return NULL;
                        }
                    }
                    av[ac++] = prs_bin_expr(p); /*parse each full expression*/
                } while(__has_kind(p, ',') && (__cons(p, ',', NULL), 1));
            }
            __cons(p, ')', NULL);
            e = crt_fc_expr(nm, av, ac, tmp_tok2.line);
            return e;
        }
        /*just identifiers*/
        e = crt_ident_expr(tmp_tok.str_val, tmp_tok.line);
        free(tmp_tok.str_val);
        return e;
    }
    /*we parse binary expressions here*/
    __p_err(p, "unknown/undefined expression");
    return NULL;
}


struct ast_expr_t *
prs_unary_expr(struct psr_t *p)
{
    struct token tok; enum op2_t op;
    struct ast_expr_t *e;
    if (!p) return NULL;
    if (__has_kind(p,'-') || __has_kind(p,'*') || 
        __has_kind(p,'~') || __has_kind(p,'&') ||
        __has_kind(p,'!') || __has_kind(p,'+')) {
        /*is '+' really even necessary being there*/
        __cons(p, p->curr.kind, &tok);
        if (tok.kind == '-')
            op = NEG;
        else if (tok.kind == '*')
            op = DEREF;
        else if (tok.kind == '&')
            op = ADDR;
        else if (tok.kind == '!')
            op = LNOT;
        else if (tok.kind == '~')
            op = BNOT;
        else if (tok.kind == '+') /*still feel like it shouldn't be here but
        it's in the enum*/
            op = POS;
        else { /* i think this is an unneeded check*/
            __p_err(p, "unknow unary operator");
            abort();
        }
        e = crt_u_expr(op, prs_unary_expr(p), tok.line);
        return e;
    }
    return prs_prim_expr(p);
}

/* operator
 * precedence, loosest first, higher binds tighter*/
static int
__op_prec(enum op_t op)
{
    switch (op) {
    case ASSIGN: return 1;
    case LOR:    return 2;
    case LAND:   return 3;
    case BOR:    return 4;
    case BXOR:   return 5;
    case BAND:   return 6;
    case EQ:     return 7;
    case NE:     return 7;
    case LT:     return 8;
    case GT:     return 8;
    case LE:     return 8;
    case GE:     return 8;
    case SHL:    return 9;
    case SHR:    return 9;
    case ADD:    return 10;
    case SUB:    return 10;
    case MUL:    return 11;
    case DIV:    return 11;
    case MOD:    return 11;
    }
    return 0;
}

static int
__mtch_bin_op(struct psr_t *p, enum op_t *op, int *line)
{
    struct token tok;
    if (!p || !op || !line) return 0; /*false*/
    if (p->has_pend) {
        *op = p->pend_op;
        *line = p->pend_line;
        return 1;
    }
    switch ((int)p->curr.kind) { /*punctuation kinds are the char itself*/
    case '+': *op = ADD; break;
    case '-': *op = SUB; break;
    case '*': *op = MUL; break;
    case '/': *op = DIV; break;
    case '%': *op = MOD; break;
    case '^': *op = BXOR; break;
    case '<':
        __cons(p, '<', &tok);
        *line = tok.line;
        if (__has_kind(p, '<')) { __cons(p, '<', NULL); *op = SHL; }
        else if (__has_kind(p, '=')) { __cons(p, '=', NULL); *op = LE; }
        else *op = LT;
        p->pend_op = *op; p->pend_line = *line; p->has_pend = 1;
        return 1;
    case '>':
        __cons(p, '>', &tok);
        *line = tok.line;
        if (__has_kind(p, '>')) { __cons(p, '>', NULL); *op = SHR; }
        else if (__has_kind(p, '=')) { __cons(p, '=', NULL); *op = GE; }
        else *op = GT;
        p->pend_op = *op; p->pend_line = *line; p->has_pend = 1;
        return 1;
    case '=':
        __cons(p, '=', &tok);
        *line = tok.line;
        if (__has_kind(p, '=')) { __cons(p, '=', NULL); *op = EQ; }
        else *op = ASSIGN;
        p->pend_op = *op; p->pend_line = *line; p->has_pend = 1;
        return 1;
    case '!':
        __cons(p, '!', &tok);
        *line = tok.line;
        if (!__has_kind(p, '=')) {
            __p_err(p, "the '!' can't be used as is, can only be paired with '='");
            return 0; /*__p_err aborts*/
        }
        __cons(p, '=', NULL);
        *op = NE;
        p->pend_op = *op; p->pend_line = *line; p->has_pend = 1;
        return 1;
    case '&':
        __cons(p, '&', &tok);
        *line = tok.line;
        if (__has_kind(p, '&')) { __cons(p, '&', NULL); *op = LAND; }
        else *op = BAND;
        p->pend_op = *op; p->pend_line = *line; p->has_pend = 1;
        return 1;
    case '|':
        __cons(p, '|', &tok);
        *line = tok.line;
        if (__has_kind(p, '|')) { __cons(p, '|', NULL); *op = LOR; }
        else *op = BOR;
        p->pend_op = *op; p->pend_line = *line; p->has_pend = 1;
        return 1;
    default:
        return 0;
    }
    __cons(p, p->curr.kind, &tok);
    *line = tok.line;
    p->pend_op = *op; p->pend_line = *line; p->has_pend = 1;
    return 1;
}

static struct ast_expr_t *
__prs_bp(struct psr_t *p, int min_prec)
{
    struct ast_expr_t *left;
    enum op_t op;
    int line, prec, next_min;
    if (!p) return NULL;
    left = prs_unary_expr(p);
    while (__mtch_bin_op(p, &op, &line)) {
        prec = __op_prec(op);
        if (prec < min_prec) break;
        p->has_pend = 0; /*accept, op tokens already consumed*/
        next_min = (op == ASSIGN) ? prec : prec + 1;
        left = crt_bin_expr(op, left, __prs_bp(p, next_min), line);
    }
    return left;
}

struct ast_expr_t *
prs_bin_expr(struct psr_t *p)
{
    if (!p) return NULL;
    return __prs_bp(p, 1);
}

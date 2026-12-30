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
        e = crt_str_expr(tmp_tok.str_val, p->scnr->line);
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
                        av[ac++] = prs_prim_expr(p); /*parse each expression*/
                    } /*this while down there skips the commas*/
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
        e = crt_u_expr(op, prs_prim_expr(p), tok.line); 
        return e;
    }
    return prs_prim_expr(p);
}

static int
__mtch_bin_op(struct psr_t *p, enum op_t *op)
{
    struct token tok, min_tok; int def;
    if (!p || !op) return 0; /*false*/ 
    /*for arithmetic*/
    if (__has_kind(p,'+') || __has_kind(p,'-')
    || __has_kind(p, '*') || __has_kind(p, '/')
    || __has_kind(p,'%')  || __has_kind(p, '<')
    || __has_kind(p, '>') || __has_kind(p,'&')
    || __has_kind(p,'=')  || __has_kind(p,'!')
    || __has_kind(p,'^')  || __has_kind(p,'|')) {
        __cons(p, p->curr.kind, &tok);
        def = tok.kind;
        switch (def)
        {
            /*one char operators*/
            case '+': *op = ADD; break;
            case '-': *op = SUB; break;
            case '*': *op = MUL; break;
            case '/': *op = DIV; break;
            case '%': *op = MOD; break;
            /*possible dounle char operators*/
            case '<': {
                if (__has_kind(p,'<') ||
                    __has_kind(p,'=')) {
                    /*it is one of those two*/
                    __cons(p, tok.kind, &min_tok);
                    /*now for less than or equal*/
                    if (min_tok.kind == '=') {
                        *op = LE;
                        break;
                        /*left shifts below*/
                    } else if (min_tok.kind == '<') {
                        *op = SHL;
                        break;
                    }
                } else {
                    *op = LT;
                    break;
                }
            }
            case '>': {
                if (__has_kind(p,'>') ||
                    __has_kind(p,'=')) {
                    /*for greater than or eq*/
                    __cons(p, tok.kind, &min_tok);
                    if (min_tok.kind == '=') {
                        *op = GE;
                        break;
                        /*right shifts below*/
                    } else if (min_tok.kind == '>') {
                        *op = SHR;
                        break;
                    }
                } else {
                    *op = GT;
                    break;
                }
            }
            case '=': {
                /*for exclusive equal*/
                if (__has_kind(p, '=')) {
                    /*consume and advance*/
                    __cons(p, '=', NULL);
                    *op = EQ;
                    break;
                }
                *op = ASSIGN;
                break;
            }
            case '!': {
                if (!__has_kind(p,'=')) {
                    __p_err(p, "the '!' can't be used as is, can only be paired with '='");
                    return 0;
                    //abort(); /*kinda uncalled for*/
                }
                *op = NE;
                break;
            }
            case '&': {
                if (__has_kind(p,'&')) {
                    __cons(p,'&',NULL);
                    *op = LAND;
                    break;
                }
                /*prolly just a binary AND then*/
                *op = BAND;
                break;
            }
            case '|': {
                if (__has_kind(p,'|')) {
                    __cons(p,'|',NULL);
                    *op = LOR;
                    break;
                } /*normal bitwise OR*/
                *op = BOR;
                break;
            }
            case '^': *op = BXOR; break;
            default:
                __p_err(p, "unknow binary operator %c", def);
                abort();
        }
        return 1;
    }
    return 0; /*true*/
}

struct ast_expr_t *
prs_bin_expr(struct psr_t *p)
{
    struct ast_expr_t *left = prs_unary_expr(p);
    enum op_t op;
    if (!p) return NULL;
    while (__mtch_bin_op(p, &op)) {
        left = crt_bin_expr(op, left, prs_unary_expr(p), p->curr.line);
    }
    return left;
}

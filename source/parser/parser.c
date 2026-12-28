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
    if (p->curr.str_val)
        free(p->curr.str_val);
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


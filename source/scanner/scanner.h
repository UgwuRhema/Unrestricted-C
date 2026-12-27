#ifndef UC_SCANNER_H
#define UC_SCANNER_H

#include <stddef.h>

typedef struct scanner {
	const char *src; /* whole source text, owned by the caller */
	size_t len;      /* length of src */
	size_t pos;      /* index of the next unconsumed character */
	int line;
	int col;
} scanner_t;

/* TODO: initialise a scanner from a source buffer */
/* TODO: advance to the next character */
/* TODO: peek at the current character */
/* TODO: skip whitespace and comments */
/* TODO: scan a word (identifier, keyword, or primitive type) */
/* TODO: scan an integer literal (decimal and hex) */
/* TODO: scan a string literal */
/* TODO: scan the next token */

#endif /* UC_SCANNER_H */

#define _DEFAULT_SOURCE 1

#ifndef UC_SCANNER_H
#define UC_SCANNER_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>
#include "token.h"
#include "../types.h"

struct scnr_t {
	const char *src;
	size_t len;
	size_t pos;
	int line;
	int col;
};

struct token {
	enum tok_kind kind;
	long int_val;
	char *str_val;
	int prim; /*for primitive types*/
	int line;
};

int creat_scnr(struct scnr_t *sc, const char *src);
void dstry_scnr(struct scnr_t *s);
void __adv(struct scnr_t *s);
char __pk(struct scnr_t *s);
void __skp_spc(struct scnr_t *s);
struct token scan_word(struct scnr_t *s);
struct token scan_number(struct scnr_t *s);
struct token scan_string(struct scnr_t *s);
struct token next_token(struct scnr_t *s);

#endif /* UC_SCANNER_H */

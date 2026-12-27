#ifndef UC_TOKEN_H
#define UC_TOKEN_H

enum tok_kind {
	TOK_EOF        = 0,
	TOK_INT_LIT    = 258,
	TOK_IDENT      = 259,
	TOK_STRING_LIT = 260,
	TOK_PRIM_TYPE  = 261,
	TOK_RETURN     = 262,
	TOK_STRUCT     = 263,
	TOK_EXTERN     = 264,
	TOK_CONST      = 265,
	TOK_STATIC     = 266
};

#endif /* UC_TOKEN_H */

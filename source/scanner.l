%{
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "types.h"
#include "par.h"
%}

%option noyywrap
%option yylineno
%option noinput
%option nounput


DIGIT       [0-9]
HEX         [0-9a-fA-F]
IDENT       [A-Za-z_][A-Za-z0-9_]*

%%
[ \t\r]+ { /*skip trailing space*/ };
\n { /*skip newline, yylineno increments*/ };

"//"[^\n]* {};
"/*"([^*]|\*+[^*/])*\*+"/" {};

"u64" { yylval.kind = U64; return PRIM_TYPE; }
"s64" { yylval.kind = S64; return PRIM_TYPE; }
"u32" { yylval.kind = U32; return PRIM_TYPE; }
"s32" { yylval.kind = S32; return PRIM_TYPE; }
"u16" { yylval.kind = U16; return PRIM_TYPE; }
"s16" { yylval.kind = S16; return PRIM_TYPE; }
"u8" { yylval.kind = U8; return PRIM_TYPE; }
"s8" { yylval.kind = S8; return PRIM_TYPE; }
"u0" { yylval.kind = U0; return PRIM_TYPE; }
"bit" { yylval.kind = B; return PRIM_TYPE; } /*individual bit*/

{IDENT} {
	/*handler keywords*/
	if (strcmp(yytext, "return") == 0) return RETURN;
	if (strcmp(yytext, "struct") == 0) return STRUCT;
	if (strcmp(yytext, "xtern") == 0) return EXTERN;
	if (strcmp(yytext, "const") == 0) return CONST;
	if (strcmp(yytext, "static") == 0) return STATIC;
	yylval.str_val = strdup(yytext);
	return IDENT;
}

0[xX]{HEX}+ {
	/*don't know what to do*/
	char *end;
	errno = 0;
	yylval.int_val = strtol(yytext, &end, 16);
	if (end == yytext) {
		fprintf(stderr, "ucc: \033[31;1;4mscanner\033[0m: line %d: no number for %s\n", yylineno, yytext); 
		abort();
	} else if (errno == EINVAL) {
		fprintf(stderr, "ucc: "
		"\033[31;1;4msscanner\033[0m"
		": line %d: unsupportted base for %s\n",
		yylineno, yytext);
		abort();
	} else if (errno == ERANGE) {
		fprintf(stderr, "ucc: " 
		"\033[31;1;4msscanner\033[0m"
		": line %d: overflow caused by %s\n",
				yylineno, yytext);
		abort();
	}
	return INT_LIT;
}

{DIGIT}+ {
	char *end;
	errno = 0;
	yylval.int_val = strtol(yytext, &end, 16);
	if (end == yytext) {
		fprintf(stderr, "ucc: \033[31;1;4mscanner\033[0m: line %d: no number for %s\n", yylineno, yytext); 
		abort();
	} else if (errno == EINVAL) {
		fprintf(stderr, "ucc: "
		"\033[31;1;4msscanner\033[0m"
		": line %d: unsupportted base for %s\n",
		yylineno, yytext);
		abort();
	} else if (errno == ERANGE) {
		fprintf(stderr, "ucc: " 
		"\033[31;1;4msscanner\033[0m"
		": line %d: overflow caused by %s\n",
				yylineno, yytext);
		abort();
	}
	return INT_LIT;
}

\"([^"\\\n]|\\.)*\" {
	/*not sure if this is correct*/
	size_t len = strlen(yytext);
	char copy[len + 1];
	memcpy(copy, yytext, len);
	copy[len] = '\0';
	char *final_str = malloc(len);
	memset(final_str, 0, len); /*good no?*/
	if (!final_str) abort();
	char *res = strtok(copy, "\"");
	while (res) {
		strcat(final_str, res);
		res = strtok(NULL, "\"");
	}
	final_str[strlen(final_str)] = '\0';
	yylval.str_val = strdup(final_str);
	if (!yylval.str_val) {
		fprintf(stderr, "ucc: scanner: line %d: could not duplicate string %s\n",
		yylineno, final_str);
		free(final_str);
		abort();
	}
	free(final_str); /*no longer needed*/
	return STRING_LIT;
}

[;{}()\[\],.=+\-*/%<>!&|^~?:] { return yytext[0]; }

. {
	fprintf(stderr, "ucc: scanner: line %d: unknown lexeme %s\n", yylineno, yytext);
}

%%

/*dont know code to add after rules*/

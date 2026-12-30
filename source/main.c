#include <stdio.h>
#include <stdarg.h>
#include "scanner/scanner.h"

#define ERR return 139

int val_uc(const char *);
void __err_log(const char *, ...);
char *gt_conts(FILE *);

int
main(int argc, char *argv[])
{
	char *fn, *cts;
	FILE *f;
	if (argc < 2)
	{
		__err_log("no input files found");
		fprintf(stderr, "usage: ucc <filename.urc>\n");
		ERR;
	}
	fn = argv[1];
    if (!val_uc(fn))
    {
        __err_log("file '%s' is not in URC format", fn);
        ERR;
    }
	f = fopen(fn, "r");
	if (!f) {
		__err_log("couldn't open file %s, doesn't exist", fn);
		ERR;	
	}
	/*we will now proceed to read it's contents*/
	cts = gt_conts(f);
	if (!cts) 
	{
		__err_log("failed to read file contents");
		fclose(f); /*close on failure*/
        ERR;
    }	
	fclose(f); /*close file immediately after reading source*/
	struct scnr_t Scnr; /*new scanner/lexical analyzer*/
	if (creat_scnr(&Scnr, cts) != 0) {
		__err_log("failed to initialize scanner for %s", fn);
		free(cts);
		ERR;
	}
	/*cleanup the scanner*/
	dstry_scnr(&Scnr);
	free(cts);
	return 0;
}

int
val_uc(const char *s)
{
    size_t sz;
    if (!s) return 0;
    sz = strlen(s);
    if (sz < (size_t)3) return 0;
    return (strcmp(s + sz - 3, ".URC") == 0
            || strcmp(s + sz - 3, ".urc") == 0);
}

void
__err_log(const char *fmt, ...)
{
	va_list l;
	fprintf(stderr, "ucc: fatal: ");
	va_start(l, fmt);
	vfprintf(stderr, fmt, l);
	fputc('\n', stderr);
	va_end(l);
}


char *
gt_conts(FILE *f)
{
	char *cts;
	long sz, rd;
	if (!f) return NULL;
	fseek(f, 0, SEEK_END);
	sz = ftell(f);
	fseek(f, 0, SEEK_SET);
	cts = malloc(sz + 1);
	if (!cts) return NULL;
	rd = fread(cts, 1, sz, f);
    if (rd != sz)
        return NULL;
    return cts;
}

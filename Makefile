CC ?= cc
CFLAGS += -Wall -Wextra -O2 -g -march=native
LFLAGS += -lfl

FX ?= $(shell command -v lex || command -v flex)
PAR ?= $(shell command -v yacc || command -v bison)

LEXH := ./source/scanner.l
LEX := ./source/scanner.c
PARH := ./source/par.y
PARS := ./source/par.c

#compiler out binary
OUT := ./ucc 

all: lex parse
	$(CC) $(CFLAGS) -o $(OUT) $(LEX) $(PARS) $(LFAGS)

lex: $(LEXH) parse
	$(FX) -o $(LEX) $(LEXH)

parse: $(PARH)
	$(PAR) -d $(PARH) -o $(PARS)

clean:


CC ?= cc
CFLAGS += -Wall -Wextra -02 -g -march=native
LFLAGS += -lfl

FX ?= $(shell command -v lex || command -v flex)
PAR ?= $(shell command -v yacc || command -v bison)

#compiler out binary
OUT := ./ucc 

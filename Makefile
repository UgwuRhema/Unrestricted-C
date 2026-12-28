CC ?= $(shell command -v cc || command -v gcc || command -v clang)
CFLAGS += -g -Wall -Wextra -O2 -march=native

SRC := ./source/main.c ./source/parser/ast.c ./source/parser/parser.c ./source/scanner/scanner.c
OUT := ./ucc

all: $(SRC)
	$(CC) $(CFLAGS) -o $(OUT) $(SRC)

run:
	$(OUT)

clean:
	rm -rf $(OUT)

install:
	mv $(OUT) ~/.local/bin/

.PHONY: all clean run

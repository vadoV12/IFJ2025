# --------------------------------------------
# IFJ25 Compiler Project - Makefile
# Author: Andrej Vaďovský (xvadova00)
# --------------------------------------------

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2

# všetky zdrojové súbory
SRC = main.c scanner.c parser.c ast.c symtable.c code_gen.c error.c
OBJ = $(SRC:.c=.o)

# výsledný program
BIN = ifj25

# --------------------------------------------
# Default target
# --------------------------------------------
all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# --------------------------------------------
# Individuálne závislosti
# --------------------------------------------
main.o: main.c scanner.h parser.h ast.h symtable.h error.h code_gen.h
scanner.o: scanner.c scanner.h error.h
parser.o: parser.c parser.h scanner.h ast.h error.h
ast.o: ast.c ast.h scanner.h error.h
symtable.o: symtable.c symtable.h
code_gen.o: code_gen.c code_gen.h ast.h parser.h error.h
error.o: error.c error.h

# --------------------------------------------
# Utility targets
# --------------------------------------------
clean:
	rm -f $(OBJ) $(BIN)

run: $(BIN)
	./$(BIN)

# --------------------------------------------
# Test targets
# --------------------------------------------
test-ok: $(BIN)
	@echo ">> OK tests"
	@ret=0; \
	for f in samples/ok_*.ifj; do \
	  printf "  - %s ... " "$$f"; \
	  ./$(BIN) < "$$f" >/dev/null 2>&1; ec=$$?; \
	  if [ $$ec -eq 0 ]; then echo "PASS"; else echo "FAIL (exit $$ec)"; ret=1; fi; \
	done; \
	exit $$ret

test-err: $(BIN)
	@echo ">> ERR tests"
	@ret=0; \
	for f in samples/err_*.ifj; do \
	  printf "  - %s ... " "$$f"; \
	  ./$(BIN) < "$$f" >/dev/null 2>&1; ec=$$?; \
	  if [ $$ec -ne 0 ]; then echo "PASS"; else echo "FAIL (exit $$ec)"; ret=1; fi; \
	done; \
	exit $$ret

test: test-ok test-err

.PHONY: all clean run test test-ok test-err

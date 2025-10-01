CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2

all: lexer_test

lexer_test: scanner.o main.o error.o
	$(CC) $(CFLAGS) -o $@ $^

scanner.o: scanner.c scanner.h error.h
main.o: main.c scanner.h error.h
error.o: error.c error.h

clean:
	rm -f *.o lexer_test

# - - - ------------------------ test runner ------------------------------------ - - -
test-ok: lexer_test
	@echo ">> OK tests"
	@ret=0; \
	for f in samples/ok_*.ifj; do \
	  printf "  - %s ... " "$$f"; \
	  ./lexer_test < "$$f" >/dev/null 2>&1; ec=$$?; \
	  if [ $$ec -eq 0 ]; then echo "PASS"; else echo "FAIL (exit $$ec)"; ret=1; fi; \
	done; \
	exit $$ret

test-err: lexer_test
	@echo ">> ERR tests"
	@ret=0; \
	for f in samples/err_*.ifj; do \
	  printf "  - %s ... " "$$f"; \
	  ./lexer_test < "$$f" >/dev/null 2>&1; ec=$$?; \
	  if [ $$ec -ne 0 ]; then echo "PASS"; else echo "FAIL (exit $$ec)"; ret=1; fi; \
	done; \
	exit $$ret

test: test-ok test-err
# - - - ------------------------------------------------------------------------------- - - -
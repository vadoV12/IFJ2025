# ---------------------------- Kompilátor a flagy ----------------------------
CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -g
TARGET  = ifj25

# ---------------------------- Zdroje a hlavičky -----------------------------
SRCS    = main.c parser.c scanner.c symtable.c ast.c semantic.c code_gen.c utils.c
OBJS    = $(SRCS:.c=.o)
HEADERS = parser.h scanner.h symtable.h ast.h error.h semantic.h code_gen.h utils.h

# ---------------------------- Test priečinky -------------------------------
SEMANTIC_TEST_DIR = semantic-tests
MOODLE_TEST_DIR   = moodle-tests
TEST_INPUT        = semantic-tests/test_overloading.ifj25

# ---------------------------- Default build --------------------------------
all: $(TARGET)

# Link
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Generic compile rule
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# ---------------------------- Spúšťanie / testy ----------------------------
# run s parsovaním/codegenom: make run ARGS="path.ifj"
run: $(TARGET)
	./$(TARGET) $(ARGS)

# lexer debug cez unified main: make run-lex ARGS="samples/ok_strings.ifj"
run-lex: $(TARGET)
	./$(TARGET) --lex $(ARGS)

# rýchly jednotkový test na súbor
test-one: $(TARGET)
	@echo "=== Testing: $(TEST_INPUT) ==="
	./$(TARGET) $(TEST_INPUT)

# Semantické testy (.ifj25 súbory)
semantic: $(TARGET)
	@echo "=== Semantic Analysis Tests ==="
	@ret=0; \
	if ls $(SEMANTIC_TEST_DIR)/*.ifj25 >/dev/null 2>&1; then \
	  for test in $(SEMANTIC_TEST_DIR)/*.ifj25; do \
	    printf "  %-35s -> " "$$(basename $$test)"; \
	    ./$(TARGET) "$$test" >/dev/null 2>&1; ec=$$?; \
	    if [ $$ec -eq 0 ]; then echo "✅ PASS"; else echo "❌ FAIL ($$ec)"; ret=1; fi; \
	  done; \
	else \
	  echo "  (no tests found in $(SEMANTIC_TEST_DIR))"; \
	fi; \
	exit $$ret

# Moodle testy (uprav príponu ak nie sú .wren)
moodle: $(TARGET)
	@echo "=== Moodle Tests ==="
	@ret=0; \
	if ls $(MOODLE_TEST_DIR)/*.wren >/dev/null 2>&1; then \
	  for test in $(MOODLE_TEST_DIR)/*.wren; do \
	    printf "  %-35s -> " "$$(basename $$test)"; \
	    ./$(TARGET) "$$test" >/dev/null 2>&1; ec=$$?; \
	    if [ $$ec -eq 0 ]; then echo "✅ PASS"; else echo "❌ FAIL ($$ec)"; ret=1; fi; \
	  done; \
	else \
	  echo "  (no tests found in $(MOODLE_TEST_DIR))"; \
	fi; \
	exit $$ret

# Lexer OK testy (samples/ok_*.ifj) – očakávajú návratový kód 0
test-ok: $(TARGET)
	@echo ">> OK lexer tests"
	@ret=0; \
	if ls samples/ok_*.ifj >/dev/null 2>&1; then \
	  for f in samples/ok_*.ifj; do \
	    printf "  - %s ... " "$$f"; \
	    ./$(TARGET) --lex "$$f" >/dev/null 2>&1; ec=$$?; \
	    if [ $$ec -eq 0 ]; then echo "PASS"; else echo "FAIL (exit $$ec)"; ret=1; fi; \
	  done; \
	else \
	  echo "  (no tests found in samples/)"; \
	fi; \
	exit $$ret

# Lexer ERR testy (samples/err_*.ifj) – očakávajú nenulový návratový kód
test-err: $(TARGET)
	@echo ">> ERR lexer tests"
	@ret=0; \
	if ls samples/err_*.ifj >/dev/null 2>&1; then \
	  for f in samples/err_*.ifj; do \
	    printf "  - %s ... " "$$f"; \
	    ./$(TARGET) --lex "$$f" >/dev/null 2>&1; ec=$$?; \
	    if [ $$ec -ne 0 ]; then echo "PASS"; else echo "FAIL (exit $$ec)"; ret=1; fi; \
	  done; \
	else \
	  echo "  (no tests found in samples/)"; \
	fi; \
	exit $$ret

# Agregovaný test – spustí oboje
test: test-ok test-err

# ---------------------------- Upratovanie ----------------------------------
clean:
	rm -f $(TARGET) $(OBJS)

# ---------------------------- PHONY ciele -----------------------------------
.PHONY: all run run-lex test-one semantic moodle test-ok test-err test clean

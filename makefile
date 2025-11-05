CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -g
TARGET = ifj25
TEST_INPUT = semantic-tests/test_overloading.ifj25

# Semantické testy
SEMANTIC_TEST_DIR = semantic-tests
MOODLE_TEST_DIR = moodle-tests

SRCS = main.c parser.c scanner.c symtable.c ast.c semantic.c code_gen.c utils.c
OBJS = $(SRCS:.c=.o)
HEADERS = parser.h scanner.h symtable.h ast.h error.h semantic.h code_gen.h utils.h

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main.o: main.c $(HEADERS)
	$(CC) $(CFLAGS) -c main.c

parser.o: parser.c $(HEADERS)
	$(CC) $(CFLAGS) -c parser.c

scanner.o: scanner.c scanner.h error.h
	$(CC) $(CFLAGS) -c scanner.c

symtable.o: symtable.c symtable.h
	$(CC) $(CFLAGS) -c symtable.c

ast.o: ast.c ast.h error.h
	$(CC) $(CFLAGS) -c ast.c

semantic.o: semantic.c semantic.h parser.h ast.h
	$(CC) $(CFLAGS) -c semantic.c

code_gen.o: code_gen.c code_gen.h parser.h ast.h
	$(CC) $(CFLAGS) -c code_gen.c

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c

test: $(TARGET)
	@echo "=== Test so súborom $(TEST_INPUT) ==="
	./$(TARGET) $(TEST_INPUT)

# Semantické testy
make-semantic: $(TARGET)
	@echo "=== Running All Semantic Tests ==="
	@for testfile in $(SEMANTIC_TEST_DIR)/*.ifj25; do \
		echo "Testing: $$testfile"; \
		./$(TARGET) "$$testfile"; \
		result=$$?; \
		if [ $$result -eq 0 ]; then \
			echo "✅ PASS: $$testfile"; \
		else \
			echo "❌ FAIL: $$testfile (Error code: $$result)"; \
		fi; \
		echo "------------------------"; \
	done

#testy z moodle
moodle: 
	@echo "=== Semantic Analysis Tests ==="
	@for test in $(MOODLE_TEST_DIR)/*.wren; do \
		printf "Testing %-30s -> " "$$(basename $$test)"; \
		./$(TARGET) "$$test" > /dev/null 2>&1; \
		if [ $$? -eq 0 ]; then \
			echo "✅ PASS"; \
		else \
			echo "❌ FAIL"; \
		fi; \
	done
# Test konkrétneho semantického súboru
test-semantic: $(TARGET)
	@echo "=== Testing: $(TEST_INPUT) ==="
	./$(TARGET) $(TEST_INPUT)

# Vypíš všetky dostupné testy
list-semantic-tests:
	@echo "=== Available Semantic Tests ==="
	@ls -la $(SEMANTIC_TEST_DIR)/*.ifj25

# Kompaktná verzia semantických testov
semantic: $(TARGET)
	@echo "=== Semantic Analysis Tests ==="
	@for test in $(SEMANTIC_TEST_DIR)/*ifj25; do \
		printf "Testing %-30s -> " "$$(basename $$test)"; \
		./$(TARGET) "$$test" > /dev/null 2>&1; \
		if [ $$? -eq 0 ]; then \
			echo "✅ PASS"; \
		else \
			echo "❌ FAIL"; \
		fi; \
	done

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: test clean make-semantic test-semantic list-semantic-tests semantic
CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -Iinclude -Isrc -Itest -g
SRC := $(wildcard src/*.c)
# Tests compile selected sources; start with aillio.c only
TEST_BIN := build/test_aillio

.PHONY: test clean
test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): test/test_main.c src/aillio.c
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ test/test_main.c src/aillio.c

clean:
	rm -rf build
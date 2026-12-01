CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -Iinclude -Isrc -Itest -g
LDLIBS ?= -lm
SRC := $(wildcard src/*.c)
# Tests compile selected sources; start with aillio.c only
TEST_BIN := build/test_aillio
TEST_SRCS := test/test_main.c test/test_crc32.c test/test_codec_r2.c test/test_codec_r1.c \
             test/test_mock_transport.c test/test_session.c test/mock_transport.c
TEST_OBJS := src/aillio.c src/session.c src/crc32_mpeg2.c src/codec_r2.c src/codec_r1.c

EXAMPLE_BIN := build/mock_roaster
EXAMPLE_SRCS := examples/mock_roaster.c test/mock_transport.c

.PHONY: test example clean
test: $(TEST_BIN)
	./$(TEST_BIN)

example: $(EXAMPLE_BIN)
	./$(EXAMPLE_BIN)

$(TEST_BIN): $(TEST_SRCS) $(TEST_OBJS)
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $(TEST_SRCS) $(TEST_OBJS) $(LDLIBS)

$(EXAMPLE_BIN): $(EXAMPLE_SRCS) $(TEST_OBJS)
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $(EXAMPLE_SRCS) $(TEST_OBJS) $(LDLIBS)

clean:
	rm -rf build
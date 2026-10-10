CC	     := gcc
BIN	     := ifj
SRC_DIR  := ./src
SRCS     := $(wildcard $(SRC_DIR)/*.c)
HDRS     := $(wildcard $(SRC_DIR)/*.h)
ALL_SRCS := $(SRCS) $(HDRS)
OBJS     := $(SRCS:.c=.o) # creates .o object files from every .c file
DEPS     := $(SRCS:.c=.d)

CFLAGS   := -std=c11 -Wall -Werror -Wpedantic -MMD -MP

.PHONY: all clean format

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $^ $(CFLAGS) -o $(BIN)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(BIN)
	$(CC) -g -Wall -Werror -pedantic tests/fsm_lexical_units.c src/fsm.o  -o ./tests/fsm_test
	./tests/fsm_test -v | ./tests/greenest
	rm ./tests/fsm_test

clean:
	rm -f $(OBJS) $(BIN) $(DEPS)

format:
	clang-format -i $(ALL_SRCS)
	clang-tidy --quiet $(SRCS) -- $(CFLAGS)

-include $(DEPS)

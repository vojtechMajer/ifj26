CC	     := gcc
BIN	     := ifj
SRC_DIR  := ./src
SRCS     := $(wildcard $(SRC_DIR)/*.c)
HDRS     := $(wildcard $(SRC_DIR)/*.h)
ALL_SRCS := $(SRCS) $(HDRS)
OBJS     := $(SRCS:.c=.o) # creates .o object files from every .c file
DEPS     := $(SRCS:.c=.d)
DOCS_DIR := ./documentation
DOC_MAIN := $(DOCS_DIR)/main.tex
NOT_DOCS := $(filter-out %.tex, $(wildcard $(DOCS_DIR)/*))

CFLAGS   := -g -std=c11 -Wall -Werror -Wpedantic -MMD -MP

.PHONY: all clean format

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $^ $(CFLAGS) -o $(BIN)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(BIN)
	$(CC) -g -Wall -Werror -pedantic tests/fsm_lexical_units.c src/fsm.o  -o ./tests/fsm_test
	./tests/fsm_test -v 3 | ./tests/greenest
	rm ./tests/fsm_test
	$(CC) -g -Wall -Werror -pedantic tests/scanner_tests.c src/scanner.o  src/fsm.o -o ./tests/scanner_tests
	./tests/scanner_tests -v 3 | ./tests/greenest
	rm ./tests/scanner_tests

clean:
	rm -f $(OBJS) $(BIN) $(DEPS)

format:
	clang-format -i $(filter-out fsm.c,$(SRCS))
	clang-tidy --quiet $(filter-out fsm.c,$(SRCS)) -- $(CFLAGS)

docs:
	latexmk -cd -pdf $(DOC_MAIN)

docs_clean:
	rm -f $(NOT_DOCS)

-include $(DEPS)

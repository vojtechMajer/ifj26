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

.PHONY: all clean format test

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $^ $(CFLAGS) -o $(BIN)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(BIN) test_scanner test_parser

test_scanner: $(BIN)
	$(CC) -g -Wall -Werror -pedantic tests/fsm_lexical_units.c src/fsm.o  -o ./tests/fsm_test
	./tests/fsm_test -v 3 | ./tests/greenest
	rm ./tests/fsm_test
	$(CC) -g -Wall -Werror -pedantic tests/scanner_tests.c src/scanner.o  src/fsm.o -o ./tests/scanner_tests
	./tests/scanner_tests -v 3 | ./tests/greenest
	rm ./tests/scanner_tests
	

test_parser: $(BIN)
	$(CC) -g -std=c11 -Wall -Werror -Wpedantic -MMD -MP -c tests/parser_tests.c -o tests/parser_tests.o
	$(CC) src/fsm.o src/parser.o src/scanner.o src/symtable.o tests/parser_tests.o ./src/precedence_sa.o ./src/helpful_structures.o ./src/ir.o ./src/codegen.o  -g -std=c11 -Wall -Werror -Wpedantic -MMD -MP -o tests/parser_test
	./tests/parser_test -v 3 | ./tests/greenest
	rm ./tests/parser_test

	$(CC) -std=c11 -Wall -Wextra -pedantic tests/psa_tests.c ./src/precedence_sa.o ./src/parser.o ./src/symtable.o ./src/helpful_structures.o ./src/ir.o ./src/codegen.o -o ./tests/test_psa
	./tests/test_psa -v 3 | ./tests/greenest
	rm ./tests/test_psa

test_codegen: $(BIN)
	$(CC) -g -std=c11 -Wall -Wextra -Werror -Wpedantic -Isrc src/ir.c src/codegen.c tests/test_codegen.c -o ./tests/test_codegen
	./tests/test_codegen | ./tests/greenest
	rm ./tests/test_codegen

clean:
	rm -f $(OBJS) $(BIN) $(DEPS)

format:
	clang-format -i $(filter-out fsm.c,$(SRCS))
#	clang-tidy --quiet $(filter-out fsm.c,$(SRCS)) -- $(CFLAGS)

docs:
	latexmk -cd -pdf $(DOC_MAIN)

docs_clean:
	rm -f $(NOT_DOCS)

-include $(DEPS)

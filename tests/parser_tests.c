#include <stdbool.h>
#include "greatest.h"
#include "../src/parser.h"
#include "../src/symtable.h"

#define DATA_BUFF_BASE_CAP 8
#define SYM_TABLE_DEFAULT_SIZE 31

FILE* setup_test_input(void) {
    FILE* input = tmpfile();
    if (input == NULL) {
        return NULL;
    }
    fputs("import ifj26.*\n\n/**\n  * comment test \n  *\n  */\ndef foo(n: int): int = \n  if n < 0 then\n    return\n  n\n\n@main def bar(): Unit = \n  foo(1)\n", input);
    rewind(input);
    return input;
}

FILE* setup_fun_param_test_input(void) {
    FILE* input = tmpfile();
    if (input == NULL) {
        return NULL;
    }
    fputs("n: int, foo: Unit, bar: Boolean, lolrofl: Double, __: String", input);
    rewind(input);
    return input;
}

TEST test_parser_init(void) {
    FILE* input_stream = setup_test_input();
    if (input_stream == NULL) {
        FAILm("Input file creation error");
    }

    Parser_t parser;
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    bool value = init_parser(&parser, &buff, sym_table, input_stream);
    unsigned int unit = sym_lookup(sym_table, "Unit");
    
    sym_table_free(sym_table);
    data_buff_free(&buff);
    fclose(input_stream);

    ASSERT_EQ(value, true);
    ASSERT(parser.current_token.type == IDENTIFIER_TOKEN);
    ASSERT(parser.next_token.type == IDENTIFIER_TOKEN);
    ASSERT_EQ(unit, parser.keyword_ids[9]);

    PASS();
}

TEST test_parser_prologue(void) {
    FILE* input_stream = setup_test_input();
    if (input_stream == NULL) {
        FAILm("Input file creation error");
    }

    Parser_t parser;
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    bool init = init_parser(&parser, &buff, sym_table, input_stream);
    ASSERT_EQ(init, true);
    bool value = parse_program_prologue(&parser, sym_table, &buff, input_stream);

    sym_table_free(sym_table);
    data_buff_free(&buff);
    fclose(input_stream);

    ASSERT_EQ(value, true);

    PASS();
}

TEST test_fun_params(void) {
    FILE* input_stream = setup_fun_param_test_input();
    if (input_stream == NULL) {
        FAILm("Input file creation error");
    }

    Parser_t parser;
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    bool init = init_parser(&parser, &buff, sym_table, input_stream);

    bool value = parse_fun_params(&parser, NULL, &buff, sym_table, input_stream);

    sym_table_free(sym_table);
    data_buff_free(&buff);
    fclose(input_stream);

    ASSERT_EQ(init, true);
    ASSERT_EQ(value, true);

    PASS();
}

TEST test_fun_list(void) {
    FILE* input_stream = setup_test_input();
    if (input_stream == NULL) {
        FAILm("Input file creation error");
    }

    Parser_t parser;
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    bool init = init_parser(&parser, &buff, sym_table, input_stream);
    bool prologue = parse_program_prologue(&parser, sym_table, &buff, input_stream);

    sym_insert(sym_table, "@main");

    bool value = parse_fun_list(&parser, NULL, &buff, sym_table, input_stream);

    sym_table_free(sym_table);
    data_buff_free(&buff);
    fclose(input_stream);

    ASSERT_EQ(init, true);
    ASSERT_EQ(prologue, true);
    ASSERT_EQ(value, true);

    PASS();
}

SUITE(parser_suite) {
    RUN_TEST(test_parser_init);
    RUN_TEST(test_parser_prologue);
    RUN_TEST(test_fun_params);
    RUN_TEST(test_fun_list);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(parser_suite);
    GREATEST_MAIN_END();
}
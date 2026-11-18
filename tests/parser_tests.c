#include <stdbool.h>
#include "greatest.h"
#include "../src/parser.h"
#include "../src/symtable.h"

#define DATA_BUFF_BASE_CAP 8
#define SYM_TABLE_DEFAULT_SIZE 51

typedef enum {
    INPUT_PROGRAM,
    INPUT_PROGRAM_WRONG,
    INPUT_PARAMS,
    INPUT_PARAMS_WRONG,
    FOR_LOOP
} Input_Choice_t;

FILE* setup_test_input(Input_Choice_t choice) {
    FILE* input = tmpfile();
    if (input == NULL) {
        return NULL;
    }

    if (choice == INPUT_PROGRAM) {
        fputs("import ifj26.*\n\n/**\n  * comment test \n  *\n  */\ndef foo(n: Int): Int = \n  if n < 0 then\n    return\n  n\n\n@main def bar(): Unit = \n  foo(1)\n", input);
    }
    if (choice == INPUT_PROGRAM_WRONG) {
        fputs("import ifj26.*\n\n/**\n  * comment test \n  *\n  */\ndef foo(n: Int): Int = \n  var __ : Int = 1_000_000\n  var 67 + 21 * 011 = __ * 67", input);
    }
    if (choice == INPUT_PARAMS) {
        fputs("n: Int, foo: Unit, bar: Boolean, lolrofl: Double, rofl: String .", input);
    }
    if (choice == INPUT_PARAMS_WRONG) {
        fputs("n: Int, foo: Unit, bar: Boolean, lolrofl: Double, rofl: String, 20: 999", input);
    }
    if (choice == FOR_LOOP) {
        fputs("for foo <- 1 until 5 do\n  print(foo+1)", input);
    }
    
    rewind(input);
    return input;
}

TEST test_parser_init(void) {
    FILE* input_stream = setup_test_input(INPUT_PROGRAM);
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
    FILE* input_stream = setup_test_input(INPUT_PROGRAM);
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
    FILE* input_stream = setup_test_input(INPUT_PARAMS);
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

TEST test_fun_params_wrong(void) {
    FILE* input_stream = setup_test_input(INPUT_PARAMS_WRONG);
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
    ASSERT_EQ(value, false);

    PASS();
}

TEST test_for_loop(void) {
    FILE* input_stream = setup_test_input(FOR_LOOP);
    if (input_stream == NULL) {
        FAILm("Input file creation error");
    }

    Parser_t parser;
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    bool init = init_parser(&parser, &buff, sym_table, input_stream);

    bool value = parse_loop(&parser, &buff, sym_table, input_stream);

    sym_table_free(sym_table);
    data_buff_free(&buff);
    fclose(input_stream);
    
    ASSERT_EQ(init, true);
    ASSERT_EQ(value, true);

    PASS();
}

TEST test_fun_list(void) {
    FILE* input_stream = setup_test_input(INPUT_PROGRAM);
    if (input_stream == NULL) {
        FAILm("Input file creation error");
    }

    Parser_t parser;
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    bool init = init_parser(&parser, &buff, sym_table, input_stream);
    bool prologue = parse_program_prologue(&parser, sym_table, &buff, input_stream);

    bool value = parse_fun_list(&parser, NULL, &buff, sym_table, input_stream);

    sym_table_free(sym_table);
    data_buff_free(&buff);
    fclose(input_stream);

    ASSERT_EQ(init, true);
    ASSERT_EQ(prologue, true);
    ASSERT_EQ(value, true);

    PASS();
}

TEST test_fun_list_wrong(void) {
    FILE* input_stream = setup_test_input(INPUT_PROGRAM_WRONG);
    if (input_stream == NULL) {
        FAILm("Input file creation error");
    }

    Parser_t parser;
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    bool init = init_parser(&parser, &buff, sym_table, input_stream);
    bool prologue = parse_program_prologue(&parser, sym_table, &buff, input_stream);

    bool value = parse_fun_list(&parser, NULL, &buff, sym_table, input_stream);

    sym_table_free(sym_table);
    data_buff_free(&buff);
    fclose(input_stream);

    ASSERT_EQ(init, true);
    ASSERT_EQ(prologue, true);
    ASSERT_EQ(value, false);

    PASS();
}

SUITE(parser_suite) {
    RUN_TEST(test_parser_init);
    RUN_TEST(test_parser_prologue);
    RUN_TEST(test_fun_params);
    RUN_TEST(test_fun_params_wrong);
    RUN_TEST(test_for_loop);
    RUN_TEST(test_fun_list);
    RUN_TEST(test_fun_list_wrong);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(parser_suite);
    GREATEST_MAIN_END();
}
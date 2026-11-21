#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "greatest.h"
#include "../src/parser.h"
#include "../src/symtable.h"

#define DATA_BUFF_BASE_CAP 8
#define SYM_TABLE_DEFAULT_SIZE 51

#define ARRAY_LEN(array) (sizeof(array) / sizeof((array)[0]))

/** Value of Rule_Case_t.end_token when the final token should not be checked */
#define NO_END_CHECK -2

/* ========================================================================= */
/* Test infrastructure                                                       */
/* ========================================================================= */

/**
 * @brief Everything a single parser test needs, created and destroyed together
 * so that a failing assertion never leaks resources
 */
typedef struct {
    FILE* input_stream;
    Parser_t parser;
    Data_buff_t buff;
    sym_table_t* sym_table;
} Test_Context_t;

/**
 * @brief Uniform signature of the grammar rule functions under test
 */
typedef bool (*Rule_Fn_t)(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief One input for one grammar rule
 *
 * name       suffix of the test name printed by greatest
 * rule       grammar rule function to call after init_parser
 * source     IFJ26 source text the rule starts parsing at
 * expected   true if the source is valid for the rule, false otherwise
 * end_token  token the parser must stop at after a successful parse (NO_END_CHECK to skip)
 */
typedef struct {
    const char* name;
    Rule_Fn_t rule;
    const char* source;
    bool expected;
    int end_token;
} Rule_Case_t;

/**
 * @brief One whole program passed to parse_program
 *
 * return_code is the expected value of parser.return_code (0 = no lexical error, 1 = lexical error)
 */
typedef struct {
    const char* name;
    const char* source;
    bool expected;
    unsigned int return_code;
} Program_Case_t;

FILE* setup_test_input(const char* source) {
    FILE* input = tmpfile();
    if (input == NULL) {
        return NULL;
    }

    fputs(source, input);
    rewind(input);
    return input;
}

/**
 * @brief Declares initialized variables used by expressions in the rule tests
 * a: Int, b: Double, c: Boolean, s: String
 */
static void declare_test_variables(sym_table_t* sym_table) {
    const char* names[] = {"a", "b", "c", "s"};
    const sym_type_t types[] = {INT, DOUBLE, BOOL, STRING};

    for (size_t i = 0; i < ARRAY_LEN(names); i++) {
        unsigned int key = sym_insert(sym_table, names[i]);
        sym_set_type_t(sym_table, key, types[i]);
        sym_set_initilized(sym_table, key, 1);
    }
}

static bool context_open(Test_Context_t* ctx, const char* source, bool declare_variables) {
    ctx->input_stream = setup_test_input(source);
    if (ctx->input_stream == NULL) {
        return false;
    }

    ctx->buff = data_buff_init(DATA_BUFF_BASE_CAP);
    ctx->sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
    if (ctx->buff.data == NULL || ctx->sym_table == NULL) {
        data_buff_free(&ctx->buff);
        sym_table_free(ctx->sym_table);
        fclose(ctx->input_stream);
        return false;
    }

    if (declare_variables) {
        declare_test_variables(ctx->sym_table);
    }
    return true;
}

/**
 * @brief Frees the context, destroy_parser must be false after parse_program,
 * which already destroys the parser itself
 */
static void context_close(Test_Context_t* ctx, bool destroy_parser) {
    if (destroy_parser) {
        parser_destroy(&ctx->parser);
    }
    sym_table_free(ctx->sym_table);
    data_buff_free(&ctx->buff);
    fclose(ctx->input_stream);
}

/* Wrappers giving rule functions with a different signature the Rule_Fn_t signature */

static bool rule_prologue(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    return parse_program_prologue(parser, sym_table, buff, input_stream);
}

static bool rule_type(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    (void)buff;
    (void)input_stream;
    sym_type_t type;
    return parse_type(&parser->current_token, sym_table, &type, parser->keyword_ids);
}

static bool rule_optional_type(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    sym_type_t type;
    return parse_optional_type(parser, buff, &type, sym_table, input_stream);
}

static bool rule_optional_semicolon(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    (void)sym_table;
    return parse_optional_semicolon(parser, buff, input_stream);
}

/* ========================================================================= */
/* Parametrized tests                                                        */
/* ========================================================================= */

TEST test_rule_case(const Rule_Case_t* test_case) {
    Test_Context_t ctx;
    if (!context_open(&ctx, test_case->source, true)) {
        FAILm("Test context creation error");
    }

    bool init = init_parser(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    bool value = init && test_case->rule(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    int end_token = (int)ctx.parser.current_token.type;

    context_close(&ctx, true);

    ASSERTm("init_parser failed", init);
    ASSERT_EQm(test_case->source, test_case->expected, value);
    if (value && test_case->end_token != NO_END_CHECK) {
        ASSERT_EQ_FMTm("parser stopped at an unexpected token", test_case->end_token, end_token, "%d");
    }

    PASS();
}

TEST test_program_case(const Program_Case_t* test_case) {
    Test_Context_t ctx;
    if (!context_open(&ctx, test_case->source, false)) {
        FAILm("Test context creation error");
    }

    bool value = parse_program(&ctx.parser, ctx.sym_table, &ctx.buff, ctx.input_stream);
    unsigned int return_code = ctx.parser.return_code;

    context_close(&ctx, false);

    ASSERT_EQm(test_case->source, test_case->expected, value);
    ASSERT_EQ_FMTm("unexpected return code", test_case->return_code, return_code, "%u");

    PASS();
}

static void run_rule_cases(const Rule_Case_t* cases, size_t count) {
    for (size_t i = 0; i < count; i++) {
        greatest_set_test_suffix(cases[i].name);
        RUN_TEST1(test_rule_case, &cases[i]);
    }
}

static void run_program_cases(const Program_Case_t* cases, size_t count) {
    for (size_t i = 0; i < count; i++) {
        greatest_set_test_suffix(cases[i].name);
        RUN_TEST1(test_program_case, &cases[i]);
    }
}

/* ========================================================================= */
/* Test cases for the individual grammar rules                              */
/* ========================================================================= */

static const Rule_Case_t prologue_cases[] = {
    {"valid", rule_prologue, "import ifj26.*", true, EOF_TOKEN},
    {"valid_followed_by_def", rule_prologue, "import ifj26.*\ndef", true, IDENTIFIER_TOKEN},
    {"valid_with_comments", rule_prologue, "/* block */ import ifj26.* // line\n", true, EOF_TOKEN},
    {"invalid_empty", rule_prologue, "", false, NO_END_CHECK},
    {"invalid_missing_import", rule_prologue, "ifj26.*", false, NO_END_CHECK},
    {"invalid_misspelled_import", rule_prologue, "imports ifj26.*", false, NO_END_CHECK},
    {"invalid_wrong_module", rule_prologue, "import ifj25.*", false, NO_END_CHECK},
    {"invalid_missing_dot", rule_prologue, "import ifj26*", false, NO_END_CHECK},
    {"invalid_missing_asterisk", rule_prologue, "import ifj26.", false, NO_END_CHECK},
    {"invalid_plus_instead_of_asterisk", rule_prologue, "import ifj26.+", false, NO_END_CHECK},
};

static const Rule_Case_t type_cases[] = {
    {"valid_int", rule_type, "Int", true, NO_END_CHECK},
    {"valid_double", rule_type, "Double", true, NO_END_CHECK},
    {"valid_string", rule_type, "String", true, NO_END_CHECK},
    {"valid_unit", rule_type, "Unit", true, NO_END_CHECK},
    {"valid_boolean", rule_type, "Boolean", true, NO_END_CHECK},
    {"invalid_lowercase", rule_type, "int", false, NO_END_CHECK},
    {"invalid_unknown", rule_type, "Integer", false, NO_END_CHECK},
    {"invalid_variable", rule_type, "a", false, NO_END_CHECK},
    {"invalid_keyword", rule_type, "def", false, NO_END_CHECK},
    {"invalid_number", rule_type, "5", false, NO_END_CHECK},
    {"invalid_unit_literal", rule_type, "()", false, NO_END_CHECK},
};

static const Rule_Case_t optional_type_cases[] = {
    {"valid_absent", rule_optional_type, "= 1", true, ASSIGMENT_TOKEN},
    {"valid_int", rule_optional_type, ": Int = 1", true, ASSIGMENT_TOKEN},
    {"valid_double", rule_optional_type, ": Double = 1.0", true, ASSIGMENT_TOKEN},
    {"invalid_unknown_type", rule_optional_type, ": Foo = 1", false, NO_END_CHECK},
    {"invalid_missing_type", rule_optional_type, ": = 1", false, NO_END_CHECK},
    {"invalid_number_type", rule_optional_type, ": 5 = 1", false, NO_END_CHECK},
};

static const Rule_Case_t current_param_cases[] = {
    {"valid_int", parse_current_param, "n: Int", true, NO_END_CHECK},
    {"valid_string", parse_current_param, "text: String", true, NO_END_CHECK},
    {"valid_boolean", parse_current_param, "flag: Boolean", true, NO_END_CHECK},
    {"invalid_missing_colon", parse_current_param, "n Int", false, NO_END_CHECK},
    {"invalid_missing_type", parse_current_param, "n: )", false, NO_END_CHECK},
    {"invalid_unknown_type", parse_current_param, "n: Foo", false, NO_END_CHECK},
    {"invalid_number_name", parse_current_param, "5: Int", false, NO_END_CHECK},
    {"invalid_keyword_name", parse_current_param, "if: Int", false, NO_END_CHECK},
};

/* parse_fun_params starts right after the opening brace */
static const Rule_Case_t fun_params_cases[] = {
    {"valid_empty", parse_fun_params, ")", true, CLOSING_BRACE_TOKEN},
    {"valid_single", parse_fun_params, "n: Int)", true, CLOSING_BRACE_TOKEN},
    {"valid_all_types", parse_fun_params, "n: Int, foo: Unit, bar: Boolean, lolrofl: Double, rofl: String)", true, CLOSING_BRACE_TOKEN},
    {"invalid_number_param", parse_fun_params, "n: Int, foo: Unit, bar: Boolean, lolrofl: Double, rofl: String, 20: 999)", false, NO_END_CHECK},
    {"invalid_trailing_comma", parse_fun_params, "n: Int,)", false, NO_END_CHECK},
    {"invalid_double_comma", parse_fun_params, "n: Int,, m: Int)", false, NO_END_CHECK},
    {"invalid_missing_type", parse_fun_params, "n:)", false, NO_END_CHECK},
    {"invalid_unknown_type", parse_fun_params, "n: Int, m: Float)", false, NO_END_CHECK},
};

static const Rule_Case_t fun_def_start_cases[] = {
    {"valid_def", parse_fun_def_start, "def foo", true, IDENTIFIER_TOKEN},
    {"valid_main_def", parse_fun_def_start, "@main def foo", true, IDENTIFIER_TOKEN},
    {"invalid_missing_def", parse_fun_def_start, "foo", false, NO_END_CHECK},
    {"invalid_main_without_def", parse_fun_def_start, "@main foo", false, NO_END_CHECK},
    {"invalid_main_followed_by_number", parse_fun_def_start, "@main 5", false, NO_END_CHECK},
    {"invalid_number", parse_fun_def_start, "5", false, NO_END_CHECK},
    {"invalid_val", parse_fun_def_start, "val x", false, NO_END_CHECK},
};

/* parse_fun_def starts at the function name, right after def */
static const Rule_Case_t fun_def_cases[] = {
    {"valid_unit_params", parse_fun_def, "foo(): Unit = ()", true, EOF_TOKEN},
    {"valid_spaced_empty_params", parse_fun_def, "foo( ): Unit = ()", true, EOF_TOKEN},
    {"valid_no_return_type", parse_fun_def, "foo() = ()", true, EOF_TOKEN},
    {"valid_params", parse_fun_def, "foo(n: Int, m: Double): Int = return 1", true, EOF_TOKEN},
    {"valid_param_used_in_body", parse_fun_def, "foo(n: Int): Int = return n + 1", true, EOF_TOKEN},
    {"valid_declaration_body", parse_fun_def, "foo(): Unit = val x = 1 + 2", true, EOF_TOKEN},
    {"invalid_missing_name", parse_fun_def, "(): Unit = ()", false, NO_END_CHECK},
    {"invalid_missing_params", parse_fun_def, "foo: Unit = ()", false, NO_END_CHECK},
    {"invalid_unclosed_params", parse_fun_def, "foo(n: Int: Unit = ()", false, NO_END_CHECK},
    {"invalid_bad_param", parse_fun_def, "foo(5): Unit = ()", false, NO_END_CHECK},
    {"invalid_missing_colon", parse_fun_def, "foo() Unit = ()", false, NO_END_CHECK},
    {"invalid_unknown_return_type", parse_fun_def, "foo(): Integer = ()", false, NO_END_CHECK},
    {"invalid_missing_assignment", parse_fun_def, "foo(): Unit ()", false, NO_END_CHECK},
    {"invalid_missing_body", parse_fun_def, "foo(): Unit =", false, NO_END_CHECK},
};

static const Rule_Case_t fun_list_cases[] = {
    {"valid_empty", parse_fun_list, "", true, EOF_TOKEN},
    {"valid_single", parse_fun_list, "def f() = ()", true, EOF_TOKEN},
    {"valid_main", parse_fun_list, "@main def main(): Unit = ()", true, EOF_TOKEN},
    {"valid_two_functions", parse_fun_list, "def f() = ()\n@main def main(): Unit = ()", true, EOF_TOKEN},
    {"invalid_bad_header", parse_fun_list, "def f( = ()", false, NO_END_CHECK},
    {"invalid_second_function_bad", parse_fun_list, "def f() = ()\ndef g(): = ()", false, NO_END_CHECK},
    {"invalid_main_without_def", parse_fun_list, "@main f() = ()", false, NO_END_CHECK},
};

static const Rule_Case_t var_declaration_cases[] = {
    {"valid_val", parse_var_declaration, "val x = 1", true, EOF_TOKEN},
    {"valid_var_typed", parse_var_declaration, "var x: Int = 1 + 2 * 3", true, EOF_TOKEN},
    {"valid_double", parse_var_declaration, "val x: Double = 1.5", true, EOF_TOKEN},
    {"valid_string", parse_var_declaration, "val x: String = \"abc\"", true, EOF_TOKEN},
    {"valid_variable_expression", parse_var_declaration, "val x = a * (a - 1)", true, EOF_TOKEN},
    {"valid_boolean_expression", parse_var_declaration, "val x: Boolean = a < 5 && c", true, EOF_TOKEN},
    {"valid_stops_at_semicolon", parse_var_declaration, "val x = 1; val y = 2", true, SEMICOLON_TOKEN},
    {"invalid_missing_name", parse_var_declaration, "val = 1", false, NO_END_CHECK},
    {"invalid_number_name", parse_var_declaration, "val 5 = 1", false, NO_END_CHECK},
    {"invalid_missing_assignment", parse_var_declaration, "val x 1", false, NO_END_CHECK},
    {"invalid_missing_type", parse_var_declaration, "val x: = 1", false, NO_END_CHECK},
    {"invalid_unknown_type", parse_var_declaration, "val x: Foo = 1", false, NO_END_CHECK},
    {"invalid_missing_expression", parse_var_declaration, "val x =", false, NO_END_CHECK},
    {"invalid_incomplete_expression", parse_var_declaration, "val x = 1 +", false, NO_END_CHECK},
    {"invalid_undeclared_variable", parse_var_declaration, "val x = undeclared + 1", false, NO_END_CHECK},
    {"invalid_operand_types", parse_var_declaration, "val x = a + s", false, NO_END_CHECK},
    {"invalid_declared_type_mismatch", parse_var_declaration, "val x: String = 1", false, NO_END_CHECK},
    {"invalid_not_a_declaration", parse_var_declaration, "a = 1", false, NO_END_CHECK},
};

/* parse_id_command_rest starts at the identifier */
static const Rule_Case_t id_command_cases[] = {
    {"valid_assignment", parse_id_command_rest, "a = 1", true, EOF_TOKEN},
    {"valid_assignment_expression", parse_id_command_rest, "a = a * 2 + 1", true, EOF_TOKEN},
    {"valid_call_unit", parse_id_command_rest, "f()", true, EOF_TOKEN},
    {"valid_call_spaced_empty", parse_id_command_rest, "f( )", true, EOF_TOKEN},
    {"valid_call_one_arg", parse_id_command_rest, "f(a)", true, EOF_TOKEN},
    {"valid_call_two_args", parse_id_command_rest, "f(a, 1 + 2)", true, EOF_TOKEN},
    {"invalid_missing_operator", parse_id_command_rest, "a 1", false, NO_END_CHECK},
    {"invalid_missing_expression", parse_id_command_rest, "a =", false, NO_END_CHECK},
    {"invalid_undeclared_in_expression", parse_id_command_rest, "a = zz", false, NO_END_CHECK},
    {"invalid_unclosed_call", parse_id_command_rest, "f(a", false, NO_END_CHECK},
    {"invalid_call_trailing_comma", parse_id_command_rest, "f(a,)", false, NO_END_CHECK},
};

/* parse_range_spec starts at to / until */
static const Rule_Case_t range_spec_cases[] = {
    {"valid_to", parse_range_spec, "to 10 do", true, IDENTIFIER_TOKEN},
    {"valid_until", parse_range_spec, "until a + 1 do", true, IDENTIFIER_TOKEN},
    {"valid_to_by", parse_range_spec, "to 10 by 2 do", true, IDENTIFIER_TOKEN},
    {"invalid_unknown_keyword", parse_range_spec, "upto 10 do", false, NO_END_CHECK},
    {"invalid_missing_expression", parse_range_spec, "to do", false, NO_END_CHECK},
};

/* parse_guards starts after the range, at if or do */
static const Rule_Case_t guards_cases[] = {
    {"valid_none", parse_guards, "do", true, IDENTIFIER_TOKEN},
    {"valid_single", parse_guards, "if a > 2 do", true, IDENTIFIER_TOKEN},
    {"valid_multiple", parse_guards, "if a > 2 if c do", true, IDENTIFIER_TOKEN},
    {"invalid_missing_condition", parse_guards, "if do", false, NO_END_CHECK},
};

static const Rule_Case_t loop_cases[] = {
    {"valid_while", parse_loop, "while a < 10 do ()", true, EOF_TOKEN},
    {"valid_while_declaration_body", parse_loop, "while c do val x = 1", true, EOF_TOKEN},
    {"valid_for_to", parse_loop, "for i <- 1 to 10 do ()", true, EOF_TOKEN},
    {"valid_for_until", parse_loop, "for i <- 0 until a do ()", true, EOF_TOKEN},
    {"valid_for_by", parse_loop, "for i <- 1 to 10 by 2 do ()", true, EOF_TOKEN},
    {"valid_for_guard", parse_loop, "for i <- 1 to 10 if c do ()", true, EOF_TOKEN},
    {"valid_for_expressions", parse_loop, "for foo <- 1+2 until 5+2 do ()", true, EOF_TOKEN},
    {"invalid_while_missing_condition", parse_loop, "while do ()", false, NO_END_CHECK},
    {"invalid_while_missing_do", parse_loop, "while a < 10 ()", false, NO_END_CHECK},
    {"invalid_while_missing_body", parse_loop, "while c do", false, NO_END_CHECK},
    {"invalid_for_missing_variable", parse_loop, "for <- 1 to 10 do ()", false, NO_END_CHECK},
    {"invalid_for_missing_arrow", parse_loop, "for i 1 to 10 do ()", false, NO_END_CHECK},
    {"invalid_for_missing_range", parse_loop, "for i <- 1 do ()", false, NO_END_CHECK},
    {"invalid_for_missing_do", parse_loop, "for i <- 1 to 10 ()", false, NO_END_CHECK},
    {"invalid_not_a_loop", parse_loop, "if c then ()", false, NO_END_CHECK},
};

static const Rule_Case_t optional_else_cases[] = {
    {"valid_absent_at_eof", parse_optional_else, "", true, EOF_TOKEN},
    {"valid_absent_before_statement", parse_optional_else, "a = 1", true, IDENTIFIER_TOKEN},
    {"valid_else", parse_optional_else, "else ()", true, EOF_TOKEN},
    {"valid_else_after_semicolon", parse_optional_else, "else ; ()", true, EOF_TOKEN},
    {"invalid_else_without_block", parse_optional_else, "else", false, NO_END_CHECK},
};

static const Rule_Case_t branching_cases[] = {
    {"valid_if_then", parse_branching, "if c then ()", true, EOF_TOKEN},
    {"valid_if_else", parse_branching, "if a < 5 then () else ()", true, EOF_TOKEN},
    {"valid_declarations", parse_branching, "if c then val x = 1 else val y = 2", true, EOF_TOKEN},
    {"valid_nested", parse_branching, "if c then if a == 1 then () else ()", true, EOF_TOKEN},
    {"invalid_missing_condition", parse_branching, "if then ()", false, NO_END_CHECK},
    {"invalid_missing_then", parse_branching, "if c ()", false, NO_END_CHECK},
    {"invalid_missing_body", parse_branching, "if c then", false, NO_END_CHECK},
    {"invalid_else_missing_body", parse_branching, "if c then () else", false, NO_END_CHECK},
    {"invalid_not_an_if", parse_branching, "while c do ()", false, NO_END_CHECK},
};

/* parse_optional_semicolon starts at the first semicolon */
static const Rule_Case_t optional_semicolon_cases[] = {
    {"valid_single", rule_optional_semicolon, "; a", true, IDENTIFIER_TOKEN},
    {"valid_multiple", rule_optional_semicolon, ";;; a", true, IDENTIFIER_TOKEN},
    {"valid_at_end", rule_optional_semicolon, "; ;", true, EOF_TOKEN},
};

static const Rule_Case_t block_cases[] = {
    {"valid_unit", parse_block, "()", true, EOF_TOKEN},
    {"valid_return", parse_block, "return", true, EOF_TOKEN},
    {"valid_return_expression", parse_block, "return a + 1", true, EOF_TOKEN},
    {"valid_declaration", parse_block, "val x = 1", true, EOF_TOKEN},
    {"valid_sequence", parse_block, "val x = 1; val y = 2", true, EOF_TOKEN},
    {"valid_sequence_extra_semicolons", parse_block, "val x = 1;; ; val y = 2", true, EOF_TOKEN},
    {"valid_declared_variable_used", parse_block, "val x = 1; val y = x + 1", true, EOF_TOKEN},
    {"valid_assignment", parse_block, "a = 1", true, EOF_TOKEN},
    {"valid_call", parse_block, "f(a)", true, EOF_TOKEN},
    {"valid_while", parse_block, "while c do ()", true, EOF_TOKEN},
    {"valid_for", parse_block, "for i <- 1 to 3 do ()", true, EOF_TOKEN},
    {"valid_if", parse_block, "if c then () else ()", true, EOF_TOKEN},
    {"invalid_empty", parse_block, "", false, NO_END_CHECK},
    {"invalid_expression_statement", parse_block, "1 + 2", false, NO_END_CHECK},
    {"invalid_keyword_statement", parse_block, "then", false, NO_END_CHECK},
    {"invalid_assignment_to_number", parse_block, "5 = 1", false, NO_END_CHECK},
    {"invalid_second_statement", parse_block, "val x = 1; val = 2", false, NO_END_CHECK},
};

/* ========================================================================= */
/* Test cases for whole programs                                             */
/* ========================================================================= */

static const Program_Case_t program_cases[] = {
    {"valid_minimal", "import ifj26.*\n@main def main(): Unit = ()\n", true, 0},
    {"valid_only_prologue", "import ifj26.*\n", true, 0},
    {"valid_comments", "import ifj26.*\n// line comment\n/* block */ @main def main(): Unit = ()\n", true, 0},
    {"valid_two_functions", "import ifj26.*\ndef f(n: Int): Int = return 1\n@main def main(): Unit = ()\n", true, 0},
    {"valid_statements", "import ifj26.*\n@main def main(): Unit = val x = 1 + 2; val y: Double = 2.5\n", true, 0},
    {"valid_newline_separated", "import ifj26.*\n\n/**\n  * comment test \n  *\n  */\ndef foo(n: Int): Int = \n  if n < 0 then\n    return\n  n\n\n@main def bar(): Unit = \n  foo(1)\n", true, 0},
    {"invalid_empty", "", false, 0},
    {"invalid_missing_prologue", "@main def main(): Unit = ()\n", false, 0},
    {"invalid_trailing_tokens", "import ifj26.*\n@main def main(): Unit = () )\n", false, 0},
    {"invalid_main_without_def", "import ifj26.*\n@main foo\n", false, 0},
    {"invalid_missing_body", "import ifj26.*\n@main def main(): Unit =\n", false, 0},
    {"invalid_expressions", "import ifj26.*\n\n/**\n  * comment test \n  *\n  */\ndef foo(n: Int): Int = \n  var __ : Int = 1_000_000\n  var 67 + 21 * 011 = __ * 67", false, 0},
    {"invalid_lexical_error_in_header", "import ifj26.*\ndef f$() = ()\n", false, 1},
    {"invalid_lexical_error_in_expression", "import ifj26.*\ndef f() = val x = 1 $ 2\n", false, 1},
};

/* ========================================================================= */
/* Unit tests of the token handling functions                                */
/* ========================================================================= */

TEST test_parser_init(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "import ifj26.*", false)) {
        FAILm("Test context creation error");
    }

    bool value = init_parser(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    Token_Type_t current_type = ctx.parser.current_token.type;
    Token_Type_t next_type = ctx.parser.next_token.type;
    unsigned int return_code = ctx.parser.return_code;
    bool keywords_match = ctx.parser.keyword_ids[UNIT_IDX] == sym_lookup(ctx.sym_table, "Unit") &&
                          ctx.parser.keyword_ids[DEF_IDX] == sym_lookup(ctx.sym_table, "def") &&
                          ctx.parser.keyword_ids[IMPORT_IDX] == sym_lookup(ctx.sym_table, "import") &&
                          ctx.parser.keyword_ids[WHILE_IDX] == sym_lookup(ctx.sym_table, "while");
    bool main_valid = is_key_valid(ctx.sym_table, ctx.parser.keyword_ids[MAIN_IDX]);

    context_close(&ctx, true);

    ASSERT_EQ(true, value);
    ASSERT_EQ(IDENTIFIER_TOKEN, current_type);
    ASSERT_EQ(IDENTIFIER_TOKEN, next_type);
    ASSERT_EQ(0, return_code);
    ASSERTm("keyword ids do not match the symbol table", keywords_match);
    ASSERTm("@main is not in the symbol table", main_valid);

    PASS();
}

TEST test_parser_init_null_arguments(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "import ifj26.*", false)) {
        FAILm("Test context creation error");
    }

    bool null_parser = init_parser(NULL, &ctx.buff, ctx.sym_table, ctx.input_stream);
    bool null_buff = init_parser(&ctx.parser, NULL, ctx.sym_table, ctx.input_stream);

    context_close(&ctx, false);

    ASSERT_FALSE(null_parser);
    ASSERT_FALSE(null_buff);

    PASS();
}

TEST test_parser_init_lexical_error(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "$ import", false)) {
        FAILm("Test context creation error");
    }

    bool value = init_parser(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    unsigned int return_code = ctx.parser.return_code;

    context_close(&ctx, true);

    ASSERT_FALSE(value);
    ASSERT_EQ(1, return_code);

    PASS();
}

TEST test_request_token_skips_comments(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "/* block */ // line\n /* multi\n line */ x", false)) {
        FAILm("Test context creation error");
    }

    Token_t token = {0};
    unsigned int return_code = 0;
    bool value = request_token(&token, &return_code, &ctx.buff, ctx.input_stream);
    Token_Type_t type = token.type;
    bool is_x = type == IDENTIFIER_TOKEN && strcmp(token.data.string.data, "x") == 0;

    token_free(token);
    context_close(&ctx, false);

    ASSERT_EQ(true, value);
    ASSERT_EQ(IDENTIFIER_TOKEN, type);
    ASSERTm("comments were not skipped", is_x);
    ASSERT_EQ(0, return_code);

    PASS();
}

TEST test_request_token_invalid(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "$", false)) {
        FAILm("Test context creation error");
    }

    Token_t token = {0};
    unsigned int return_code = 0;
    bool value = request_token(&token, &return_code, &ctx.buff, ctx.input_stream);

    context_close(&ctx, false);

    ASSERT_FALSE(value);
    ASSERT_EQ(1, return_code);

    PASS();
}

TEST test_advance_token_shifts_tokens(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "x = 1", false)) {
        FAILm("Test context creation error");
    }

    bool init = init_parser(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    Token_Type_t first_current = ctx.parser.current_token.type;
    Token_Type_t first_next = ctx.parser.next_token.type;

    bool second = advance_token(&ctx.parser, &ctx.buff, ctx.input_stream);
    Token_Type_t second_current = ctx.parser.current_token.type;
    Token_Type_t second_next = ctx.parser.next_token.type;

    bool third = advance_token(&ctx.parser, &ctx.buff, ctx.input_stream);
    Token_Type_t third_current = ctx.parser.current_token.type;
    int third_value = ctx.parser.current_token.data.integer;
    Token_Type_t third_next = ctx.parser.next_token.type;

    bool fourth = advance_token(&ctx.parser, &ctx.buff, ctx.input_stream);
    bool fifth = advance_token(&ctx.parser, &ctx.buff, ctx.input_stream);
    Token_Type_t fifth_current = ctx.parser.current_token.type;

    context_close(&ctx, true);

    ASSERT_EQ(true, init);
    ASSERT_EQ(IDENTIFIER_TOKEN, first_current);
    ASSERT_EQ(ASSIGMENT_TOKEN, first_next);

    ASSERT_EQ(true, second);
    ASSERT_EQ(ASSIGMENT_TOKEN, second_current);
    ASSERT_EQ(INTEGER_TOKEN, second_next);

    ASSERT_EQ(true, third);
    ASSERT_EQ(INTEGER_TOKEN, third_current);
    ASSERT_EQ(1, third_value);
    ASSERT_EQ(EOF_TOKEN, third_next);

    /* advancing past the end keeps returning EOF */
    ASSERT_EQ(true, fourth);
    ASSERT_EQ(true, fifth);
    ASSERT_EQ(EOF_TOKEN, fifth_current);

    PASS();
}

TEST test_advance_token_lexical_error(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "x y $", false)) {
        FAILm("Test context creation error");
    }

    bool init = init_parser(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    bool value = advance_token(&ctx.parser, &ctx.buff, ctx.input_stream);
    unsigned int return_code = ctx.parser.return_code;

    context_close(&ctx, true);

    ASSERT_EQ(true, init);
    ASSERT_FALSE(value);
    ASSERT_EQ(1, return_code);

    PASS();
}

TEST test_var_declaration_registers_symbol(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "var x: Int = 5", false)) {
        FAILm("Test context creation error");
    }

    bool init = init_parser(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    bool value = init && parse_var_declaration(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    unsigned int key = sym_lookup(ctx.sym_table, "x");
    bool declared = is_key_valid(ctx.sym_table, key);
    sym_type_t type = sym_get_type_t(ctx.sym_table, key);
    char initialized = sym_get_initilized(ctx.sym_table, key);

    context_close(&ctx, true);

    ASSERT_EQ(true, value);
    ASSERTm("declared variable is missing from the symbol table", declared);
    ASSERT_EQm("declared variable has the wrong type", INT, type);
    ASSERTm("declared variable is not marked as initialized", initialized);

    PASS();
}

/* ========================================================================= */
/* Suites and main                                                           */
/* ========================================================================= */

SUITE(token_handling_suite) {
    RUN_TEST(test_parser_init);
    RUN_TEST(test_parser_init_null_arguments);
    RUN_TEST(test_parser_init_lexical_error);
    RUN_TEST(test_request_token_skips_comments);
    RUN_TEST(test_request_token_invalid);
    RUN_TEST(test_advance_token_shifts_tokens);
    RUN_TEST(test_advance_token_lexical_error);
}

SUITE(prologue_suite) {
    run_rule_cases(prologue_cases, ARRAY_LEN(prologue_cases));
}

SUITE(function_definition_suite) {
    run_rule_cases(type_cases, ARRAY_LEN(type_cases));
    run_rule_cases(current_param_cases, ARRAY_LEN(current_param_cases));
    run_rule_cases(fun_params_cases, ARRAY_LEN(fun_params_cases));
    run_rule_cases(fun_def_start_cases, ARRAY_LEN(fun_def_start_cases));
    run_rule_cases(fun_def_cases, ARRAY_LEN(fun_def_cases));
    run_rule_cases(fun_list_cases, ARRAY_LEN(fun_list_cases));
}

SUITE(declaration_suite) {
    run_rule_cases(optional_type_cases, ARRAY_LEN(optional_type_cases));
    run_rule_cases(var_declaration_cases, ARRAY_LEN(var_declaration_cases));
    RUN_TEST(test_var_declaration_registers_symbol);
}

SUITE(command_suite) {
    run_rule_cases(id_command_cases, ARRAY_LEN(id_command_cases));
    run_rule_cases(optional_semicolon_cases, ARRAY_LEN(optional_semicolon_cases));
    run_rule_cases(block_cases, ARRAY_LEN(block_cases));
}

SUITE(control_flow_suite) {
    run_rule_cases(range_spec_cases, ARRAY_LEN(range_spec_cases));
    run_rule_cases(guards_cases, ARRAY_LEN(guards_cases));
    run_rule_cases(loop_cases, ARRAY_LEN(loop_cases));
    run_rule_cases(optional_else_cases, ARRAY_LEN(optional_else_cases));
    run_rule_cases(branching_cases, ARRAY_LEN(branching_cases));
}

SUITE(program_suite) {
    run_program_cases(program_cases, ARRAY_LEN(program_cases));
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(token_handling_suite);
    RUN_SUITE(prologue_suite);
    RUN_SUITE(function_definition_suite);
    RUN_SUITE(declaration_suite);
    RUN_SUITE(command_suite);
    RUN_SUITE(control_flow_suite);
    RUN_SUITE(program_suite);
    GREATEST_MAIN_END();
}

/*
 * ============================================================================
 * INFORMACE O GENEROVÁNÍ KÓDU POMOCÍ AI
 * ============================================================================
 * Tento testovací soubor byl vygenerován pomocí umělé inteligence (AI).
 * Použitý model: Claude Opus 5.5
 *
 * Znění promptu:
 * "Improve the unit tests in the file and add new ones that test the various 
 * functionalities of the functions in parser.c, check that parsing succeeds with valid input
 * and fails with invalid input. The tests should all be successful when valid input 
 * returns true and invalid input returns false. Make sure to correctly use the greatest.h framework."
 *
 * ============================================================================
 */

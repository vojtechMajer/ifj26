/* fork and waitpid are POSIX, they let a crashing parser fail one test instead of the whole run */
#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
/* <sys/wait.h> pulls in the POSIX stack_t type, which clashes with stack_t from helpful_structures.h */
#define stack_t posix_stack_t
#include <sys/wait.h>
#undef stack_t
#include "greatest.h"
#include "../src/parser.h"
#include "../src/symtable.h"

#define DATA_BUFF_BASE_CAP 8
/* same size as in main.c, keywords and built-in functions alone take up 42 slots */
#define SYM_TABLE_DEFAULT_SIZE 1025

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
    bool declare_variables;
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
 * error      return code the parser must set for an invalid source, left out (SUCCESS) when the
 *            rule alone cannot decide it, e.g. plain syntax errors which main.c turns into SYNTAX_ERR;
 *            valid sources must always leave the return code at SUCCESS
 */
typedef struct {
    const char* name;
    Rule_Fn_t rule;
    const char* source;
    bool expected;
    int end_token;
    Return_Code_t error;
} Rule_Case_t;

/**
 * @brief One whole program passed to parse_program
 *
 * exit_code is the code the compiler must exit with, worked out from the parse result and
 * parser.return_code exactly like main.c does
 */
typedef struct {
    const char* name;
    const char* source;
    bool expected;
    Return_Code_t exit_code;
} Program_Case_t;

/**
 * @brief One valid expression passed to parse_expression together with the type it must have
 */
typedef struct {
    const char* name;
    const char* source;
    sym_type_t expected_type;
} Expression_Type_Case_t;

/** Value of Symbol_Case_t.expected_constant when the constant flag should not be checked */
#define NO_CONSTANT_CHECK -1

/**
 * @brief One valid declaration and the symbol table entry it must create
 *
 * symbol             name that has to be in the symbol table after a successful parse
 * expected_type      type the symbol must have
 * expected_constant  1 for val, 0 for var, NO_CONSTANT_CHECK to skip
 */
typedef struct {
    const char* name;
    Rule_Fn_t rule;
    const char* source;
    const char* symbol;
    sym_type_t expected_type;
    int expected_constant;
} Symbol_Case_t;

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
 * a: Int, b: Double, c: Boolean, s: String (all var) and k: Int (val)
 *
 * The variables are registered in the scope opened by init_parser, exactly like a
 * declaration parsed by the parser would be, so that scope based lookups find them
 */
static bool declare_test_variables(Parser_t* parser, sym_table_t* sym_table) {
    char* names[] = {"a", "b", "c", "s", "k"};
    const sym_type_t types[] = {INT, DOUBLE, BOOL, STRING, INT};
    const char constants[] = {0, 0, 0, 0, 1};

    for (size_t i = 0; i < ARRAY_LEN(names); i++) {
        if (!add_sym_to_scope(parser, sym_table, names[i])) {
            return false;
        }
        unsigned int key = find_sym_in_scope(parser, sym_table, names[i]);
        sym_set_type_t(sym_table, key, types[i]);
        sym_set_initilized(sym_table, key, 1);
        sym_set_constant(sym_table, key, constants[i]);
    }
    return true;
}

/**
 * @brief Works out the exit code of the compiler the same way main.c does
 */
static Return_Code_t program_exit_code(bool parse_result, Return_Code_t return_code) {
    if (!parse_result && return_code == SUCCESS) {
        return SYNTAX_ERR;
    }
    return return_code;
}

/**
 * @brief Puts the scanner's line state (kept in static variables between calls) into a known state
 *
 * Whether the first token of a test counts as first on its line would otherwise depend on how
 * the source of the previous test ended. Scanning "\n" leaves the scanner at the start of a line,
 * scanning "x" leaves it in the middle of one
 */
static void scanner_set_line_start(bool at_line_start) {
    FILE* input = setup_test_input(at_line_start ? "\n" : "x");
    if (input == NULL) {
        return;
    }
    Data_buff_t buff = data_buff_init(DATA_BUFF_BASE_CAP);
    if (buff.data != NULL) {
        Token_t token;
        do {
            token = get_token(input, &buff, NL_OPTIONAL);
            token_free(token);
        } while (token.type != EOF_TOKEN && token.type != INVALID_TOKEN && token.type != MEMORY_ERROR);
    }
    data_buff_free(&buff);
    fclose(input);
}

/**
 * @brief Opens a test context, the first token of the source is scanned as if it were
 * in the middle of a line, like the right side of "=" or a body after "then"
 */
static bool context_open(Test_Context_t* ctx, const char* source, bool declare_variables) {
    scanner_set_line_start(false);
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

    ctx->declare_variables = declare_variables;
    return true;
}

/**
 * @brief Initializes the parser of the context and, if requested, declares the test variables
 */
static bool context_init_parser(Test_Context_t* ctx) {
    if (!init_parser(&ctx->parser, &ctx->buff, ctx->sym_table, ctx->input_stream)) {
        return false;
    }
    ctx->parser.current_func = ir_func_new("test");
    if (ctx->parser.current_func == NULL) {
        return false;
    }
    if (ctx->declare_variables) {
        return declare_test_variables(&ctx->parser, ctx->sym_table);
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

static bool rule_expression(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    sym_type_t type;
    Operand result;
    return parse_expression(parser, buff, sym_table, &type, &result, input_stream);
}

static bool rule_range_spec(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    Operand result, by_result;
    bool until_flag;
    return parse_range_spec(parser, buff, sym_table, &result, &by_result, &until_flag, input_stream);
}

static bool rule_guards(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    int jump_id = ir_label_new();
    return parse_guards(parser, buff, sym_table, jump_id, input_stream);
}

/**
 * @brief Rules parsing a function header expect it to start a line at indentation 0
 */
static bool rule_starts_line(Rule_Fn_t rule) {
    return rule == parse_fun_def_start || rule == parse_fun_list;
}

/* parse_current_param allows up to MAG_MAX_SIZE parameters, the array must be able to hold them */
static bool rule_fun_params(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    sym_type_t types[MAG_MAX_SIZE];
    unsigned int arg_count = 0;
    return parse_fun_params(parser, buff, sym_table, input_stream, types, &arg_count);
}

static bool rule_current_param(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream) {
    sym_type_t types[MAG_MAX_SIZE];
    unsigned int arg_count = 0;
    return parse_current_param(parser, buff, sym_table, input_stream, types, &arg_count);
}

/* ========================================================================= */
/* Parametrized tests                                                        */
/* ========================================================================= */

TEST test_rule_case(const Rule_Case_t* test_case) {
    Test_Context_t ctx;
    if (!context_open(&ctx, test_case->source, true)) {
        FAILm("Test context creation error");
    }
    if (rule_starts_line(test_case->rule)) {
        scanner_set_line_start(true);
    }

    bool init = context_init_parser(&ctx);
    bool value = init && test_case->rule(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    int end_token = (int)ctx.parser.current_token.type;
    Return_Code_t return_code = ctx.parser.return_code;

    context_close(&ctx, true);

    ASSERTm("init_parser failed", init);
    ASSERT_EQm(test_case->source, test_case->expected, value);
    if (value && test_case->end_token != NO_END_CHECK) {
        ASSERT_EQ_FMTm("parser stopped at an unexpected token", test_case->end_token, end_token, "%d");
    }
    if (value) {
        ASSERT_EQ_FMTm("valid input set an error return code", SUCCESS, return_code, "%d");
    } else if (test_case->error != SUCCESS) {
        ASSERT_EQ_FMTm("unexpected return code", test_case->error, return_code, "%d");
    }

    PASS();
}

/** Bit of the child exit status carrying the result of parse_program, the rest is the exit code */
#define CHILD_PARSE_RESULT_BIT 0x80

TEST test_program_case(const Program_Case_t* test_case) {
    Test_Context_t ctx;
    if (!context_open(&ctx, test_case->source, false)) {
        FAILm("Test context creation error");
    }
    /* a source file starts at the start of a line */
    scanner_set_line_start(true);

    /* the program is parsed in a child process so that a crash fails only this test */
    fflush(NULL);
    pid_t child = fork();
    if (child == 0) {
        bool child_value = parse_program(&ctx.parser, ctx.sym_table, &ctx.buff, ctx.input_stream);
        Return_Code_t child_code = program_exit_code(child_value, ctx.parser.return_code);
        _exit((child_value ? CHILD_PARSE_RESULT_BIT : 0) | ((int)child_code & 0x7f));
    }

    int status = 0;
    bool forked = child > 0 && waitpid(child, &status, 0) == child;
    context_close(&ctx, false);

    ASSERTm("fork failed", forked);
    if (WIFSIGNALED(status)) {
        FAILm("the parser crashed");
    }
    bool value = (WEXITSTATUS(status) & CHILD_PARSE_RESULT_BIT) != 0;
    Return_Code_t exit_code = (Return_Code_t)(WEXITSTATUS(status) & 0x7f);

    ASSERT_EQm(test_case->source, test_case->expected, value);
    ASSERT_EQ_FMTm("unexpected exit code", test_case->exit_code, exit_code, "%d");

    PASS();
}

TEST test_expression_type_case(const Expression_Type_Case_t* test_case) {
    Test_Context_t ctx;
    if (!context_open(&ctx, test_case->source, true)) {
        FAILm("Test context creation error");
    }

    sym_type_t type = FAILED;
    Operand result;
    bool init = context_init_parser(&ctx);
    bool value = init && parse_expression(&ctx.parser, &ctx.buff, ctx.sym_table, &type, &result, ctx.input_stream);
    Token_Type_t end_token = ctx.parser.current_token.type;

    context_close(&ctx, true);

    ASSERTm("init_parser failed", init);
    ASSERTm(test_case->source, value);
    ASSERT_EQ_FMTm("expression has the wrong type", test_case->expected_type, type, "%d");
    ASSERT_EQ_FMTm("expression was not fully consumed", EOF_TOKEN, end_token, "%d");

    PASS();
}

TEST test_symbol_case(const Symbol_Case_t* test_case) {
    Test_Context_t ctx;
    if (!context_open(&ctx, test_case->source, false)) {
        FAILm("Test context creation error");
    }

    bool init = context_init_parser(&ctx);
    bool value = init && test_case->rule(&ctx.parser, &ctx.buff, ctx.sym_table, ctx.input_stream);
    unsigned int key = find_sym_in_scope(&ctx.parser, ctx.sym_table, (char*)test_case->symbol);
    bool declared = is_key_valid(ctx.sym_table, key);
    sym_type_t type = sym_get_type_t(ctx.sym_table, key);
    char initialized = sym_get_initilized(ctx.sym_table, key);
    char constant = sym_get_constant(ctx.sym_table, key);

    context_close(&ctx, true);

    ASSERTm("init_parser failed", init);
    ASSERTm(test_case->source, value);
    ASSERTm("declared symbol is missing from the symbol table", declared);
    ASSERT_EQ_FMTm("declared symbol has the wrong type", test_case->expected_type, type, "%d");
    ASSERTm("declared symbol is not marked as initialized", initialized);
    if (test_case->expected_constant != NO_CONSTANT_CHECK) {
        ASSERT_EQ_FMTm("declared symbol has the wrong constant flag", test_case->expected_constant, (int)constant, "%d");
    }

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

static void run_expression_type_cases(const Expression_Type_Case_t* cases, size_t count) {
    for (size_t i = 0; i < count; i++) {
        greatest_set_test_suffix(cases[i].name);
        RUN_TEST1(test_expression_type_case, &cases[i]);
    }
}

static void run_symbol_cases(const Symbol_Case_t* cases, size_t count) {
    for (size_t i = 0; i < count; i++) {
        greatest_set_test_suffix(cases[i].name);
        RUN_TEST1(test_symbol_case, &cases[i]);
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
    {"valid_int", rule_current_param, "n: Int", true, NO_END_CHECK},
    {"valid_string", rule_current_param, "text: String", true, NO_END_CHECK},
    {"valid_boolean", rule_current_param, "flag: Boolean", true, NO_END_CHECK},
    {"invalid_missing_colon", rule_current_param, "n Int", false, NO_END_CHECK},
    {"invalid_missing_type", rule_current_param, "n: )", false, NO_END_CHECK},
    {"invalid_unknown_type", rule_current_param, "n: Foo", false, NO_END_CHECK},
    {"invalid_number_name", rule_current_param, "5: Int", false, NO_END_CHECK},
    {"invalid_keyword_name", rule_current_param, "if: Int", false, NO_END_CHECK},
    {"invalid_type_keyword_name", rule_current_param, "Int: Int", false, NO_END_CHECK},
    {"invalid_value_instead_of_type", rule_current_param, "n: 5", false, NO_END_CHECK},
};

/* parse_fun_params starts right after the opening brace */
static const Rule_Case_t fun_params_cases[] = {
    {"valid_empty", rule_fun_params, ")", true, CLOSING_BRACE_TOKEN},
    {"valid_single", rule_fun_params, "n: Int)", true, CLOSING_BRACE_TOKEN},
    {"valid_all_types", rule_fun_params, "n: Int, foo: Unit, bar: Boolean, lolrofl: Double, rofl: String)", true, CLOSING_BRACE_TOKEN},
    {"invalid_number_param", rule_fun_params, "n: Int, foo: Unit, bar: Boolean, lolrofl: Double, rofl: String, 20: 999)", false, NO_END_CHECK},
    {"invalid_trailing_comma", rule_fun_params, "n: Int,)", false, NO_END_CHECK},
    {"invalid_double_comma", rule_fun_params, "n: Int,, m: Int)", false, NO_END_CHECK},
    {"invalid_missing_type", rule_fun_params, "n:)", false, NO_END_CHECK},
    {"invalid_unknown_type", rule_fun_params, "n: Int, m: Float)", false, NO_END_CHECK},
    {"invalid_duplicate_name", rule_fun_params, "n: Int, n: Double)", false, NO_END_CHECK, REDEFINE_ERR},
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
    {"valid_return_ternary", parse_fun_def, "foo(n: Int): Int = return if n > 0 then n else 0", true, EOF_TOKEN},
    {"invalid_return_type_mismatch", parse_fun_def, "foo(): Int = return \"text\"", false, NO_END_CHECK, TYPE_ERR},
    {"valid_return_expression", parse_fun_def, "foo(): Int = return a + 1", true, EOF_TOKEN},
    {"valid_return_unary", parse_fun_def, "foo(): Int = return -a", true, EOF_TOKEN},
    {"valid_return_negation", parse_fun_def, "foo(): Boolean = return !c", true, EOF_TOKEN},
    {"valid_return_parenthesised", parse_fun_def, "foo(): Int = return (a + 1)", true, EOF_TOKEN},
    {"valid_return_ternary_variables", parse_fun_def, "foo(): Int = return if c then 1 else 2", true, EOF_TOKEN},
    {"valid_return_boolean_literal", parse_fun_def, "foo(): Boolean = return true", true, EOF_TOKEN},
    {"valid_return_unit", parse_fun_def, "foo(): Unit = return ()", true, EOF_TOKEN},
    {"valid_return_double", parse_fun_def, "foo(): Double = return b * 2.0", true, EOF_TOKEN},
    {"invalid_return_value_in_unit_function", parse_fun_def, "foo(): Unit = return a", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_return_boolean_from_int_function", parse_fun_def, "foo(): Int = return c", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_name_is_variable", parse_fun_def, "a(): Unit = ()", false, NO_END_CHECK, REDEFINE_ERR},
    {"invalid_keyword_name", parse_fun_def, "while(): Unit = ()", false, NO_END_CHECK},
    {"invalid_missing_name", parse_fun_def, "(): Unit = ()", false, NO_END_CHECK},
    {"invalid_missing_params", parse_fun_def, "foo: Unit = ()", false, NO_END_CHECK},
    {"invalid_unclosed_params", parse_fun_def, "foo(n: Int: Unit = ()", false, NO_END_CHECK},
    {"invalid_bad_param", parse_fun_def, "foo(5): Unit = ()", false, NO_END_CHECK},
    {"invalid_params_missing_comma", parse_fun_def, "foo(n: Int m: Int): Unit = ()", false, NO_END_CHECK},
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
    {"invalid_undeclared_variable", parse_var_declaration, "val x = undeclared + 1", false, NO_END_CHECK, UNDEFINED_ERR},
    {"invalid_operand_types", parse_var_declaration, "val x = a + s", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_declared_type_mismatch", parse_var_declaration, "val x: String = 1", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_not_a_declaration", parse_var_declaration, "a = 1", false, NO_END_CHECK},
    {"valid_boolean_literal", parse_var_declaration, "var x: Boolean = true", true, EOF_TOKEN},
    {"valid_false_literal", parse_var_declaration, "val x = false || c", true, EOF_TOKEN},
    {"valid_unary_minus", parse_var_declaration, "val x = -a", true, EOF_TOKEN},
    {"valid_negation", parse_var_declaration, "val x = !c", true, EOF_TOKEN},
    {"valid_parenthesised", parse_var_declaration, "val x = (a + 1) * 2", true, EOF_TOKEN},
    {"valid_ternary", parse_var_declaration, "val x = if c then 1 else 2", true, EOF_TOKEN},
    {"valid_typed_ternary", parse_var_declaration, "val x: String = if a > 1 then s else \"none\"", true, EOF_TOKEN},
    {"valid_call_value", parse_var_declaration, "val x = f(a) + 1", true, EOF_TOKEN},
    {"invalid_ternary_branch_types", parse_var_declaration, "val x = if c then 1 else s", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_ternary_declared_type", parse_var_declaration, "val x: String = if c then 1 else 2", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_self_reference", parse_var_declaration, "val x = x + 1", false, NO_END_CHECK, UNDEFINED_ERR},
    {"invalid_keyword_name", parse_var_declaration, "val if = 1", false, NO_END_CHECK},
    {"invalid_redeclared_constant", parse_var_declaration, "val k = 2", false, NO_END_CHECK, REDEFINE_ERR},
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
    {"invalid_undeclared_in_expression", parse_id_command_rest, "a = zz", false, NO_END_CHECK, UNDEFINED_ERR},
    {"invalid_unclosed_call", parse_id_command_rest, "f(a", false, NO_END_CHECK},
    {"invalid_call_trailing_comma", parse_id_command_rest, "f(a,)", false, NO_END_CHECK},
    {"valid_assignment_ternary", parse_id_command_rest, "a = if c then 1 else 2", true, EOF_TOKEN},
    {"valid_assignment_unary", parse_id_command_rest, "a = -a", true, EOF_TOKEN},
    {"valid_call_unary_argument", parse_id_command_rest, "f(-a)", true, EOF_TOKEN},
    {"valid_call_negated_argument", parse_id_command_rest, "f(!c)", true, EOF_TOKEN},
    {"valid_call_parenthesised_argument", parse_id_command_rest, "f((a + 1) * 2)", true, EOF_TOKEN},
    {"valid_call_ternary_argument", parse_id_command_rest, "f(if c then a else 0)", true, EOF_TOKEN},
    {"valid_call_nested_call", parse_id_command_rest, "f(g(a), 1)", true, EOF_TOKEN},
    {"invalid_call_missing_comma", parse_id_command_rest, "f(a a)", false, NO_END_CHECK},
    {"invalid_call_leading_comma", parse_id_command_rest, "f(, a)", false, NO_END_CHECK},
    {"invalid_assign_undeclared_target", parse_id_command_rest, "zz = 1", false, NO_END_CHECK, UNDEFINED_ERR},
    {"invalid_assign_constant", parse_id_command_rest, "k = 1", false, NO_END_CHECK, CONST_WRITE_ERR},
    {"invalid_assign_wrong_type", parse_id_command_rest, "a = s", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_assign_ternary_wrong_type", parse_id_command_rest, "s = if c then 1 else 2", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_call_variable", parse_id_command_rest, "a(1)", false, NO_END_CHECK},
};

static const Rule_Case_t expression_cases[] = {
    {"valid_arithmetic", rule_expression, "a * 2 + 1", true, EOF_TOKEN},
    {"valid_unary_minus", rule_expression, "-a", true, EOF_TOKEN},
    {"valid_negation", rule_expression, "!c", true, EOF_TOKEN},
    {"valid_parenthesised", rule_expression, "(a + 1) * (a - 1)", true, EOF_TOKEN},
    {"valid_unit", rule_expression, "()", true, EOF_TOKEN},
    {"valid_true", rule_expression, "true", true, EOF_TOKEN},
    {"valid_false_in_condition", rule_expression, "c && false", true, EOF_TOKEN},
    {"valid_call", rule_expression, "f(a) * 2", true, EOF_TOKEN},
    {"valid_ternary", rule_expression, "if c then 1 else 2", true, EOF_TOKEN},
    {"valid_ternary_expressions", rule_expression, "if a < 2 then a * 2 else a + 1", true, EOF_TOKEN},
    {"valid_ternary_strings", rule_expression, "if c then s else \"text\"", true, EOF_TOKEN},
    {"valid_ternary_negated_condition", rule_expression, "if !c then b else 1.5", true, EOF_TOKEN},
    {"valid_ternary_stops_at_semicolon", rule_expression, "if c then 1 else 2; a = 1", true, SEMICOLON_TOKEN},
    {"valid_stops_at_keyword", rule_expression, "a + 1 then", true, IDENTIFIER_TOKEN},
    {"invalid_empty", rule_expression, "", false, NO_END_CHECK},
    {"invalid_dangling_operator", rule_expression, "a +", false, NO_END_CHECK},
    {"invalid_missing_operator", rule_expression, "a s", false, NO_END_CHECK},
    {"invalid_unclosed_parenthesis", rule_expression, "(a + 1", false, NO_END_CHECK},
    {"invalid_ternary_missing_else", rule_expression, "if c then 1", false, NO_END_CHECK},
    {"invalid_ternary_missing_then", rule_expression, "if c 1 else 2", false, NO_END_CHECK},
    {"invalid_ternary_missing_else_value", rule_expression, "if c then 1 else", false, NO_END_CHECK},
    {"invalid_ternary_missing_condition", rule_expression, "if then 1 else 2", false, NO_END_CHECK},
    {"invalid_ternary_non_boolean_condition", rule_expression, "if a then 1 else 2", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_ternary_branch_types", rule_expression, "if c then 1 else s", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_ternary_undeclared_branch", rule_expression, "if c then zz else 1", false, NO_END_CHECK, UNDEFINED_ERR},
    {"invalid_operand_types", rule_expression, "s - 1", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_boolean_arithmetic", rule_expression, "c + 1", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_string_plus_int", rule_expression, "s + 1", false, NO_END_CHECK, TYPE_ERR},
};

static const Expression_Type_Case_t expression_type_cases[] = {
    {"int_literal", "1", INT},
    {"double_literal", "1.5", DOUBLE},
    {"string_literal", "\"text\"", STRING},
    {"string_variable", "s", STRING},
    {"unit_literal", "()", UNIT},
    {"mixed_arithmetic", "a + b", DOUBLE},
    {"comparison", "a < 1", BOOL},
    {"logic", "c && !c", BOOL},
    {"boolean_literal", "true", BOOL},
    {"ternary_int", "if c then 1 else 2", INT},
    {"ternary_string", "if c then s else \"text\"", STRING},
    {"ternary_bool", "if a > 1 then c else false", BOOL},
    {"string_concatenation", "s + \"text\"", STRING},
    {"string_comparison", "s < s", BOOL},
};

static const Symbol_Case_t symbol_cases[] = {
    {"var_typed_int", parse_var_declaration, "var x: Int = 5", "x", INT, 0},
    {"val_inferred_double", parse_var_declaration, "val x = 1.5", "x", DOUBLE, 1},
    {"val_inferred_string", parse_var_declaration, "val x = \"text\"", "x", STRING, 1},
    {"var_inferred_bool", parse_var_declaration, "var x = 1 < 2", "x", BOOL, 0},
    {"val_from_ternary", parse_var_declaration, "val x = if 1 < 2 then 1 else 2", "x", INT, 1},
    {"param_int", rule_current_param, "n: Int", "n", INT, NO_CONSTANT_CHECK},
    {"param_string", rule_current_param, "text: String", "text", STRING, NO_CONSTANT_CHECK},
};

/* parse_range_spec starts at to / until */
static const Rule_Case_t range_spec_cases[] = {
    {"valid_to", rule_range_spec, "to 10 do", true, IDENTIFIER_TOKEN},
    {"valid_until", rule_range_spec, "until a + 1 do", true, IDENTIFIER_TOKEN},
    {"valid_to_by", rule_range_spec, "to 10 by 2 do", true, IDENTIFIER_TOKEN},
    {"invalid_unknown_keyword", rule_range_spec, "upto 10 do", false, NO_END_CHECK},
    {"invalid_missing_expression", rule_range_spec, "to do", false, NO_END_CHECK},
    {"invalid_by_missing_expression", rule_range_spec, "to 10 by do", false, NO_END_CHECK},
    {"invalid_string_bound", rule_range_spec, "to s do", false, NO_END_CHECK, TYPE_ERR},
};

/* parse_guards starts after the range, at if or do */
static const Rule_Case_t guards_cases[] = {
    {"valid_none", rule_guards, "do", true, IDENTIFIER_TOKEN},
    {"valid_single", rule_guards, "if a > 2 do", true, IDENTIFIER_TOKEN},
    {"valid_multiple", rule_guards, "if a > 2 if c do", true, IDENTIFIER_TOKEN},
    {"invalid_missing_condition", rule_guards, "if do", false, NO_END_CHECK},
    {"invalid_non_boolean_guard", rule_guards, "if a do", false, NO_END_CHECK, TYPE_ERR},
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
    {"valid_while_negated_condition", parse_loop, "while !c do ()", true, EOF_TOKEN},
    {"valid_for_variable_in_body", parse_loop, "for i <- 1 to 3 do val t = i + 1", true, EOF_TOKEN},
    {"valid_for_unary_start", parse_loop, "for i <- -1 to 3 do ()", true, EOF_TOKEN},
    {"valid_for_parenthesised_start", parse_loop, "for i <- (a + 1) to 3 do ()", true, EOF_TOKEN},
    {"invalid_while_non_boolean", parse_loop, "while a do ()", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_for_string_range", parse_loop, "for i <- 1 to s do ()", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_for_string_start", parse_loop, "for i <- s to 3 do ()", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_for_non_boolean_guard", parse_loop, "for i <- 1 to 3 if a do ()", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_for_keyword_variable", parse_loop, "for if <- 1 to 3 do ()", false, NO_END_CHECK},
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
    {"valid_negated_condition", parse_branching, "if !c then () else ()", true, EOF_TOKEN},
    {"valid_parenthesised_condition", parse_branching, "if (a < 1) then ()", true, EOF_TOKEN},
    {"valid_else_if", parse_branching, "if c then () else if a > 1 then () else ()", true, EOF_TOKEN},
    {"valid_assignments_in_branches", parse_branching, "if c then a = 1 else a = 2", true, EOF_TOKEN},
    {"invalid_non_boolean_condition", parse_branching, "if a then ()", false, NO_END_CHECK, TYPE_ERR},
    {"invalid_string_condition", parse_branching, "if s then () else ()", false, NO_END_CHECK, TYPE_ERR},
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
    {"valid_assignment_after_declaration", parse_block, "var x = 1; x = x + 1", true, EOF_TOKEN},
    {"invalid_redeclaration", parse_block, "val x = 1; val x = 2", false, NO_END_CHECK, REDEFINE_ERR},
    {"invalid_assign_declared_val", parse_block, "val x = 1; x = 2", false, NO_END_CHECK, CONST_WRITE_ERR},
    {"invalid_assign_constant", parse_block, "k = 2", false, NO_END_CHECK, CONST_WRITE_ERR},
    {"invalid_use_before_declaration", parse_block, "val x = y; val y = 1", false, NO_END_CHECK, UNDEFINED_ERR},
    {"invalid_else_statement", parse_block, "else ()", false, NO_END_CHECK},
};

/* ========================================================================= */
/* Test cases for whole programs                                             */
/* ========================================================================= */

static const Program_Case_t program_cases[] = {
    {"valid_minimal", "import ifj26.*\n@main def main(): Unit = ()\n", true, SUCCESS},
    {"invalid_only_prologue", "import ifj26.*\n", false, UNDEFINED_ERR},
    {"valid_comments", "import ifj26.*\n// line comment\n/* block */ @main def main(): Unit = ()\n", true, SUCCESS},
    {"valid_two_functions", "import ifj26.*\ndef f(n: Int): Int = return 1\n@main def main(): Unit = ()\n", true, SUCCESS},
    {"valid_statements", "import ifj26.*\n@main def main(): Unit = val x = 1 + 2; val y: Double = 2.5\n", true, SUCCESS},
    {"valid_newline_separated", "import ifj26.*\n\n/**\n  * comment test \n  *\n  */\ndef foo(n: Int): Int = \n  if n < 0 then\n    return 0\n  return n\n\n@main def bar(): Unit = \n  foo(1)\n", true, SUCCESS},
    {"invalid_bare_return_in_int_function", "import ifj26.*\ndef foo(n: Int): Int = \n  if n < 0 then\n    return\n  return n\n", false, TYPE_ERR},
    {"invalid_empty", "", false, SYNTAX_ERR},
    {"invalid_missing_prologue", "@main def main(): Unit = ()\n", false, SYNTAX_ERR},
    {"invalid_trailing_tokens", "import ifj26.*\n@main def main(): Unit = () )\n", false, SYNTAX_ERR},
    {"invalid_main_without_def", "import ifj26.*\n@main foo\n", false, SYNTAX_ERR},
    {"invalid_function_definition_on_same_line", "import ifj26.*\n@main def main(): Unit = () def f() = ()\n", false, SYNTAX_ERR},
    {"invalid_missing_body", "import ifj26.*\n@main def main(): Unit =\n", false, SYNTAX_ERR},
    {"invalid_expressions", "import ifj26.*\n\n/**\n  * comment test \n  *\n  */\ndef foo(n: Int): Int = \n  var __ : Int = 1_000_000\n  var 67 + 21 * 011 = __ * 67", false, SYNTAX_ERR},
    {"invalid_lexical_error_in_header", "import ifj26.*\ndef f$() = ()\n", false, LEX_ERR},
    {"invalid_lexical_error_in_expression", "import ifj26.*\ndef f() = val x = 1 $ 2\n", false, LEX_ERR},
};

/* Blocks are delimited by indentation, every program starts with the prologue */
#define MAIN_HEADER "import ifj26.*\n@main def main(): Unit =\n"

static const Program_Case_t layout_cases[] = {
    {"valid_multi_statement_body", MAIN_HEADER "  val x = 1\n  val y = x + 1\n", true, SUCCESS},
    {"valid_if_else_blocks", MAIN_HEADER "  var x = 1\n  if x < 2 then\n    x = 2\n  else\n    x = 3\n  x = x + 1\n", true, SUCCESS},
    {"valid_multi_statement_branches", MAIN_HEADER "  var x = 1\n  if x < 2 then\n    x = 2\n    x = x * 2\n  else\n    x = 3\n    x = x * 3\n", true, SUCCESS},
    {"valid_while_block", MAIN_HEADER "  var i = 0\n  while i < 10 do\n    i = i + 1\n    i = i * 1\n  i = 0\n", true, SUCCESS},
    {"valid_for_block", MAIN_HEADER "  var sum = 0\n  for i <- 1 to 10 do\n    sum = sum + i\n  sum = 0\n", true, SUCCESS},
    {"valid_nested_blocks_double_dedent", MAIN_HEADER "  var i = 0\n  while i < 3 do\n    if i == 1 then\n      i = i + 2\n  i = 5\n", true, SUCCESS},
    {"valid_deep_nesting", MAIN_HEADER "  var i = 0\n  while i < 3 do\n    if i == 1 then\n      while i < 2 do\n        i = i + 1\n    else\n      i = i + 1\n  i = 0\n", true, SUCCESS},
    {"valid_blank_and_comment_lines", MAIN_HEADER "  val x = 1\n\n  // comment\n  /* block */\n\n  val y = x\n", true, SUCCESS},
    {"valid_blank_line_inside_nested_block", MAIN_HEADER "  var x = 1\n  if x < 2 then\n    x = 2\n\n    x = 3\n  x = 4\n", true, SUCCESS},
    {"valid_semicolon_and_newline", MAIN_HEADER "  val x = 1; val y = 2\n  val z = x + y\n", true, SUCCESS},
    {"valid_four_space_indentation", MAIN_HEADER "    var x = 1\n    if x > 0 then\n        x = 0\n    x = 2\n", true, SUCCESS},
    {"valid_single_line_if_else", MAIN_HEADER "  var x = 1\n  if x < 2 then x = 2 else x = 3\n  x = 0\n", true, SUCCESS},
    {"valid_else_if_chain", MAIN_HEADER "  var x = 1\n  if x < 0 then\n    x = 0\n  else if x < 10 then\n    x = 10\n  else\n    x = 20\n", true, SUCCESS},
    {"valid_single_line_body_then_block_body", "import ifj26.*\ndef one(): Int = return 1\n@main def main(): Unit =\n  val x = one()\n  val y = x\n", true, SUCCESS},
    {"valid_two_multiline_functions", "import ifj26.*\ndef add(x: Int, y: Int): Int =\n  val z = x + y\n  return z\n\n@main def main(): Unit =\n  val r = add(1, 2)\n", true, SUCCESS},
    {"valid_sibling_blocks_same_name", MAIN_HEADER "  if 1 < 2 then\n    val t = 1\n  else\n    val t = \"a\"\n", true, SUCCESS},
    {"valid_ternary_in_block", MAIN_HEADER "  val x = 5\n  val y = if x > 2 then x else 0\n  val z = y\n", true, SUCCESS},
    {"invalid_body_not_indented", MAIN_HEADER "val x = 1\n", false, SYNTAX_ERR},
    {"invalid_unexpected_indent", MAIN_HEADER "  val x = 1\n    val y = 2\n", false, SYNTAX_ERR},
    {"invalid_dedent_to_unknown_level", MAIN_HEADER "  if 1 < 2 then\n      val x = 1\n    val y = 2\n", false, SYNTAX_ERR},
    {"invalid_misaligned_else", MAIN_HEADER "  if 1 < 2 then\n    val x = 1\n    else\n    val y = 2\n", false, SYNTAX_ERR},
    {"invalid_else_without_if", MAIN_HEADER "  val x = 1\n  else\n    val y = 2\n", false, SYNTAX_ERR},
    {"invalid_two_statements_one_line", MAIN_HEADER "  val x = 1 val y = 2\n", false, SYNTAX_ERR},
    {"invalid_empty_then_block", MAIN_HEADER "  if 1 < 2 then\n  val y = 2\n", false, SYNTAX_ERR},
    {"invalid_empty_while_block", MAIN_HEADER "  while 1 < 2 do\n  val y = 2\n", false, SYNTAX_ERR},
    {"invalid_statement_at_top_level", MAIN_HEADER "  val x = 1\nval y = 2\n", false, SYNTAX_ERR},
    {"invalid_indented_function_definition", "import ifj26.*\n  def f(): Unit = ()\n", false, SYNTAX_ERR},
    {"invalid_block_variable_out_of_scope", MAIN_HEADER "  if 1 < 2 then\n    val t = 1\n  val u = t\n", false, UNDEFINED_ERR},
    {"invalid_loop_variable_out_of_scope", MAIN_HEADER "  for i <- 1 to 3 do\n    val t = i\n  val u = i\n", false, UNDEFINED_ERR},
    {"invalid_function_scope_leak", "import ifj26.*\ndef f(): Unit =\n  val t = 1\n@main def main(): Unit =\n  val u = t\n", false, UNDEFINED_ERR},
    {"invalid_loop_variable_after_single_line_loop", MAIN_HEADER "  for i <- 1 to 3 do ()\n  val u = i\n", false, UNDEFINED_ERR},
    {"invalid_parameter_scope_leak", "import ifj26.*\ndef f(n: Int): Unit =\n  val t = n\n@main def main(): Unit =\n  val u = n\n", false, UNDEFINED_ERR},
};

/*
 * Semantic programs keep each function body on one line (statements separated by ;) so that
 * a failure points at the semantic check and not at newline / indentation handling,
 * which layout_cases test separately
 */
#define MAIN_DEF "@main def main(): Unit = "
#define MAIN_LINE "import ifj26.*\n" MAIN_DEF

static const Program_Case_t semantic_cases[] = {
    {"valid_call_before_definition", MAIN_LINE "val x = later(1)\ndef later(n: Int): Int = return n\n", true, SUCCESS},
    {"valid_call_statement_before_definition", MAIN_LINE "later(1)\ndef later(n: Int): Unit = ()\n", true, SUCCESS},
    {"valid_recursion", "import ifj26.*\ndef fact(n: Int): Int = if n < 2 then return 1 else return n * fact(n - 1)\n" MAIN_DEF "val x = fact(5)\n", true, SUCCESS},
    {"valid_same_parameter_name_in_two_functions", "import ifj26.*\ndef f(n: Int): Int = return n\ndef g(n: String): String = return n\n" MAIN_DEF "()\n", true, SUCCESS},
    {"valid_same_local_name_other_type", "import ifj26.*\ndef f(): Unit = val x = 1\ndef g(): Unit = val x = \"a\"; val y: String = x\n" MAIN_DEF "()\n", true, SUCCESS},
    {"valid_parameter_used", "import ifj26.*\ndef f(n: Int, m: Double): Double = return n * m\n" MAIN_DEF "val x = f(1, 2.5)\n", true, SUCCESS},
    {"valid_builtin_calls", MAIN_LINE "print(\"hello\"); val n = readInt(); val l = strLength(\"abc\"); print(toStr(n + l))\n", true, SUCCESS},
    {"valid_var_reassigned", MAIN_LINE "var x = 1; x = x + 1\n", true, SUCCESS},
    {"valid_return_matches_type", "import ifj26.*\ndef f(): String = return \"a\"\n" MAIN_DEF "()\n", true, SUCCESS},
    {"valid_boolean_literals", MAIN_LINE "val t = true; var f: Boolean = false; f = t && !f\n", true, SUCCESS},
    {"valid_ternary", MAIN_LINE "val x = if 1 < 2 then 3 else 4; val y: Int = x\n", true, SUCCESS},
    {"valid_unary_expressions", MAIN_LINE "val x = -1; val y = !(1 < 2); print(-x)\n", true, SUCCESS},
    {"valid_call_result_in_expression", "import ifj26.*\ndef two(): Int = return 2\n" MAIN_DEF "val x = two() * 3 + two()\n", true, SUCCESS},
    {"valid_loop_variable_in_body", MAIN_LINE "var s = 0; for i <- 1 to 3 do s = s + i\n", true, SUCCESS},
    {"valid_untyped_function_after_typed_function", "import ifj26.*\ndef f(): Int = return 1\ndef g() = return ()\n" MAIN_DEF "()\n", true, SUCCESS},
    {"valid_many_declarations_in_one_block", MAIN_LINE "val v0 = 0; val v1 = 1; val v2 = 2; val v3 = 3; val v4 = 4; val v5 = 5; val v6 = 6; val v7 = 7; val v8 = 8; val v9 = 9; val v10 = 10; val v11 = 11; val v12 = 12; val v13 = 13; val v14 = 14; val v15 = 15; val v16 = 16; val v17 = 17; val v18 = 18; val v19 = 19; val v20 = 20; val v21 = 21; val v22 = 22; val v23 = 23; val v24 = 24; val v25 = 25; val v26 = 26; val v27 = 27; val v28 = 28; val v29 = 29; val v30 = 30; val v31 = 31; val v32 = 32; val v33 = 33; val v34 = 34; val v35 = 35; val v36 = 36; val v37 = 37; val v38 = 38; val v39 = 39\n", true, SUCCESS},
    {"valid_many_functions", "import ifj26.*\ndef f0(): Unit = ()\ndef f1(): Unit = ()\ndef f2(): Unit = ()\ndef f3(): Unit = ()\ndef f4(): Unit = ()\ndef f5(): Unit = ()\ndef f6(): Unit = ()\ndef f7(): Unit = ()\ndef f8(): Unit = ()\ndef f9(): Unit = ()\ndef f10(): Unit = ()\ndef f11(): Unit = ()\ndef f12(): Unit = ()\ndef f13(): Unit = ()\ndef f14(): Unit = ()\ndef f15(): Unit = ()\ndef f16(): Unit = ()\ndef f17(): Unit = ()\ndef f18(): Unit = ()\ndef f19(): Unit = ()\ndef f20(): Unit = ()\ndef f21(): Unit = ()\ndef f22(): Unit = ()\ndef f23(): Unit = ()\ndef f24(): Unit = ()\ndef f25(): Unit = ()\ndef f26(): Unit = ()\ndef f27(): Unit = ()\ndef f28(): Unit = ()\ndef f29(): Unit = ()\n" MAIN_DEF "()\n", true, SUCCESS},
    {"valid_parameter_used_after_other_function", "import ifj26.*\ndef f(n: Int): Int = return n\ndef g(m: Int): Int = return m + 1\n" MAIN_DEF "()\n", true, SUCCESS},
    {"invalid_undeclared_variable", MAIN_LINE "val x = y\n", false, UNDEFINED_ERR},
    {"invalid_use_before_declaration", MAIN_LINE "val x = y; val y = 1\n", false, UNDEFINED_ERR},
    {"invalid_self_initialisation", MAIN_LINE "val x = x + 1\n", false, UNDEFINED_ERR},
    {"invalid_assign_to_undeclared", MAIN_LINE "zz = 1\n", false, UNDEFINED_ERR},
    {"invalid_assign_to_val", MAIN_LINE "val x = 1; x = 2\n", false, CONST_WRITE_ERR},
    {"invalid_assign_to_parameter", "import ifj26.*\ndef f(n: Int): Unit = n = 1\n" MAIN_DEF "()\n", false, CONST_WRITE_ERR},
    {"invalid_assign_wrong_type", MAIN_LINE "var x = 1; x = \"a\"\n", false, TYPE_ERR},
    {"invalid_redeclaration_same_block", MAIN_LINE "val x = 1; val x = 2\n", false, REDEFINE_ERR},
    {"invalid_keyword_variable_name", MAIN_LINE "val while = 1\n", false, SYNTAX_ERR},
    {"invalid_keyword_parameter_name", "import ifj26.*\ndef f(if: Int): Unit = ()\n" MAIN_DEF "()\n", false, SYNTAX_ERR},
    //{"invalid_variable_named_like_function", "import ifj26.*\ndef f(): Unit = ()\n" MAIN_DEF "val f = 1\n", false, REDEFINE_ERR},
    {"invalid_duplicate_function", "import ifj26.*\ndef f(): Unit = ()\ndef f(): Unit = ()\n" MAIN_DEF "()\n", false, REDEFINE_ERR},
    {"invalid_duplicate_main", MAIN_LINE "()\n" MAIN_DEF "()\n", false, REDEFINE_ERR},
    {"invalid_undefined_function", MAIN_LINE "val x = nothere(1)\n", false, UNDEFINED_ERR},
    {"invalid_undefined_function_statement", MAIN_LINE "nothere(1)\n", false, UNDEFINED_ERR},
    {"invalid_call_wrong_argument_count", "import ifj26.*\ndef f(n: Int): Int = return n\n" MAIN_DEF "val x = f(1, 2)\n", false, FUN_ARG_ERR},
    {"invalid_call_statement_wrong_argument_count", "import ifj26.*\ndef f(n: Int): Unit = ()\n" MAIN_DEF "f()\n", false, FUN_ARG_ERR},
    {"invalid_call_statement_too_few_arguments", "import ifj26.*\ndef f(n: Int, m: Int): Unit = ()\n" MAIN_DEF "f(1)\n", false, FUN_ARG_ERR},
    {"invalid_call_wrong_argument_type", "import ifj26.*\ndef f(n: Int): Int = return n\n" MAIN_DEF "val x = f(\"a\")\n", false, FUN_ARG_ERR},
    {"invalid_late_call_wrong_argument_count", MAIN_LINE "val x = later(1, 2)\ndef later(n: Int): Int = return n\n", false, FUN_ARG_ERR},
    {"invalid_late_call_result_type", MAIN_LINE "val x: String = later(1)\ndef later(n: Int): Int = return n\n", false, TYPE_ERR},
    {"invalid_builtin_wrong_argument_type", MAIN_LINE "val l = strLength(1)\n", false, FUN_ARG_ERR},
    {"invalid_builtin_wrong_argument_count", MAIN_LINE "print()\n", false, FUN_ARG_ERR},
    {"invalid_call_variable_as_function", MAIN_LINE "val x = 1; x(1)\n", false, UNDEFINED_ERR},
    {"invalid_unit_result_in_arithmetic", "import ifj26.*\ndef f(): Unit = ()\n" MAIN_DEF "val x = f() + 1\n", false, TYPE_ERR},
    {"invalid_return_type_mismatch", "import ifj26.*\ndef f(): Int = return \"a\"\n" MAIN_DEF "()\n", false, TYPE_ERR},
    {"invalid_return_value_in_unit_function", "import ifj26.*\ndef f(): Unit = return 1\n" MAIN_DEF "()\n", false, TYPE_ERR},
    {"invalid_non_boolean_if_condition", MAIN_LINE "if 1 then print(1)\n", false, TYPE_ERR},
    {"invalid_non_boolean_while_condition", MAIN_LINE "var i = 1; while i do i = 0\n", false, TYPE_ERR},
    {"invalid_ternary_branch_types", MAIN_LINE "val x = if 1 < 2 then 1 else \"a\"\n", false, TYPE_ERR},
    {"invalid_ternary_non_boolean_condition", MAIN_LINE "val x = if 1 then 1 else 2\n", false, TYPE_ERR},
    {"invalid_declared_type_mismatch", MAIN_LINE "val x: Int = \"a\"\n", false, TYPE_ERR},
    {"invalid_operand_types", MAIN_LINE "val x = 1 - \"a\"\n", false, TYPE_ERR},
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

TEST test_expression_null_type(void) {
    Test_Context_t ctx;
    if (!context_open(&ctx, "if c then a else 1", true)) {
        FAILm("Test context creation error");
    }

    bool init = context_init_parser(&ctx);
    Operand result;
    bool value = init && parse_expression(&ctx.parser, &ctx.buff, ctx.sym_table, NULL, &result, ctx.input_stream);

    context_close(&ctx, true);

    ASSERTm("parse_expression must accept a NULL type pointer", value);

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
    run_symbol_cases(symbol_cases, ARRAY_LEN(symbol_cases));
}

SUITE(expression_suite) {
    run_rule_cases(expression_cases, ARRAY_LEN(expression_cases));
    run_expression_type_cases(expression_type_cases, ARRAY_LEN(expression_type_cases));
    RUN_TEST(test_expression_null_type);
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

SUITE(layout_suite) {
    run_program_cases(layout_cases, ARRAY_LEN(layout_cases));
}

SUITE(semantic_suite) {
    run_program_cases(semantic_cases, ARRAY_LEN(semantic_cases));
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(token_handling_suite);
    RUN_SUITE(prologue_suite);
    RUN_SUITE(function_definition_suite);
    RUN_SUITE(declaration_suite);
    RUN_SUITE(expression_suite);
    RUN_SUITE(command_suite);
    RUN_SUITE(control_flow_suite);
    RUN_SUITE(program_suite);
    RUN_SUITE(layout_suite);
    RUN_SUITE(semantic_suite);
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
 * Znění druhého promptu (rozšíření testů):
 * "Expand the reach and scope of the tests in parser_tests.c to make sure they catch as many bugs,
 * oversights and mistakes as possible. Add new tests while also revising the already existing
 * tests if necessary. Both valid and invalid input should be checked - in the former case parsing
 * should return true, in the latter false. Make sure to add tests checking correct indentation and
 * block parsing. Add further tests for semantic checks."
 *
 * Znění třetího promptu (návratové kódy a rozsahy platnosti):
 * "Update parser_tests.c with the new return codes and the scopes in mind. Make sure the intended
 * functionality of the tests is once again achieved despite these changes."
 *
 * Znění čtvrtého promptu (odsazení a first_on_line):
 * "Update the tests in parser_tests.c so that their intended functionality is restored in case
 * a change in the code broke them. Don't add new tests unless a specific change warrants one."
 *
 * ============================================================================
 */

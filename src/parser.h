#ifndef __PARSER_H__
#define __PARSER_H__

#include "scanner.h"
#include "symtable.h"
#include "helpful_structures.h"
#include "ir.h"
#include <stdbool.h>

#define KEYWORD_COUNT 28
#define MAX_FUN_NAME_LENGTH 200

/**
 * @brief Macro for calling the advance token function while handling failure,
 * only use inside functions where the parser, buffer and input stream are
 * passed, be careful when using it in general
 */
#define ADVANCE_TOKEN()                                                        \
  if (!advance_token(parser, data_buff, input_stream)) {                            \
    return false;                                                              \
  }

//Indices of keyword ids in the sym table
enum KEYWORD_IDS {
  DO_IDX,
  DOUBLE_IDX,
  ELSE_IDX,
  IF_IDX,
  IMPORT_IDX,
  INT_IDX,
  RETURN_IDX,
  STRING_IDX,
  THEN_IDX,
  UNIT_IDX,
  VAL_IDX,
  VAR_IDX,
  WHILE_IDX,
  BOOL_IDX,
  CASE_IDX,
  CLASS_IDX,
  EXTENSION_IDX,
  FOR_IDX,
  LIST_IDX,
  MATCH_IDX,
  TYPE_IDX,
  FALSE_IDX,
  TRUE_IDX,
  TO_IDX,
  UNTIL_IDX,
  BY_IDX,
  DEF_IDX,
  MAIN_IDX
};

typedef enum {
  SUCCESS,
  LEX_ERR,
  SYNTAX_ERR,
  UNDEFINED_ERR,
  REDEFINE_ERR,
  FUN_ARG_ERR,
  TYPE_ERR,
  CONST_WRITE_ERR,
  OTHER_SEMANTIC_ERR = 10,
  INTERNAL_ERR       = 99
} Return_Code_t;

typedef struct {
  Token_t current_token;
  Token_t next_token;
  unsigned int keyword_ids[KEYWORD_COUNT];
  Return_Code_t return_code;
  stack_t scope_stack;
  sym_type_t current_return_type;
  unsigned int next_scope_id;
  IrProgram *program;
  IrFunc *current_func;
  char main_name[MAX_FUN_NAME_LENGTH];
  bool read_main_name;
  unsigned int main_counter;
  linked_list_t sp_functions;
  bool has_returned; // Gandalf
} Parser_t;

typedef struct {
  unsigned int *keys;
  int count;
  int indentation;
  bool is_indented;
  unsigned int id;
} Scope_t;

/**
 * @brief Initializes the given parser, setting the current token to the first token, should only be called once
 * 
 * @param parser pointer to the relevant parser structure
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true on success, false on failure
 */
bool init_parser(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Frees memory contained within the parser
 * 
 * @param parser pointer to the parser
 */
void parser_destroy(Parser_t *parser);

/**
 * @brief Enters a new scope, pushes it into the scope stack
 * 
 * @param parser pointer to the parser
 * @param is_indented whether the scope we are entering is indented
 * @returns true on success, false on failure
 */
bool scope_enter(Parser_t *parser, bool is_indented);

/**
 * @brief Leaves the current scope, pops it from the scope stack
 * 
 * @param parser pointer to the parser
 * @param sym_table pointer to the sym table
 * @returns true on success, false on failure
 */
bool scope_leave(Parser_t *parser, sym_table_t* sym_table);

/**
 * @brief Adds a symbol to the current scope
 * 
 * @param parser pointer to the parser
 * @param sym_table pointer to the sym table
 * @param identifier the symbol in question
 * @returns true on success, false on failure
 */
bool add_sym_to_scope(Parser_t *parser, sym_table_t* sym_table, const char* identifier);

/**
 * @brief Looks for a symbol in the current scope, searches parent scopes if not found
 * 
 * @param parser pointer to the parser
 * @param sym_table pointer to the sym table
 * @param identifier the symbol in question
 * @returns key of the symbol, UINT_MAX if not found
 */
unsigned int find_sym_in_scope(Parser_t *parser, sym_table_t* sym_table, char* identifier);

/**
 * @brief Sets the parser's return code
 * 
 * @param parser pointer to the parser
 * @param code the return code to set
 */
void set_parser_return_code(Parser_t *parser, Return_Code_t code);

/**
 * @brief Requests the latest token from the lexer
 * 
 * @param token_addr pointer to the location to store the token in
 * @param return_code pointer to where the lexer error code should go
 * @param data_buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true on success, false on failure
 */
bool request_token(Token_t* token_addr, Return_Code_t* return_code, Data_buff_t* data_buff, FILE* input_stream);

/**
 * @brief Advances the parser structure to the next token, i.e. makes the next token the current token and requests a new token for next token
 * 
 * @param parser pointer to the relevant parser structure
 * @param data_buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 */
bool advance_token(Parser_t* parser, Data_buff_t* data_buff, FILE* input_stream);

/**
 * @brief Parses the mandatory prologue of the program (import ifj26.*)
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 */
bool parse_program_prologue(Parser_t* parser, sym_table_t* sym_table, Data_buff_t* data_buff, FILE* input_stream);

/**
 * @brief Begins parsing the program with recursive descent, corresponds to the rule Program -> seznam_funkci
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param sym_table pointer to the sym table
 * @param data_buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if the program is parsed, false if parsing fails
 */
bool parse_program(Parser_t* parser, sym_table_t* sym_table, Data_buff_t* data_buff, FILE* input_stream);

/**
 * @brief Parses a function list, corresponds to the rule seznam_funkci -> definice_funkce seznam_funkci
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_list(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a function definition, corresponds to the rule definice_funkce -> je_main def id ( params ) typ_opt = blok
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_def(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the start of a function definition, roughly corresponds to the rule je_main -> @main | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_def_start(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the parameters of a function, corresponds to the rule params -> param rest_params | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @param arg_count pointer to the argument counter
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_params(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream, sym_type_t* types, unsigned int* arg_count);

/**
 * @brief Parses the rest of the parameters of a function, corresponds to the rule rest_params -> , param rest_params | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @param arg_count pointer to the argument counter
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_params_rest(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream, sym_type_t* types, unsigned int* arg_count);

/**
 * @brief Parses a single function parameter, corresponds to the rule param -> id : type
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @param arg_count pointer to the argument counter
 * @returns true if parsed, false if parsing fails
 */
bool parse_current_param(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream, sym_type_t* types, unsigned int* arg_count);

/**
 * @brief Determines whether the type contained within the token is valid
 * 
 * @param token pointer to the relevant token
 * @param sym_table pointer to the sym table
 * @param type pointer to where the computed type should be stored
 * @param keywords array of keyword ids
 */
bool parse_type(Token_t* token, sym_table_t* sym_table, sym_type_t* type, unsigned int keywords[]);

/**
 * @brief Parses a sequence of optional semicolons, corresponds to the rule stredniky_opt -> ; stredniky_opt | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_semicolon(Parser_t* parser, Data_buff_t* data_buff, FILE* input_stream);

/**
 * @brief Parses an optional type declaration, corresponds to the rule typ_opt -> : type | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param type pointer to where the computed type should be stored
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_type(Parser_t* parser, Data_buff_t* data_buff, sym_type_t* type, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a variable declaration, corresponds to the rule deklarace_promenne -> var_val id typ_opt = hodnota
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_var_declaration(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses an assignment or function call, roughly corresponds to the rules id_prikaz -> id id_prikaz_rest and id_prikaz_rest -> = hodnota | ( argumenty )
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_id_command_rest(Parser_t* parser, Data_buff_t* data_buff, sym_table_t *sym_table, FILE* input_stream);

/**
 * @brief Parses an optional by, corresponds to the rule by_opt -> by hodnota | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param result the operand to store the expression result in
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_by(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, Operand* result, FILE* input_stream);

/**
 * @brief Parses for loop range specs, corresponds to the rule range_spec -> to hodnota by_opt | range_spec -> until hodnota
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param result the operand to store the expression result in
 * @param by_result the operand to store the by expression result in
 * @param until_flag pointer to where the until flag should be set
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_range_spec(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, Operand* result, Operand* by_result, bool *until_flag, FILE* input_stream);

/**
 * @brief Parses for loop guards, corresponds to the rule guards -> if hodnota guards | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param iteration_jump_id id of iteration label to jump to
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_guards(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table, int iteration_jump_id, FILE *input_stream);

/**
 * @brief Parses a loop, supports both while and for, corresponds to the rule cyklus -> while hodnota do blok | for id <- hodnota range_spec guards do blok
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_loop(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses an optional else statement, corresponds to the rule else_opt -> else stredniky_opt blok | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_else(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses an if statement, corresponds to the rule vetveni -> if hodnota then blok else_opt
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_branching(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Checks if the current token can be the beginning of an expression
 * 
 * @param parser pointer to the parser structure to use for processing
 * @returns true if yes, false if no
 */
bool is_token_expression_compatible(Parser_t* parser);

/**
 * @brief Parses an expression by calling precedence syntactic analysis, corresponds to the rule hodnota -> if_hodnota | psa_hodnota
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param type pointer to where the computed type should be stored, ignored if NULL
 * @param result pointer to where the result should be stored
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true on success, false on failure
 */
bool parse_expression(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table, sym_type_t* type, Operand* result, FILE* input_stream);

/**
 * @brief Parses the rest of the commands, corresponds to the rule prikazy_zbytek -> ; stredniky_opt prikazy | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_commands_rest(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the current command, corresponds to the rules of the non-terminal prikaz
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_current_command(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a sequence of commands, corresponds to the rule prikazy -> prikaz prikazy_zbytek | Unit
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_commands(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a code block, corresponds to the rule blok -> prikazy
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @returns true if parsed, false if parsing fails
 */
bool parse_block(Parser_t* parser, Data_buff_t* data_buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Gets the id of the current scope
 * 
 * @param parser pointer to the parser structure to use for processing
 * @returns id of the current scope, UINT_MAX if the scope stack is empty
 */
unsigned int get_current_scope_id(Parser_t* parser);

/**
 * @brief removes function from list of speculative functions
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param identifier name of the function
 */
void remove_speculative_function(Parser_t *parser, const char *identifier);
/**
 * @brief validates if definition of function is the same as its speculation 
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param spec_func pointer to the speculative symbol
 * @param real_types arrey of types from definition
 * @param real_count number of arguments from definition
 * @return true if they match
 */
bool validate_speculative_match(Parser_t *parser, sym_t *spec_func, sym_type_t *real_types, unsigned int real_count);
/**
 * @brief rlooks if there exists a speculative version of a function
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param identifier name of the function
 * @return null if match not found, if found pointer to the speculative function
 */
sym_t *find_speculative_function(Parser_t *parser, const char *identifier);

/**
 * @brief checks whether implicit return is possible and emits return
 * 
 * @param parser 
 * @param data_buff 
 * @param input_stream 
 * @param expr_type 
 * @param result 
 * @return true 
 * @return false 
 */
bool handle_implicit_return(Parser_t *parser, Data_buff_t *data_buff,
                            FILE *input_stream, sym_type_t expr_type,
                            Operand result);

#endif // __PARSER_H__
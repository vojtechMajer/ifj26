#ifndef __PARSER_H__
#define __PARSER_H__

#include "scanner.h"
#include "symtable.h"
#include <stdbool.h>

#define EXTRA_ROWS_COLS_PT 4

/*typedef enum {
  NODE_INVALID,
  NODE_OPERATION,
  NODE_NUMBER,
  NODE_BLOCK,
  NODE_FUNCALL,
  NODE_FUN,
  NODE_FUNLIST,
  NODE_PARAM,
  NODE_GROUPING
} Node_Type_t;*/

typedef enum {
  OP_ADD,
  OP_SUBTRACT,
  OP_MULTIPLY,
  OP_DIVIDE,
  OP_LESSER,
  OP_GREATER,
  OP_LESSER_OR_EQUAL,
  OP_GREATER_OR_EQUAL,
  OP_EQUALS,
  OP_NOT_EQUALS,
  OP_NEGATE, //unary minus
  OP_LOGICAL_NOT,
  OP_LOGICAL_OR,
  OP_LOGICAL_AND,
  OP_COUNT, //exists solely to get the amount of operations, remove this if the enum is ever changed to no longer have consecutive values
  OP_NONE
} Operation_t;

typedef enum {
  PTE_EMPTY,
  PTE_LESSER,
  PTE_GREATER,
  PTE_EQUAL,
  PTE_SUCCESS
} Precedence_Table_Element_t;

/*typedef struct {
  int value_int;
  double value_double;
  String_t value_identifier;
} Node_Value_t;

typedef struct Node {
  Node_Value_t value;
  Node_Type_t type;
  Operation_t operation;
  bool is_main_fun;
  unsigned int child_count;
  struct Node* children;
} Node_t;*/

//Indices of keyword ids in the sym table
enum {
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
  DEF_IDX,
  MAIN_IDX
};

typedef struct {
  Token_t current_token;
  Token_t next_token;
  unsigned int keyword_ids[25];
  unsigned int return_code;
} Parser_t;

//Precedence table implementation, consult the theoretical version for the row and column labels
//The contents of this variable were filled using AI, consult the bottom of the file for details
static const Precedence_Table_Element_t precedence_table[OP_COUNT+EXTRA_ROWS_COLS_PT][OP_COUNT+EXTRA_ROWS_COLS_PT] = {
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_GREATER, PTE_GREATER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_EMPTY, PTE_LESSER, PTE_LESSER, PTE_GREATER, PTE_GREATER}, 
  {PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_EMPTY, PTE_EMPTY, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EQUAL, PTE_EMPTY}, 
  {PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_GREATER, PTE_EMPTY, PTE_EMPTY, PTE_GREATER, PTE_GREATER}, 
  {PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_LESSER, PTE_EMPTY, PTE_SUCCESS} 
};

/**
 * @brief Initializes a new AST node and allocates memory for its children
 * 
 * @param node pointer to the node to be initialized
 * @param node_type the type of the node
 * @param value a structure containing the desired values
 * @param operation if the node type is operation, the operation value gets set to this, otherwise the parameter is ignored and the value is set to -1
 * @param child_count the amount of children the node should have
 * @returns true on success, false on failure
 */
//bool node_init(Node_t* node, Node_Type_t node_type, Node_Value_t value, Operation_t operation, unsigned int child_count);

/**
 * @brief Recursively frees the given AST node and its children
 * 
 * @param node pointer to the relevant node
 */
//void node_free(Node_t* node);

/**
 * @brief Checks if the given operation is a valid operation in IFJ26
 * 
 * @param operation the operation in question
 * @returns true if valid, false if invalid
 */
bool is_operation_valid(Operation_t operation);

/**
 * @brief Initializes the given parser, setting the current token to the first token, should only be called once
 * 
 * @param token_addr pointer to the relevant parser structure
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true on success, false on failure
 */
bool init_parser(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Requests the latest token from the lexer
 * 
 * @param token_addr pointer to the location to store the token in
 * @param buff pointer to the data buffer
 * @param return_code pointer to where the lexer error code should go
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true on success, false on failure
 */
bool request_token(Token_t* token_addr, unsigned int* return_code, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Advances the parser structure to the next token, i.e. makes the next token the current token and requests a new token for next token
 * 
 * @param parser pointer to the relevant parser structure
 * @param buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 */
bool advance_token(Parser_t* parser, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Parses the mandatory prologue of the program (import ifj26.*)
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 */
bool parse_program_prologue(Parser_t* parser, sym_table_t* sym_table, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Begins parsing the program with recursive descent, corresponds to the rule Program -> seznam_funkci
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param sym_table pointer to the sym table
 * @param buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if the program is parsed, false if parsing fails
 */
bool parse_program(Parser_t* parser, sym_table_t* sym_table, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Parses a function list, corresponds to the rule seznam_funkci -> definice_funkce seznam_funkci
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param node pointer to the node representing this element
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_list(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a function definition, corresponds to the rule definice_funkce -> je_main def id ( params ) typ_opt = blok
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param node pointer to the node representing this element
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_def(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the start of a function definition, roughly corresponds to the rule je_main -> @main | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param node pointer to the node representing the function this is a part of
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_def_start(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the parameters of a function, corresponds to the rule params -> param rest_params | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param node pointer to the node representing this element
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_params(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the rest of the parameters of a function, corresponds to the rule rest_params -> , param rest_params | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param node pointer to the node representing this element
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_params_rest(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a single function parameter, corresponds to the rule param -> id : type
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param node pointer to the node representing this element
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_current_param(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Determines whether the type contained within the token is valid
 * 
 * @param token pointer to the relevant token
 * @param sym_table pointer to the sym table
 * @param keywords array of keyword ids
 */
bool parse_type(Token_t* token, sym_table_t* sym_table, unsigned int keywords[]);

/**
 * @brief Parses a sequence of optional semicolons, corresponds to the rule stredniky_opt -> ; stredniky_opt | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_semicolon(Parser_t* parser, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Parses an optional type declaration, corresponds to the rule typ_opt -> : type | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_type(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a variable declaration, corresponds to the rule deklarace_promenne -> var_val id typ_opt = hodnota
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_var_declaration(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the rest of the function's arguments, corresponds to the rule rest_args -> , argument rest_args | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_args_rest(Parser_t* parser, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Parses a function call's arguments, corresponds to the rule argumenty -> argument rest_args | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_fun_args(Parser_t* parser, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Parses an assignment or function call, roughly corresponds to the rules id_prikaz -> id id_prikaz_rest and id_prikaz_rest -> = hodnota | ( argumenty )
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_id_command_rest(Parser_t* parser, Data_buff_t* buff, FILE* input_stream);

/**
 * @brief Parses an optional by, corresponds to the rule by_opt -> by hodnota | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_by(Parser_t *parser);

/**
 * @brief Parses for loop range specs, corresponds to the rule range_spec -> to hodnota by_opt | range_spec -> until hodnota
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_range_spec(Parser_t *parser, Data_buff_t *buff, FILE *input_stream);

/**
 * @brief Parses for loop guards, corresponds to the rule guards -> if hodnota guards | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_guards(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table, FILE *input_stream);



/**
 * @brief Parses a loop, supports both while and for, corresponds to the rule cyklus -> while hodnota do blok | for id <- hodnota range_spec guards do blok
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_loop(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses an optional else statement, corresponds to the rule else_opt -> else stredniky_opt blok | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_optional_else(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses an if statement, corresponds to the rule vetveni -> if hodnota then blok else_opt
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_branching(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the rest of the commands, corresponds to the rule prikazy_zbytek -> ; stredniky_opt prikazy | eps
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_commands_rest(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses the current command, corresponds to the rules of the non-terminal prikaz
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_current_command(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a sequence of commands, corresponds to the rule prikazy -> prikaz prikazy_zbytek | Unit
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @returns true if parsed, false if parsing fails
 */
bool parse_commands(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

/**
 * @brief Parses a code block, corresponds to the rule blok -> prikazy
 * 
 * @param parser pointer to the parser structure to use for processing
 * @param node pointer to the node representing this element
 * @param buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @returns true if parsed, false if parsing fails
 */
bool parse_block(Parser_t* parser, Data_buff_t* buff, sym_table_t* sym_table, FILE* input_stream);

#endif // __PARSER_H__

/**
 * @brief AI usage notice: The contents of precedence_table were filled using AI based on the precedence table made by hand in Excel.
 * Model used: Claude Sonnet 5.5
 * Prompt used:
 * "Fill the static variable at the bottom of this message with values corresponding to the ones in the same cell in the attached spreadsheet. Ignore the row and column labels. Do not make any changes to the variable's definition, only fill its contents. 
 *  The following format describes how the values correspond (enum value - spreadsheet value):
 *  PTE_EMPTY - empty cell
 *  PTE_LESSER - <
 *  PTE_GREATER - >
 *  PTE_EQUAL - =
 *  PTE_SUCCESS - Úspěch analýzy
 *
 *  static const Precedence_Table_Element_t precedence_table[OP_COUNT+EXTRA_ROWS_COLS_PT][OP_COUNT+EXTRA_ROWS_COLS_PT] = {
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {}, 
 *    {} 
 *  };"
*/
#ifndef __PRECEDENCE_SA_H__
#define __PRECEDENCE_SA_H__

#include "scanner.h"
#include "symtable.h"
#include "parser.h"
#include <stdbool.h>
#include <stdio.h>
#include "ir.h"

#define PSA_STACK_CAPACITY 512
#define ADVANCE_TOKEN_PSA()                                                        \
  parser->current_token.type = -1;                                                  \
  parser->current_token.data.string.data = NULL;                                     \
  if (!advance_token(parser, data_buff, input_stream)) {                              \
    return psa_error_cleanup(&stack, &parser->current_token);                          \
  }

typedef enum Precedence_Table_Element_t {
  PTE_EMPTY,
  PTE_LESSER,
  PTE_GREATER,
  PTE_EQUAL,
  PTE_SUCCESS
} Precedence_Table_Element_t;

typedef enum Stack_Symbol_Kind_t {
  PSA_TERMINAL,     // scanner token (operator, bracket, identificator, literal)
  PSA_NON_TERMINAL, // non Terminal E (reduced Expression)
  PSA_HANDLE_START, // mark start expression '<'
  PSA_DOLLAR        // stack bottom '$'
} Stack_Symbol_Kind_t;

typedef enum PT_Index_t {
  PT_UNARY_NEG     = 0,  // unary -
  PT_AND           = 1,  // &&
  PT_OR            = 2,  // ||
  PT_UNARY_NOT     = 3,  // !
  PT_MUL           = 4,  // *
  PT_DIV           = 5,  // /
  PT_ADD           = 6,  // +
  PT_SUB           = 7,  // binary -
  PT_LT            = 8,  // <
  PT_GT            = 9,  // >
  PT_LE            = 10, // <=
  PT_GE            = 11, // >=
  PT_EQ            = 12, // ==
  PT_NEQ           = 13, // !=
  PT_OPERAND       = 14, // id, int, double, string, unit
  PT_OPENING_BRACE = 15, // (
  PT_CLOSING_BRACE = 16, // )
  PT_DOLLAR        = 17, // $ (end of expression)
  PT_COUNT         = 18
} PT_Index_t;

typedef struct Stack_Item_t {
  Stack_Symbol_Kind_t symbol_type;
  union {
    Token_t token;        // token data for terminals PSA_TERMINAL 
    struct {
      sym_type_t expr_type; // expression type for non terminals E 
                            // e.g. 3(INT) + 3(INT) -> E(INT)
      Operand resulting_operand; // value of operand is stored here
    }non_terminal;
  } data;
} Stack_Item_t;

typedef struct Stack_t {
  Stack_Item_t data[PSA_STACK_CAPACITY];
  int top;
} Stack_t;

/**
 * @brief Pushes terminal or non-terminal item onto the stack
 *
 * @param stack
 * @param item terminal/non-terminal
 * @param code pointer to the location to store the error code in
 * @return int 0 on success, -1 if stack is full
 */
int psa_stack_push(Stack_t *stack, Stack_Item_t item, Return_Code_t *code);

/**
 * @brief Pushes $ stack bottom symbol to an empty stack
 *
 * @param stack
 * @param code pointer to the location to store the error code in
 */
void psa_stack_init(Stack_t *stack, Return_Code_t *code);

/**
 * @brief Returns index of the first terminal on stack from top to bottom
 *
 * @param stack
 * @return int index if found, -1 if not
 */
int psa_stack_top(Stack_t *stack);


void psa_operand_free(Operand *o);

/**
 * @brief Frees all tokens and operands stored on stack
 *
 * @param stack
 */
void psa_stack_free(Stack_t *stack);

/**
 * @brief Inserts < after the topmost terminal
 *
 * @param stack
 * @param terminal_index index of top terminal
 * @param code pointer to the location to store the error code in
 * @return int -1 on error, 0 on success
 */
int psa_insert_handle_start(Stack_t *stack, int terminal_index, Return_Code_t *code);

/**
 * @brief Maps token to row/column index in the precedence table
 *
 * @param token token from scanner
 * @param parser Initialized parser
 * @param sym_table symbol table for distinguishing keywords from identifiers
 * @param is_unary distinguishes unary minus from binary minus
 * @param open_braces_count number of currently unclosed '(' inside the expression
 * @return PT_Index_t index into precedence table
 */
PT_Index_t psa_token_to_ptable_index(const Token_t *token, Parser_t* parser,
                                     sym_table_t *sym_table, bool is_unary,
                                     int open_braces_count);

/**
 * @brief Implementation of precedence syntax and semantic analysis for expressions
 *
 * @param parser pointer to the parser structure to use for processing
 * @param data_buff pointer to the data buffer
 * @param sym_table pointer to the sym table
 * @param type pointer to where the computed type should be stored, ignored if NULL
 * @param result_operand return parametr holds final operand for expression
 * @param input_stream which input stream to use, should be stdin outside of tests
 * @return int -1 on syntax/semantic error, 0 on success
 */
int psa(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table, sym_type_t* type, Operand* result_operand, FILE* input_stream);

/**
 * @brief Reduces handle on top of the stack and checks operand types
 *
 * @param stack
 * @param sym_table symbol table for identifier lookup
 * @param code pointer to the location to store the error code in
 * @param parser initialized parser
 * @return int 0 on success, -1 on syntax or type error
 */
int psa_reduce(Stack_t *stack, sym_table_t *sym_table, Return_Code_t *code, Parser_t* parser);

/**
 * @brief is numeric
 * 
 * @param type 
 * @return true  if INT, DOUBLE or ANY
 * @return false otherwise
 */
bool psa_is_numeric_type(sym_type_t type);

/**
 * @brief evaluates type of expression left_type op right_type
 * 
 * @param op operaction such as +,*, <, == ...
 * @param left_type left operand type (INT, BOOL, ...)
 * @param right_type right operand (INT, BOOL, ...)
 * @return sym_type_t 
 */
sym_type_t psa_eval_expression_type(Token_Type_t op, sym_type_t left_type,
                                       sym_type_t right_type);

/**
 * @brief frees allocated token data from stack
 * 
 * @param stack 
 * @param curr_token 
 * @return int -1 error
 */
int psa_error_cleanup(Stack_t *stack, Token_t *curr_token);


/**
 * @brief Parses a function call inside an expression and validates its arguments
 *  also emits function calls for code generation
 * @param parser parser
 * @param data_buff initialized data_buff(data_buff_init)
 * @param sym_table symbol table
 * @param result_operand return parametr holds final operand for expression 
 * @param input_stream input stream
 * @param ret_type output parameter for the function's return type
 * @return int 0 on success, -1 on syntax or semantic error
 */
int psa_parse_and_emit_function_call(Parser_t *parser, Data_buff_t *data_buff,
                            sym_table_t *sym_table, Operand* result_operand, FILE *input_stream,
                            sym_type_t *ret_type);

/**
 * @brief Checks whether a symbol table key corresponds to the boolean literal "true" or "false"
 *
 * @param sym_table symbol table
 * @param key symbol key returned by sym_lookup
 * @return -1 1 true 2 false
 */
int psa_is_bool_literal(sym_table_t *sym_table,
                        unsigned int key);
/**
 * @brief goes through all speculative functions , looking for match
 *
 * @param parser parser
 * @param data_buff initialized data_buff(data_buff_init)
 * @param sym_table symbol table
 * @param input_stream input stream
 * @param identifier name of speculative function
 * @return if match found retuns pointer to it if not returns pointer to a new one
 */
sym_t *find_or_create_speculative_function(Parser_t *parser, sym_table_t *sym_table, const char *identifier);
/**
 * @brief Parses a function call inside an expression and saves its atributes
 *
 * @param parser parser
 * @param data_buff initialized data_buff(data_buff_init)
 * @param sym_table symbol table
 * @param operand output operand
 * @param input_stream input stream
 * @param tmp pointer of symble where data will be saved
 * @return true if succsessful
 */
bool parse_speculative_arguments(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table, Operand* operand, FILE *input_stream, sym_t *tmp);
/**
 * @brief Validates a function call inside an expression with existing speculative function
 *
 * @param parser parser
 * @param data_buff initialized data_buff(data_buff_init)
 * @param sym_table symbol table
 * @param operand output operand
 * @param input_stream input stream
 * @param tmp pointer of symble where data will be saved
 * @return true if they match
 */
bool validate_speculative_arguments(Parser_t *parser, Data_buff_t *data_buff, sym_table_t *sym_table, Operand* operand,FILE *input_stream, sym_t *tmp);
/**
 * @brief saves and validates functions yet to be defined
 *
 * @param parser parser
 * @param data_buff initialized data_buff(data_buff_init)
 * @param sym_table symbol table
 * @param operand output operand
 * @param input_stream input stream
 * @param ret_type output parameter for the function's return type
 * @return -1 if failed 
 */
int psa_speculative_function(Parser_t *parser, Data_buff_t *data_buff,
                            sym_table_t *sym_table, Operand* operand,FILE *input_stream,
                            sym_type_t *ret_type);
/**
 * @brief Variant of searching symbol in scope with scope id return copy of function in parser
 * 
 * @param parser 
 * @param sym_table 
 * @param identifier 
 * @param scope_id also returns id of scope
 * @return unsigned int 
 */
unsigned int find_sym_in_scope_i(Parser_t *parser, sym_table_t *sym_table,
                               char *identifier, unsigned int *scope_id);


/**
 * @brief directly reduces function to E
 * 
 * @param parser parser
 * @param sym_table sym_table
 * @param data_buff data_budd
 * @param stack stack
 * @param input_stream  stream
 * @return int -1 on error 1 on success
 */
int psa_reduce_function(Parser_t* parser, sym_table_t* sym_table, Data_buff_t* data_buff, Stack_t* stack, FILE* input_stream );

#endif // __PRECEDENCE_SA_H__
#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"
#include <stdbool.h>

#define EXTRA_ROWS_COLS_PT 4

typedef enum {
  NODE_OPERATION,
  NODE_NUMBER,
  NODE_BLOCK,
  NODE_FUNCALL,
  NODE_IDENTIFIER
} Node_Type_t;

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
  OP_COUNT //exists solely to get the amount of operations, remove this if the enum is ever changed to no longer have consecutive values
} Operation_t;

typedef enum {
  PTE_EMPTY,
  PTE_LESSER,
  PTE_GREATER,
  PTE_EQUAL,
  PTE_SUCCESS
} Precedence_Table_Element_t;

typedef struct {
  int value_int;
  double value_double;
  String_t value_identifier;
} Node_Value_t;

typedef struct Node {
  Node_Value_t value;
  Node_Type_t type;
  Operation_t operation;
  unsigned int child_count;
  struct Node** children;
} Node_t;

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
bool node_init(Node_t* node, Node_Type_t node_type, Node_Value_t value, Operation_t operation, unsigned int child_count);

/**
 * @brief Recursively frees the given AST node and its children
 * 
 * @param node pointer to the relevant node
 */
void node_free(Node_t* node);

/**
 * @brief Checks if the given operation is a valid operation in IFJ26
 * 
 * @param operation the operation in question
 * @returns true if valid, false if invalid
 */
bool is_operation_valid(Operation_t operation);

#endif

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
#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"
#include <stdbool.h>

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
  OP_NEGATE //unary minus
} Operation_t;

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

/**
 * @brief Initializes a new AST node and allocates memory for its children
 * 
 * @param node pointer to the node to be initialized
 * @param node_type the type of the node
 * @param value a structure containing the desired values
 * @param operation if the node type is operation, the operation value gets set to this, otherwise the parameter is ignored and the value is set to NULL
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
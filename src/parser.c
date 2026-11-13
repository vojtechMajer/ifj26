/**
 * @file parser.c
 * @author Tomáš Koláček
 * @brief primary source file for the parser
 */

#include "parser.h"
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

bool is_operation_valid(Operation_t operation) {
  switch (operation) {
    case OP_ADD:
    case OP_SUBTRACT:
    case OP_MULTIPLY:
    case OP_DIVIDE:
    case OP_LESSER:
    case OP_GREATER:
    case OP_LESSER_OR_EQUAL:
    case OP_GREATER_OR_EQUAL:
    case OP_EQUALS:
    case OP_NOT_EQUALS:
    case OP_NEGATE:
    case OP_LOGICAL_NOT:
    case OP_LOGICAL_OR:
    case OP_LOGICAL_AND:
      return true;
    default:
      return false;
  }
}

bool node_init(Node_t* node, Node_Type_t node_type, Node_Value_t value, Operation_t operation, unsigned int child_count) {
  if (node == NULL) {
    return false;
  }

  node->type = node_type;
  node->value = value;
  node->children = NULL;
  node->child_count = child_count;

  if (node_type == NODE_OPERATION) {
    if (is_operation_valid(operation)) {
      node->operation = operation;
    } else {
      fprintf(stderr, "Attempted to assign invalid operation to AST node");
      return false;
    }
  } else {
    node->operation = -1;
  }
  
  if (child_count == 0) {
    node->children = NULL;
    return true;
  }
  node->children = calloc(child_count, sizeof(Node_t*));
  if (node->children == NULL) {
    return false;
  }
  return true;
}

void node_free(Node_t* node) {
  if (node == NULL) {
    return;
  }
  for (int i = 0; i < node->child_count; i++) {
    node_free(node->children[i]);
  }
  free(node->children);
  node->children = NULL;
}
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
      return true;
    case OP_SUBTRACT:
      return true;
    case OP_MULTIPLY:
      return true;
    case OP_DIVIDE:
      return true;
    case OP_LESSER:
      return true;
    case OP_GREATER:
      return true;
    case OP_LESSER_OR_EQUAL:
      return true;
    case OP_GREATER_OR_EQUAL:
      return true;
    case OP_EQUALS:
      return true;
    case OP_NOT_EQUALS:
      return true;
    case OP_NEGATE:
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
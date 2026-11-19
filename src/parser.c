/**
 * @file parser.c
 * @author Tomáš Koláček
 * @brief primary source file for the parser
 */

#include "parser.h"
#include "symtable.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Macro for calling the advance token function while handling failure,
 * only use inside functions where the parser, buffer and input stream are
 * passed, be careful when using it in general
 */
#define ADVANCE_TOKEN()                                                        \
  if (!advance_token(parser, buff, input_stream)) {                            \
    return false;                                                              \
  }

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

/*bool node_init(Node_t *node, Node_Type_t node_type, Node_Value_t value,
               Operation_t operation, unsigned int child_count) {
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
      fprintf(stderr, "Attempted to assign invalid operation to AST node\n");
      return false;
    }
  } else {
    node->operation = OP_NONE;
  }

  if (child_count == 0) {
    node->children = NULL;
    return true;
  }
  node->children = calloc(child_count, sizeof(Node_t));
  if (node->children == NULL) {
    return false;
  }
  return true;
}

void node_free(Node_t *node) {
  if (node == NULL) {
    return;
  }
  if (node->children != NULL) {
    for (int i = 0; i < node->child_count; i++) {
      node_free(&node->children[i]);
    }
  }
  if (node->type == NODE_PARAM) {
    free(node->value.value_identifier.data);
  }
  free(node->children);
  node->children = NULL;
  node->child_count = 0;
}*/

bool init_parser(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table,
                 FILE *input_stream) {
  if (parser == NULL || buff == NULL) {
    return false;
  }

  Token_t empty_token = {0};
  empty_token.type = -1;
  parser->current_token = empty_token;
  parser->next_token = empty_token;

  parser->return_code = 0;

  parser->keyword_ids[DEF_IDX] = sym_lookup(sym_table, "def");
  parser->keyword_ids[DO_IDX] = sym_lookup(sym_table, "do");
  parser->keyword_ids[DOUBLE_IDX] = sym_lookup(sym_table, "Double");
  parser->keyword_ids[ELSE_IDX] = sym_lookup(sym_table, "else");
  parser->keyword_ids[IF_IDX] = sym_lookup(sym_table, "if");
  parser->keyword_ids[IMPORT_IDX] = sym_lookup(sym_table, "import");
  parser->keyword_ids[INT_IDX] = sym_lookup(sym_table, "Int");
  parser->keyword_ids[RETURN_IDX] = sym_lookup(sym_table, "return");
  parser->keyword_ids[STRING_IDX] = sym_lookup(sym_table, "String");
  parser->keyword_ids[THEN_IDX] = sym_lookup(sym_table, "then");
  parser->keyword_ids[UNIT_IDX] = sym_lookup(sym_table, "Unit");
  parser->keyword_ids[VAL_IDX] = sym_lookup(sym_table, "val");
  parser->keyword_ids[VAR_IDX] = sym_lookup(sym_table, "var");
  parser->keyword_ids[WHILE_IDX] = sym_lookup(sym_table, "while");
  parser->keyword_ids[BOOL_IDX] = sym_lookup(sym_table, "Boolean");
  parser->keyword_ids[CASE_IDX] = sym_lookup(sym_table, "case");
  parser->keyword_ids[CLASS_IDX] = sym_lookup(sym_table, "class");
  parser->keyword_ids[EXTENSION_IDX] = sym_lookup(sym_table, "extension");
  parser->keyword_ids[FOR_IDX] = sym_lookup(sym_table, "for");
  parser->keyword_ids[LIST_IDX] = sym_lookup(sym_table, "List");
  parser->keyword_ids[MATCH_IDX] = sym_lookup(sym_table, "match");
  parser->keyword_ids[TYPE_IDX] = sym_lookup(sym_table, "type");
  parser->keyword_ids[TRUE_IDX] = sym_lookup(sym_table, "true");
  parser->keyword_ids[FALSE_IDX] = sym_lookup(sym_table, "false");

  // not sure if @main should be a keyword but treating it like one for now
  parser->keyword_ids[MAIN_IDX] = sym_insert(sym_table, "@main");

  ADVANCE_TOKEN();

  return true;
}

void parser_destroy(Parser_t *parser) {
  if (parser == NULL) {
    return;
  }
  token_free(parser->current_token);
  token_free(parser->next_token);
}

bool request_token(Token_t *token_addr, unsigned int *return_code,
                   Data_buff_t *buff, FILE *input_stream) {
  if (buff == NULL) {
    return false;
  }

  Token_t token;
  do {
    token = get_token(input_stream, buff);
  } while (token.type == COMMENT_NEW_LINE_TOKEN ||
           token.type == COMMENT_SPACE_TOKEN);

  if (token.type == INVALID_TOKEN || token.type == MEMORY_ERROR) {
    fprintf(stderr, "Parser received invalid token\n");
    *return_code = 1;
    return false;
  }
  *token_addr = token;
  return true;
}

bool advance_token(Parser_t *parser, Data_buff_t *buff, FILE *input_stream) {
  if (parser == NULL || buff == NULL) {
    return false;
  }

  if (parser->current_token.type == IDENTIFIER_TOKEN ||
      parser->current_token.type == STRING_TOKEN) {
    token_free(parser->current_token);
  }

  if (parser->next_token.type == -1) {
    if (!request_token(&parser->next_token, &parser->return_code, buff,
                       input_stream)) {
      return false;
    }
  }
  parser->current_token = parser->next_token;
  parser->next_token.data.string.data = NULL;
  parser->next_token.type = -1;

  if (!request_token(&parser->next_token, &parser->return_code, buff,
                     input_stream)) {
    return false;
  }
  return true;
}

bool parse_program_prologue(Parser_t *parser, sym_table_t *sym_table,
                            Data_buff_t *buff, FILE *input_stream) {
  if (parser->current_token.type != IDENTIFIER_TOKEN ||
      parser->next_token.type != IDENTIFIER_TOKEN) {
    return false;
  }

  unsigned int import = parser->keyword_ids[IMPORT_IDX];
  unsigned int token_id =
      sym_lookup(sym_table, parser->current_token.data.string.data);

  if (token_id != import ||
      strcmp(parser->next_token.data.string.data, "ifj26") != 0) {
    return false;
  }

  ADVANCE_TOKEN();
  ADVANCE_TOKEN();

  if (parser->current_token.type != DOT_TOKEN ||
      parser->next_token.type != ASTERISK_TOKEN) {
    return false;
  }

  ADVANCE_TOKEN();
  ADVANCE_TOKEN();

  return true;
}

bool parse_program(Parser_t *parser, sym_table_t *sym_table, Data_buff_t *buff,
                   FILE *input_stream) {

  if (!init_parser(parser, buff, sym_table, input_stream)) {
    parser_destroy(parser);
    return false;
  }

  if (!parse_program_prologue(parser, sym_table, buff, input_stream)) {
    parser_destroy(parser);
    return false;
  }

  if (!parse_fun_list(parser, buff, sym_table, input_stream)) {
    parser_destroy(parser);
    return false;
  }

  if (parser->current_token.type != EOF_TOKEN) {
    parser_destroy(parser);
    return false;
  }

  parser_destroy(parser);

  return true;
}
bool parse_fun_list(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table,
                    FILE *input_stream) {

  if (parse_fun_def_start(parser, buff, sym_table, input_stream)) {
    if (!parse_fun_def(parser, buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_fun_list(parser, buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_fun_def(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table,
                   FILE *input_stream) {
  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return false;
  }

  ADVANCE_TOKEN();

  if (parser->current_token.type != UNIT_TOKEN) {
    if (parser->current_token.type != OPENING_BRACE_TOKEN) {
      return false;
    }
    ADVANCE_TOKEN();
    if (!parse_fun_params(parser, buff, sym_table, input_stream)) {
      return false;
    }

    if (parser->current_token.type != CLOSING_BRACE_TOKEN) {
      return false;
    }
  }

  ADVANCE_TOKEN();

  if (parser->current_token.type == COLON_TOKEN) {
    ADVANCE_TOKEN();
    if (!parse_type(&parser->current_token, sym_table, parser->keyword_ids)) {
      return false;
    }
    ADVANCE_TOKEN();
  }
  if (parser->current_token.type != ASSIGMENT_TOKEN) {
    return false;
  }

  ADVANCE_TOKEN();

  if (!parse_block(parser, buff, sym_table, input_stream)) {
    return false;
  }

  return true;
}
bool parse_fun_def_start(Parser_t *parser, Data_buff_t *buff,
                         sym_table_t *sym_table, FILE *input_stream) {

  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return false;
  }

  unsigned int main = parser->keyword_ids[MAIN_IDX];
  unsigned int def = parser->keyword_ids[DEF_IDX];
  unsigned int token_id =
      sym_lookup(sym_table, parser->current_token.data.string.data);

  if (token_id == main) {
    ADVANCE_TOKEN();
    if (parser->current_token.type != IDENTIFIER_TOKEN) {
      return false;
    }
    token_id = sym_lookup(sym_table, parser->current_token.data.string.data);
  }
  if (token_id == def) {
    ADVANCE_TOKEN();
    return true;
  }

  return false;
}
bool parse_fun_params(Parser_t *parser, Data_buff_t *buff,
                      sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    if (!parse_current_param(parser, buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_fun_params_rest(parser, buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_fun_params_rest(Parser_t *parser, Data_buff_t *buff,
                           sym_table_t *sym_table, FILE *input_stream) {
  ADVANCE_TOKEN();
  if (parser->current_token.type == COMMA_TOKEN) {
    ADVANCE_TOKEN();
    if (!parse_current_param(parser, buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_fun_params_rest(parser, buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_current_param(Parser_t *parser, Data_buff_t *buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN &&
      parser->next_token.type == COLON_TOKEN) {

    ADVANCE_TOKEN();
    ADVANCE_TOKEN();
    if (parser->current_token.type == IDENTIFIER_TOKEN) {
      if (parse_type(&parser->current_token, sym_table, parser->keyword_ids)) {
        return true;
      }
    }
  }
  return false;
}
bool parse_type(Token_t *token, sym_table_t *sym_table,
                unsigned int keywords[]) {
  if (token->type != IDENTIFIER_TOKEN) {
    return false;
  }

  unsigned int token_id = sym_lookup(sym_table, token->data.string.data);

  if (token_id == keywords[INT_IDX] || token_id == keywords[DOUBLE_IDX] ||
      token_id == keywords[STRING_IDX] || token_id == keywords[UNIT_IDX] ||
      token_id == keywords[BOOL_IDX]) {
    return true;
  }

  return false;
}
bool parse_optional_semicolon(Parser_t *parser, Data_buff_t *buff,
                              FILE *input_stream) {
  ADVANCE_TOKEN();
  while (parser->current_token.type == SEMICOLON_TOKEN) {
    ADVANCE_TOKEN();
  }
  return true;
}
bool parse_optional_type(Parser_t *parser, Data_buff_t *buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == COLON_TOKEN) {
    if (!parse_type(&parser->next_token, sym_table, parser->keyword_ids)) {
      return false;
    }
    ADVANCE_TOKEN();
    ADVANCE_TOKEN();
  }
  return true;
}
bool parse_var_declaration(Parser_t *parser, Data_buff_t *buff,
                           sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string == parser->keyword_ids[VAL_IDX] ||
        current_string == parser->keyword_ids[VAR_IDX]) {

      ADVANCE_TOKEN();
      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();
      if (!parse_optional_type(parser, buff, sym_table, input_stream)) {
        return false;
      }

      if (parser->current_token.type != ASSIGMENT_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();
      // TODO: implement check for expression when they get implemented
      ADVANCE_TOKEN();
      return true;
    }
  }
  return false;
}
bool parse_fun_args_rest(Parser_t *parser, Data_buff_t *buff,
                         FILE *input_stream) {
  if (parser->current_token.type == COMMA_TOKEN) {
    ADVANCE_TOKEN();
    // TODO: implement check for expression when they get implemented
    ADVANCE_TOKEN();
    if (!parse_fun_args_rest(parser, buff, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_fun_args(Parser_t *parser, Data_buff_t *buff, FILE *input_stream) {
  // TODO: implement check for expression when they get implemented
  ADVANCE_TOKEN();
  if (!parse_fun_args_rest(parser, buff, input_stream)) {
    return false;
  }
  return true;
}
bool parse_id_command_rest(Parser_t *parser, Data_buff_t *buff,
                           FILE *input_stream) {
  if (parser->next_token.type == ASSIGMENT_TOKEN) {
    ADVANCE_TOKEN();
    // TODO: implement check for expression when they get implemented
    ADVANCE_TOKEN();
    return true;
  }
  if (parser->next_token.type == UNIT_TOKEN) {
    ADVANCE_TOKEN();
    ADVANCE_TOKEN();
    return true;
  }
  if (parser->next_token.type == OPENING_BRACE_TOKEN) {
    if (!parse_fun_args(parser, buff, input_stream)) {
      return false;
    }
    ADVANCE_TOKEN();
    if (parser->current_token.type == CLOSING_BRACE_TOKEN) {
      ADVANCE_TOKEN();
      return true;
    }
  }
  return false;
}
bool parse_optional_by(Parser_t *parser) {
  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return false;
  }
  if (strcmp(parser->current_token.data.string.data, "by") == 0) {
    // TODO: implement check for expression when they get implemented
  }
  return true;
}
bool parse_range_spec(Parser_t *parser, Data_buff_t *buff, FILE *input_stream) {
  if (strcmp(parser->current_token.data.string.data, "to") == 0) {
    ADVANCE_TOKEN();
    // TODO: implement check for expression when they get implemented
    ADVANCE_TOKEN();
    if (!parse_optional_by(parser)) {
      return false;
    }
    return true;
  } else if (strcmp(parser->current_token.data.string.data, "until") == 0) {
    ADVANCE_TOKEN();
    // TODO: implement check for expression when they get implemented
    ADVANCE_TOKEN();
    return true;
  } else {
    return false;
  }
}
bool parse_guards(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table,
                  FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    if (sym_lookup(sym_table, parser->current_token.data.string.data) !=
        parser->keyword_ids[IF_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    // TODO: implement check for expression when they get implemented
    ADVANCE_TOKEN();
    if (!parse_guards(parser, buff, sym_table, input_stream)) {
      return false;
    }
    return true;
  }
  return true;
}
bool parse_loop(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table,
                FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string == parser->keyword_ids[WHILE_IDX]) { // while
      ADVANCE_TOKEN();
      // TODO: implement check for expression when they get implemented
      ADVANCE_TOKEN();
      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      current_string =
          sym_lookup(sym_table, parser->current_token.data.string.data);
      if (current_string != parser->keyword_ids[DO_IDX]) {
        return false;
      }
      ADVANCE_TOKEN();
      if (!parse_block(parser, buff, sym_table, input_stream)) {
        return false;
      }
      return true;
    }
    if (current_string == parser->keyword_ids[FOR_IDX]) { // for
      ADVANCE_TOKEN();
      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();
      if (parser->current_token.type != LESS_THAN_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();
      if (parser->current_token.type != MINUS_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();

      // TODO: implement check for expression when they get implemented

      ADVANCE_TOKEN();

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (!parse_range_spec(parser, buff, input_stream)) {
        return false;
      }

      if (parser->current_token.type == IDENTIFIER_TOKEN) {
        if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
            parser->keyword_ids[IF_IDX]) {
          if (!parse_guards(parser, buff, sym_table, input_stream)) {
            return false;
          }
        }
      }

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (sym_lookup(sym_table, parser->current_token.data.string.data) !=
          parser->keyword_ids[DO_IDX]) {
        return false;
      }

      ADVANCE_TOKEN();
      if (!parse_block(parser, buff, sym_table, input_stream)) {
        return false;
      }
      return true;
    }
  }
  return false;
}
bool parse_optional_else(Parser_t *parser, Data_buff_t *buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string != parser->keyword_ids[ELSE_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    if (!parse_optional_semicolon(parser, buff, input_stream)) {
      return false;
    }
    if (!parse_block(parser, buff, sym_table, input_stream)) {
      return false;
    }
    return true;
  }
  return true;
}
bool parse_branching(Parser_t *parser, Data_buff_t *buff,
                     sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string != parser->keyword_ids[IF_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    // TODO: implement check for expression when they get implemented
    ADVANCE_TOKEN();
    if (parser->current_token.type != IDENTIFIER_TOKEN) {
      return false;
    }
    current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string != parser->keyword_ids[THEN_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    if (!parse_block(parser, buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_optional_else(parser, buff, sym_table, input_stream)) {
      return false;
    }
    return true;
  }
  return false;
}
bool parse_commands_rest(Parser_t *parser, Data_buff_t *buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == SEMICOLON_TOKEN) {
    if (!parse_optional_semicolon(parser, buff, input_stream)) {
      return false;
    }
    if (!parse_commands(parser, buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_current_command(Parser_t *parser, Data_buff_t *buff,
                           sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string == parser->keyword_ids[RETURN_IDX]) {
      ADVANCE_TOKEN();
      return true;
    } // TODO: should also check for an optional expression, add when
      // expressions are implemented
    if (current_string == parser->keyword_ids[VAR_IDX] ||
        current_string == parser->keyword_ids[VAL_IDX]) {
      if (parse_var_declaration(parser, buff, sym_table, input_stream)) {
        return true;
      }
    }
    if (current_string == sym_table->table_size + 1) {
      if (parse_id_command_rest(parser, buff, input_stream)) {
        return true;
      }
    }
    if (current_string == parser->keyword_ids[WHILE_IDX] ||
        current_string == parser->keyword_ids[FOR_IDX]) {
      if (parse_loop(parser, buff, sym_table, input_stream)) {
        return true;
      }
    }
    if (current_string == parser->keyword_ids[IF_IDX]) {
      if (parse_branching(parser, buff, sym_table, input_stream)) {
        return true;
      }
    }
  }
  return false;
}
bool parse_commands(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table,
                    FILE *input_stream) {
  if (parser->current_token.type != UNIT_TOKEN) {
    if (!parse_current_command(parser, buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_commands_rest(parser, buff, sym_table, input_stream)) {
      return false;
    }
  } else {
    ADVANCE_TOKEN();
  }

  return true;
}
bool parse_block(Parser_t *parser, Data_buff_t *buff, sym_table_t *sym_table,
                 FILE *input_stream) {
  if (!parse_commands(parser, buff, sym_table, input_stream)) {
    return false;
  }
  return true;
}

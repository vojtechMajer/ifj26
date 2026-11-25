/**
 * @file parser.c
 * @author Tomáš Koláček
 * @brief primary source file for the parser
 */

#include "parser.h"
#include "precedence_sa.h"
#include "scanner.h"
#include "symtable.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool init_parser(Parser_t *parser, Data_buff_t *data_buff,
                 sym_table_t *sym_table, FILE *input_stream) {
  if (parser == NULL || data_buff == NULL) {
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
  parser->keyword_ids[TO_IDX] = sym_lookup(sym_table, "to");
  parser->keyword_ids[UNTIL_IDX] = sym_lookup(sym_table, "until");
  parser->keyword_ids[BY_IDX] = sym_lookup(sym_table, "by");

  // the @main dilemma needs to be solved, i'd say just make it a keyword and be
  // done with it
  parser->keyword_ids[MAIN_IDX] = sym_insert(sym_table, "@main");
  sym_set_type_t(sym_table, parser->keyword_ids[MAIN_IDX], KEYWORD);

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
                   Data_buff_t *data_buff, FILE *input_stream) {
  if (data_buff == NULL) {
    return false;
  }

  Token_t token;
  do {
    token = get_token(input_stream, data_buff, NL_OPTIONAL);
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

bool advance_token(Parser_t *parser, Data_buff_t *data_buff,
                   FILE *input_stream) {
  if (parser == NULL || data_buff == NULL) {
    return false;
  }

  if (parser->current_token.type == IDENTIFIER_TOKEN ||
      parser->current_token.type == STRING_TOKEN) {
    token_free(parser->current_token);
  }

  if (parser->next_token.type == -1) {
    if (!request_token(&parser->next_token, &parser->return_code, data_buff,
                       input_stream)) {
      return false;
    }
  }
  parser->current_token = parser->next_token;
  parser->next_token.data.string.data = NULL;
  parser->next_token.type = -1;

  if (!request_token(&parser->next_token, &parser->return_code, data_buff,
                     input_stream)) {
    return false;
  }
  return true;
}

bool parse_program_prologue(Parser_t *parser, sym_table_t *sym_table,
                            Data_buff_t *data_buff, FILE *input_stream) {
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

bool parse_program(Parser_t *parser, sym_table_t *sym_table,
                   Data_buff_t *data_buff, FILE *input_stream) {

  if (!init_parser(parser, data_buff, sym_table, input_stream)) {
    parser_destroy(parser);
    return false;
  }

  if (!parse_program_prologue(parser, sym_table, data_buff, input_stream)) {
    parser_destroy(parser);
    return false;
  }

  if (!parse_fun_list(parser, data_buff, sym_table, input_stream)) {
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
bool parse_fun_list(Parser_t *parser, Data_buff_t *data_buff,
                    sym_table_t *sym_table, FILE *input_stream) {

  if (parse_fun_def_start(parser, data_buff, sym_table, input_stream)) {
    if (!parse_fun_def(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_fun_list(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  }
  if (parser->current_token.type != EOF_TOKEN) {
    return false;
  }
  return true;
}
bool parse_fun_def(Parser_t *parser, Data_buff_t *data_buff,
                   sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return false;
  }

  ADVANCE_TOKEN();

  if (parser->current_token.type != UNIT_TOKEN) {
    if (parser->current_token.type != OPENING_BRACE_TOKEN) {
      return false;
    }
    ADVANCE_TOKEN();
    if (!parse_fun_params(parser, data_buff, sym_table, input_stream)) {
      return false;
    }

    if (parser->current_token.type != CLOSING_BRACE_TOKEN) {
      return false;
    }
  }

  ADVANCE_TOKEN();

  if (parser->current_token.type == COLON_TOKEN) {
    ADVANCE_TOKEN();
    sym_type_t type;
    if (!parse_type(&parser->current_token, sym_table, &type,
                    parser->keyword_ids)) {
      return false;
    }
    ADVANCE_TOKEN();
  }
  if (parser->current_token.type != ASSIGMENT_TOKEN) {
    return false;
  }

  ADVANCE_TOKEN();

  if (!parse_block(parser, data_buff, sym_table, input_stream)) {
    return false;
  }

  return true;
}
bool parse_fun_def_start(Parser_t *parser, Data_buff_t *data_buff,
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
bool parse_fun_params(Parser_t *parser, Data_buff_t *data_buff,
                      sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    if (!parse_current_param(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_fun_params_rest(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_fun_params_rest(Parser_t *parser, Data_buff_t *data_buff,
                           sym_table_t *sym_table, FILE *input_stream) {
  ADVANCE_TOKEN();
  if (parser->current_token.type == COMMA_TOKEN) {
    ADVANCE_TOKEN();
    if (!parse_current_param(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_fun_params_rest(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_current_param(Parser_t *parser, Data_buff_t *data_buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN &&
      parser->next_token.type == COLON_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (sym_get_type_t(sym_table, current_string) == KEYWORD) {
      return false;
    }
    if (current_string == sym_table->table_size + 1) {
      unsigned int key =
          sym_insert(sym_table, parser->current_token.data.string.data);
      ADVANCE_TOKEN();
      ADVANCE_TOKEN();
      if (parser->current_token.type == IDENTIFIER_TOKEN) {
        sym_type_t type;
        if (parse_type(&parser->current_token, sym_table, &type,
                       parser->keyword_ids)) {
          sym_set_type_t(sym_table, key, type);
          sym_set_initilized(sym_table, key, 1);
          return true;
        }
      }
    }
  } else {
    return false;
  }

  return false;
}
bool parse_type(Token_t *token, sym_table_t *sym_table, sym_type_t *type,
                unsigned int keywords[]) {
  if (token->type != IDENTIFIER_TOKEN || type == NULL) {
    return false;
  }

  unsigned int token_id = sym_lookup(sym_table, token->data.string.data);

  if (token_id == keywords[INT_IDX]) {
    *type = INT;
  } else if (token_id == keywords[DOUBLE_IDX]) {
    *type = DOUBLE;
  } else if (token_id == keywords[STRING_IDX]) {
    *type = STRING;
  } else if (token_id == keywords[UNIT_IDX]) {
    *type = UNIT;
  } else if (token_id == keywords[BOOL_IDX]) {
    *type = BOOL;
  } else {
    return false;
  }

  return true;
}
bool parse_optional_semicolon(Parser_t *parser, Data_buff_t *data_buff,
                              FILE *input_stream) {
  while (parser->current_token.type == SEMICOLON_TOKEN) {
    ADVANCE_TOKEN();
  }
  return true;
}
bool parse_optional_type(Parser_t *parser, Data_buff_t *data_buff,
                         sym_type_t *type, sym_table_t *sym_table,
                         FILE *input_stream) {
  if (parser->current_token.type == COLON_TOKEN) {
    if (!parse_type(&parser->next_token, sym_table, type,
                    parser->keyword_ids)) {
      return false;
    }
    ADVANCE_TOKEN();
    ADVANCE_TOKEN();
  }
  return true;
}
bool parse_var_declaration(Parser_t *parser, Data_buff_t *data_buff,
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
      unsigned int key =
          sym_insert(sym_table, parser->current_token.data.string.data);
      ADVANCE_TOKEN();

      sym_type_t first_type = UNSET;
      if (!parse_optional_type(parser, data_buff, &first_type, sym_table,
                               input_stream)) {
        return false;
      }

      if (parser->current_token.type != ASSIGMENT_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();

      sym_type_t second_type;

      if (!parse_expression(parser, data_buff, sym_table, &second_type,
                            input_stream)) {
        return false;
      }

      if (first_type != second_type && first_type != UNSET) {
        return false;
      }

      sym_set_type_t(sym_table, key, second_type);
      sym_set_initilized(sym_table, key, 1);

      return true;
    }
  }
  return false;
}
bool parse_fun_args_rest(Parser_t *parser, Data_buff_t *data_buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == COMMA_TOKEN) {
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
    if (!parse_fun_args_rest(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_fun_args(Parser_t *parser, Data_buff_t *data_buff,
                    sym_table_t *sym_table, FILE *input_stream) {
  ADVANCE_TOKEN();
  ADVANCE_TOKEN();
  if (is_token_expression_compatible(parser)) {
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
  }
  if (!parse_fun_args_rest(parser, data_buff, sym_table, input_stream)) {
    return false;
  }
  return true;
}
bool parse_id_command_rest(Parser_t *parser, Data_buff_t *data_buff,
                           sym_table_t *sym_table, FILE *input_stream) {
  if (parser->next_token.type == ASSIGMENT_TOKEN) {
    ADVANCE_TOKEN();
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
    return true;
  }
  if (parser->next_token.type == UNIT_TOKEN) {
    ADVANCE_TOKEN();
    ADVANCE_TOKEN();
    return true;
  }
  if (parser->next_token.type == OPENING_BRACE_TOKEN) {
    if (!parse_fun_args(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    if (parser->current_token.type == CLOSING_BRACE_TOKEN) {
      ADVANCE_TOKEN();
      return true;
    }
  }
  return false;
}
bool parse_optional_by(Parser_t *parser, Data_buff_t *data_buff,
                       sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return true;
  }
  if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
      parser->keyword_ids[BY_IDX]) {
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_range_spec(Parser_t *parser, Data_buff_t *data_buff,
                      sym_table_t *sym_table, FILE *input_stream) {
  if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
      parser->keyword_ids[TO_IDX]) {
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
    if (!parse_optional_by(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    return true;
  } else if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
             parser->keyword_ids[UNTIL_IDX]) {
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
    return true;
  } else {
    return false;
  }
}
bool parse_guards(Parser_t *parser, Data_buff_t *data_buff,
                  sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string == parser->keyword_ids[DO_IDX]) {
      return true;
    }
    if (current_string != parser->keyword_ids[IF_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
    if (!parse_guards(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    return true;
  }
  return true;
}
bool parse_loop(Parser_t *parser, Data_buff_t *data_buff,
                sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string == parser->keyword_ids[WHILE_IDX]) { // while
      ADVANCE_TOKEN();
      if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
        return false;
      }
      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      current_string =
          sym_lookup(sym_table, parser->current_token.data.string.data);
      if (current_string != parser->keyword_ids[DO_IDX]) {
        return false;
      }
      ADVANCE_TOKEN();
      if (!parse_block(parser, data_buff, sym_table, input_stream)) {
        return false;
      }
      return true;
    }
    if (current_string == parser->keyword_ids[FOR_IDX]) { // for
      ADVANCE_TOKEN();
      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      unsigned int key =
          sym_insert(sym_table, parser->current_token.data.string.data);

      ADVANCE_TOKEN();
      if (parser->current_token.type != LESS_THAN_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();
      if (parser->current_token.type != MINUS_TOKEN) {
        return false;
      }
      ADVANCE_TOKEN();

      if (!is_token_expression_compatible(parser)) {
        return false;
      }

      sym_type_t type;
      if (!parse_expression(parser, data_buff, sym_table, &type,
                            input_stream)) {
        return false;
      }

      sym_set_type_t(sym_table, key, type);
      sym_set_initilized(sym_table, key, 1);

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (!parse_range_spec(parser, data_buff, sym_table, input_stream)) {
        return false;
      }

      if (parser->current_token.type == IDENTIFIER_TOKEN) {
        if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
            parser->keyword_ids[IF_IDX]) {
          if (!parse_guards(parser, data_buff, sym_table, input_stream)) {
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
      if (!parse_block(parser, data_buff, sym_table, input_stream)) {
        return false;
      }
      return true;
    }
  }
  return false;
}
bool parse_optional_else(Parser_t *parser, Data_buff_t *data_buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string != parser->keyword_ids[ELSE_IDX]) {
      return true;
    }
    ADVANCE_TOKEN();
    if (!parse_optional_semicolon(parser, data_buff, input_stream)) {
      return false;
    }
    if (!parse_block(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    return true;
  }
  return true;
}
bool parse_branching(Parser_t *parser, Data_buff_t *data_buff,
                     sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string != parser->keyword_ids[IF_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, NULL, input_stream)) {
      return false;
    }
    if (parser->current_token.type != IDENTIFIER_TOKEN) {
      return false;
    }
    current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string != parser->keyword_ids[THEN_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    if (!parse_block(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_optional_else(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    return true;
  }
  return false;
}
bool is_token_expression_compatible(Parser_t *parser) {
  return parser->current_token.type == IDENTIFIER_TOKEN ||
         parser->current_token.type == INTEGER_TOKEN ||
         parser->current_token.type == DOUBLE_TOKEN ||
         parser->current_token.type == STRING_TOKEN ||
         parser->current_token.type == MINUS_TOKEN ||
         parser->current_token.type == NOT_TOKEN ||
         parser->current_token.type == OPENING_BRACE_TOKEN ||
         parser->current_token.type == UNIT_TOKEN;
}
bool parse_expression(Parser_t *parser, Data_buff_t *data_buff,
                      sym_table_t *sym_table, sym_type_t *type,
                      FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
        parser->keyword_ids[IF_IDX]) {
      sym_type_t if_type, then_type, else_type;

      ADVANCE_TOKEN();
      if (psa(parser, data_buff, sym_table, &if_type, input_stream) == -1) {
        return false;
      }
      if (if_type != BOOL) {
        return false;
      }

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (sym_lookup(sym_table, parser->current_token.data.string.data) !=
          parser->keyword_ids[THEN_IDX]) {
        return false;
      }
      ADVANCE_TOKEN();

      if (psa(parser, data_buff, sym_table, &then_type, input_stream) == -1) {
        return false;
      }

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (sym_lookup(sym_table, parser->current_token.data.string.data) !=
          parser->keyword_ids[ELSE_IDX]) {
        return false;
      }
      ADVANCE_TOKEN();

      if (psa(parser, data_buff, sym_table, &else_type, input_stream) == -1) {
        return false;
      }
      if (then_type != else_type) {
        return false;
      }
      return true;
    }
  }
  if (psa(parser, data_buff, sym_table, type, input_stream) == -1) {
    return false;
  }
  return true;
}
bool parse_commands_rest(Parser_t *parser, Data_buff_t *data_buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == SEMICOLON_TOKEN) {
    if (!parse_optional_semicolon(parser, data_buff, input_stream)) {
      return false;
    }
    if (!parse_commands(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  }
  return true;
}
bool parse_current_command(Parser_t *parser, Data_buff_t *data_buff,
                           sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string == parser->keyword_ids[RETURN_IDX]) {
      ADVANCE_TOKEN();
      if (is_token_expression_compatible(parser)) {
        if (!parse_expression(parser, data_buff, sym_table, NULL,
                              input_stream)) {
          return false;
        }
      }
      return true;
    }
    if (current_string == parser->keyword_ids[VAR_IDX] ||
        current_string == parser->keyword_ids[VAL_IDX]) {
      if (parse_var_declaration(parser, data_buff, sym_table, input_stream)) {
        return true;
      }
    }
    if (sym_get_type_t(sym_table, current_string) != KEYWORD) {
      if (parse_id_command_rest(parser, data_buff, sym_table, input_stream)) {
        return true;
      }
    }
    if (current_string == parser->keyword_ids[WHILE_IDX] ||
        current_string == parser->keyword_ids[FOR_IDX]) {
      if (parse_loop(parser, data_buff, sym_table, input_stream)) {
        return true;
      }
    }
    if (current_string == parser->keyword_ids[IF_IDX]) {
      if (parse_branching(parser, data_buff, sym_table, input_stream)) {
        return true;
      }
    }
  }
  return false;
}
bool parse_commands(Parser_t *parser, Data_buff_t *data_buff,
                    sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type != UNIT_TOKEN) {
    if (!parse_current_command(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
    if (!parse_commands_rest(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  } else {
    ADVANCE_TOKEN();
  }

  return true;
}
bool parse_block(Parser_t *parser, Data_buff_t *data_buff,
                 sym_table_t *sym_table, FILE *input_stream) {
  if (!parse_commands(parser, data_buff, sym_table, input_stream)) {
    return false;
  }
  return true;
}

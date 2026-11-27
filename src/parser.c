/**
 * @file parser.c
 * @author Tomáš Koláček
 * @brief primary source file for the parser
 */

#include "parser.h"
#include "codegen.h"
#include "precedence_sa.h"
#include "scanner.h"
#include "symtable.h"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool handle_implicit_return(Parser_t *parser, Data_buff_t *data_buff,
                            FILE *input_stream, sym_type_t expr_type,
                            Operand result);

bool init_parser(Parser_t *parser, Data_buff_t *data_buff,
                 sym_table_t *sym_table, FILE *input_stream) {
  if (parser == NULL || data_buff == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }

  Token_t empty_token = {0};
  empty_token.type = -1;
  parser->current_token = empty_token;
  parser->next_token = empty_token;

  parser->return_code = 0;
  parser->current_return_type = UNIT;
  init_stack(&parser->scope_stack);

  parser->program = ir_program_new();
  if (parser->program == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    parser_destroy(parser);
    return false;
  }
  parser->current_func = NULL;

  parser->main_counter = 0;
  parser->next_scope_id = 0;

  if (!scope_enter(parser, false)) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  } // global scope, functions only
  linked_list_init(&parser->sp_functions);
  if (!built_in_functions_init(sym_table)) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }

  // cache keywords in parser so we don't have to keep calling sym_lookup all
  // the time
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

  parser->keyword_ids[MAIN_IDX] = sym_insert(sym_table, "@main");
  sym_set_type_t(sym_table, parser->keyword_ids[MAIN_IDX], KEYWORD);

  ADVANCE_TOKEN();

  return true;
}

void set_parser_return_code(Parser_t *parser, Return_Code_t code) {
  if (parser == NULL) {
    return;
  }
  if (parser->return_code == 0) {
    parser->return_code = code;
  }
}

void parser_destroy(Parser_t *parser) {
  if (parser == NULL) {
    return;
  }
  token_free(parser->current_token);
  token_free(parser->next_token);
  while (!is_stack_empty(&parser->scope_stack)) {
    Scope_t *scope = stack_pop(&parser->scope_stack);
    free(scope->keys);
    free(scope);
  }
  ir_func_free(parser->current_func);
  ir_program_free(parser->program);
}

bool scope_enter(Parser_t *parser, bool is_indented) {
  if (is_stack_full(&parser->scope_stack)) {
    set_parser_return_code(parser, INTERNAL_ERR);
    fprintf(stderr, "Scope stack is full\n");
    return false;
  }

  Scope_t *scope = malloc(sizeof(Scope_t));
  if (scope == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }
  // allocate space for MAG_MAX_SIZE
  // keys then expand if necessary
  scope->keys = malloc(MAG_MAX_SIZE * sizeof(unsigned int));
  if (scope->keys == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }
  scope->count = 0;
  scope->indentation = parser->current_token.indentation;
  scope->is_indented = (is_indented && parser->current_token.first_on_line);
  // since this is the next scope, set its id to the
  // one stored in the parser and increment it there
  scope->id = parser->next_scope_id++;

  Scope_t *parent_scope = stack_peek(&parser->scope_stack);

  // current token is first on its line and its indentation
  // isn't greater than the parent scope's -> error
  if (parser->current_token.first_on_line) {
    if (parser->current_token.indentation <= parent_scope->indentation) {
      return false;
    }
  }

  stack_push(&parser->scope_stack, scope);
  return true;
}
bool scope_leave(Parser_t *parser, sym_table_t *sym_table) {
  if (is_stack_empty(&parser->scope_stack)) {
    return true;
  }

  Scope_t *scope = stack_pop(&parser->scope_stack);
  for (int i = 0; i < scope->count; i++) {
    if (!sym_delete(sym_table, scope->keys[i])) { // delete all keys in the
                                                  // scope
      set_parser_return_code(parser, INTERNAL_ERR);
      return false;
    }
  }

  free(scope->keys);
  free(scope);
  return true;
}
bool add_sym_to_scope(Parser_t *parser, sym_table_t *sym_table,
                      const char *identifier) {
  Scope_t *scope = stack_peek(&parser->scope_stack);
  if (scope == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }
  if (sym_get_type_t(sym_table, sym_lookup(sym_table, identifier)) ==
      KEYWORD) { // reject keywords
    set_parser_return_code(parser, SYNTAX_ERR);
    return false;
  }
  if (scope->count >=
      MAG_MAX_SIZE) { // not enough space for more keys, grow the array
    scope->keys =
        realloc(scope->keys, sizeof(unsigned int) * (scope->count + 1));
  }
  for (int i = 0; i < scope->count; i++) { // reject duplicates
    if (sym_cmp_identifier(sym_table, scope->keys[i], identifier)) {
      set_parser_return_code(parser, REDEFINE_ERR);
      return false;
    }
  }

  // insert into the table and the current level of the scope stack
  unsigned int key = sym_insert(sym_table, identifier);
  if (key == sym_table->table_size + 1) {
    fprintf(stderr, "Symbol table is full\n");
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }

  scope->keys[scope->count++] = key;
  return true;
}
unsigned int find_sym_in_scope(Parser_t *parser, sym_table_t *sym_table,
                               char *identifier) {
  unsigned int key;
  for (int i = parser->scope_stack.top; i >= 0;
       i--) { // start at the top of the stack and search every level for the
              // key until it's found
    Scope_t *scope = stack_access(&parser->scope_stack, i);
    for (int j = 0; j < scope->count; j++) {
      key = scope->keys[j];
      if (sym_cmp_identifier(sym_table, key, identifier)) {
        return key;
      }
    }
  }
  return UINT_MAX;
}
unsigned int get_current_scope_id(Parser_t *parser) {
  Scope_t *scope = stack_peek(&parser->scope_stack);
  if (scope == NULL) {
    return UINT_MAX;
  }
  return scope->id;
}

bool request_token(Token_t *token_addr, Return_Code_t *return_code,
                   Data_buff_t *data_buff, FILE *input_stream) {
  if (data_buff == NULL) {
    *return_code = INTERNAL_ERR;
    return false;
  }

  Token_t token;
  do {
    token = get_token(input_stream, data_buff, NL_OPTIONAL);
  } while (token.type == COMMENT_NEW_LINE_TOKEN ||
           token.type == COMMENT_SPACE_TOKEN); // call get_token, skip comments

  if (token.type == INVALID_TOKEN) {
    fprintf(stderr, "Parser received invalid token\n");
    *return_code = LEX_ERR;
    return false;
  } else if (token.type == MEMORY_ERROR) {
    *return_code = INTERNAL_ERR;
    return false;
  }
  *token_addr = token;
  return true;
}

bool advance_token(Parser_t *parser, Data_buff_t *data_buff,
                   FILE *input_stream) {
  if (parser == NULL || data_buff == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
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
    set_parser_return_code(parser, INTERNAL_ERR);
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
  if (parser->main_counter != 1) {
    parser_destroy(parser);
    set_parser_return_code(parser, UNDEFINED_ERR);
    return false;
  }

  if (parser->current_token.type != EOF_TOKEN) {
    parser_destroy(parser);
    return false;
  }

  gen_program(stdout, parser->program, parser->main_name);

  parser_destroy(parser);

  return true;
}
bool parse_fun_list(Parser_t *parser, Data_buff_t *data_buff,
                    sym_table_t *sym_table, FILE *input_stream) {

  if (parse_fun_def_start(parser, data_buff, sym_table, input_stream)) {
    if (!parse_fun_def(parser, data_buff, sym_table, input_stream)) {
      scope_leave(parser, sym_table);
      return false;
    }
    if (!scope_leave(parser, sym_table)) {
      return false;
    }
    if (!parse_fun_list(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  }
  if (parser->current_token.type != EOF_TOKEN) {
    return false;
  }
  if (parser->sp_functions.size > 0) {
    set_parser_return_code(parser, UNDEFINED_ERR);
    return false;
  }
  return true;
}

bool parse_fun_def(Parser_t *parser, Data_buff_t *data_buff,
                   sym_table_t *sym_table, FILE *input_stream) {
  parser->current_return_type = UNIT; // reset return type
  parser->has_returned = false;
  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return false;
  }
  unsigned int current_string =
      sym_lookup(sym_table, parser->current_token.data.string.data);

  // reject keyword function names
  for (int i = 0; i < KEYWORD_COUNT; i++) {
    if (parser->keyword_ids[i] == current_string) {
      return false;
    }
  }
  // add function name to global scope
  if (!add_sym_to_scope(parser, sym_table,
                        parser->current_token.data.string.data)) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }

  if (!parser->read_main_name && parser->main_counter == 1) {
    parser->read_main_name = true;
    strcpy(parser->main_name, parser->current_token.data.string.data);
  }

  unsigned int key = find_sym_in_scope(parser, sym_table,
                                       parser->current_token.data.string.data);

  if (!scope_enter(parser, false)) {
    return false;
  }

  char fun_name[MAX_FUN_NAME_LENGTH];
  strcpy(fun_name, parser->current_token.data.string.data);
  parser->current_func = ir_func_new(fun_name);
  if (parser->current_func == NULL) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }

  ADVANCE_TOKEN();

  unsigned int arg_count = 0;
  sym_type_t types[MAG_MAX_SIZE];
  if (parser->current_token.type != UNIT_TOKEN) {
    if (parser->current_token.type != OPENING_BRACE_TOKEN) {
      return false;
    }
    ADVANCE_TOKEN();

    if (!parse_fun_params(parser, data_buff, sym_table, input_stream, types,
                          &arg_count)) {
      return false;
    }

    sym_set_arg(sym_table, key, arg_count, types);

    if (parser->current_token.type != CLOSING_BRACE_TOKEN) {
      return false;
    }
  } else {
    sym_set_arg(sym_table, key, 0, NULL);
  }

  ADVANCE_TOKEN();

  if (parser->current_token.type == COLON_TOKEN) {
    ADVANCE_TOKEN();

    if (!parse_type(&parser->current_token, sym_table,
                    &parser->current_return_type, parser->keyword_ids)) {
      return false;
    }
    ADVANCE_TOKEN();
  }
  if (parser->current_token.type != ASSIGMENT_TOKEN) {
    return false;
  }

  ADVANCE_TOKEN();
  sym_set_type_t(sym_table, key, parser->current_return_type);
  if (!parse_block(parser, data_buff, sym_table, input_stream)) {
    return false;
  }

  if (!parser->has_returned) {
    if (parser->current_return_type != UNIT) {
      set_parser_return_code(parser, TYPE_ERR); // chybí return v non-Unit funkci
      return false;
    }
    ir_emit(parser->current_func, I_RETURN, opr_none(), opr_none(), opr_none());
  }

  sym_t *spec_func = find_speculative_function(parser, fun_name);
  if (spec_func != NULL) {
    if (!validate_speculative_match(parser, spec_func, types, arg_count)) {
      set_parser_return_code(parser, UNDEFINED_ERR);
      return false;
    }
    remove_speculative_function(parser, fun_name);
  }

  if (ir_program_add_func(parser->program, parser->current_func)) {
    set_parser_return_code(parser, INTERNAL_ERR);
    return false;
  }
  parser->current_func = NULL;

  return true;
}
bool parse_fun_def_start(Parser_t *parser, Data_buff_t *data_buff,
                         sym_table_t *sym_table, FILE *input_stream) {

  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return false;
  }

  if (parser->current_token.indentation != 0 ||
      !parser->current_token.first_on_line) {
    return false;
  }

  unsigned int main = parser->keyword_ids[MAIN_IDX];
  unsigned int def = parser->keyword_ids[DEF_IDX];
  unsigned int token_id =
      sym_lookup(sym_table, parser->current_token.data.string.data);

  if (token_id == main) {
    parser->main_counter++;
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
                      sym_table_t *sym_table, FILE *input_stream,
                      sym_type_t *types, unsigned int *arg_count) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    if (!parse_current_param(parser, data_buff, sym_table, input_stream, types,
                             arg_count)) {
      return false;
    }
    if (!parse_fun_params_rest(parser, data_buff, sym_table, input_stream,
                               types, arg_count)) {
      return false;
    }
  }
  return true;
}
bool parse_fun_params_rest(Parser_t *parser, Data_buff_t *data_buff,
                           sym_table_t *sym_table, FILE *input_stream,
                           sym_type_t *types, unsigned int *arg_count) {
  ADVANCE_TOKEN();
  if (parser->current_token.type == COMMA_TOKEN) {
    ADVANCE_TOKEN();
    if (!parse_current_param(parser, data_buff, sym_table, input_stream, types,
                             arg_count)) {
      return false;
    }
    if (!parse_fun_params_rest(parser, data_buff, sym_table, input_stream,
                               types, arg_count)) {
      return false;
    }
  }
  return true;
}
bool parse_current_param(Parser_t *parser, Data_buff_t *data_buff,
                         sym_table_t *sym_table, FILE *input_stream,
                         sym_type_t *types, unsigned int *arg_count) {
  if (parser->current_token.type == IDENTIFIER_TOKEN &&
      parser->next_token.type == COLON_TOKEN) {
    unsigned int current_string = find_sym_in_scope(
        parser, sym_table, parser->current_token.data.string.data);
    if (sym_get_type_t(sym_table, current_string) == KEYWORD) {
      return false;
    }
    (*arg_count)++;
    if ((*arg_count) > MAG_MAX_SIZE) { // maximum parameter amount reached
      set_parser_return_code(parser, INTERNAL_ERR);
      return false;
    }
    if (!add_sym_to_scope(parser, sym_table,
                          parser->current_token.data.string.data)) {
      return false;
    }
    unsigned int key = find_sym_in_scope(
        parser, sym_table, parser->current_token.data.string.data);
    if (key == UINT_MAX) {
      set_parser_return_code(parser, INTERNAL_ERR);
      return false;
    }

    if (ir_func_add_param(parser->current_func,
                          parser->current_token.data.string.data)) {
      set_parser_return_code(parser, INTERNAL_ERR);
      return false;
    }

    ADVANCE_TOKEN();
    ADVANCE_TOKEN();
    if (parser->current_token.type ==
        IDENTIFIER_TOKEN) { // parse type and set it in the symbol table
      sym_type_t type;
      if (parse_type(&parser->current_token, sym_table, &type,
                     parser->keyword_ids)) {
        sym_set_type_t(sym_table, key, type);
        types[(*arg_count) - 1] = type;
        sym_set_initilized(sym_table, key, 1);
        sym_set_constant(sym_table, key, 1);
        return true;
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
    *type = FAILED;
    return false;
  }

  return true;
}
bool parse_optional_semicolon(Parser_t *parser, Data_buff_t *data_buff,
                              FILE *input_stream) {
  // is recursive in the grammar but this loop
  // accomplishes the same thing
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
      bool is_constant = false;
      if (current_string == parser->keyword_ids[VAL_IDX]) {
        is_constant = true;
      }

      ADVANCE_TOKEN();
      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (!add_sym_to_scope(parser, sym_table,
                            parser->current_token.data.string.data)) {
        return false;
      }

      unsigned int key = find_sym_in_scope(
          parser, sym_table, parser->current_token.data.string.data);
      if (key == UINT_MAX) {
        set_parser_return_code(parser, INTERNAL_ERR);
        return false;
      }

      char var_name[MAX_FUN_NAME_LENGTH];
      strcpy(var_name, parser->current_token.data.string.data);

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
      Operand result;
      if (!parse_expression(parser, data_buff, sym_table, &second_type, &result,
                            input_stream)) {
        return false;
      }

      if (first_type != second_type && first_type != UNSET) {
        set_parser_return_code(parser, TYPE_ERR);
        return false;
      }

      sym_set_type_t(sym_table, key, second_type);
      sym_set_initilized(sym_table, key, 1);
      if (is_constant) {
        sym_set_constant(sym_table, key, 1);
      } else {
        sym_set_constant(sym_table, key, 0);
      }

      ir_emit(parser->current_func, I_MOVE,
              opr_var(var_name, get_current_scope_id(parser)), result,
              opr_none());

      return true;
    }
  }
  return false;
}
bool parse_id_command_rest(Parser_t *parser, Data_buff_t *data_buff,
                           sym_table_t *sym_table, FILE *input_stream) {
  if (parser->next_token.type == ASSIGMENT_TOKEN) {
    char var_name[MAX_FUN_NAME_LENGTH];
    strcpy(var_name, parser->current_token.data.string.data);
    unsigned int assignment_scope_id;

    unsigned int key = find_sym_in_scope_i(
        parser, sym_table, parser->current_token.data.string.data,
        &assignment_scope_id);
    if (key == UINT_MAX) {
      key = sym_lookup(sym_table, parser->current_token.data.string.data);
      if (key == sym_table->table_size + 1) {
        set_parser_return_code(parser, UNDEFINED_ERR);
        return false;
      }
    }

    if (sym_get_constant(sym_table, key)) {
      set_parser_return_code(parser, CONST_WRITE_ERR);
      return false;
    }

    ADVANCE_TOKEN();
    ADVANCE_TOKEN();

    sym_type_t type;
    Operand result;
    if (!parse_expression(parser, data_buff, sym_table, &type, &result,
                          input_stream)) {
      return false;
    }

    ir_emit(parser->current_func, I_MOVE,
            opr_var(var_name, assignment_scope_id), result, opr_none());

    if (type != sym_get_type_t(sym_table, key)) {
      set_parser_return_code(parser, TYPE_ERR);
      return false;
    }

    return true;
  }
  if (parser->next_token.type == UNIT_TOKEN ||
      parser->next_token.type == OPENING_BRACE_TOKEN) {
    unsigned int key =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (sym_get_arg_count(sym_table, key) < 0 ||
        sym_get_arg_count(sym_table, key) == UINT_MAX) {

      find_or_create_speculative_function(
          parser, sym_table, parser->current_token.data.string.data);
    }

    sym_type_t return_type;
    Operand result;
    if (psa_parse_and_emit_function_call(parser, data_buff, sym_table, &result,
                                         input_stream, &return_type) == -1) {
      return false;
    }

    return handle_implicit_return(parser, data_buff, input_stream, return_type,
                                  result);
  }
  return false;
}
bool parse_optional_by(Parser_t *parser, Data_buff_t *data_buff,
                       sym_table_t *sym_table, Operand *result,
                       FILE *input_stream) {
  if (parser->current_token.type != IDENTIFIER_TOKEN) {
    return true;
  }
  if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
      parser->keyword_ids[BY_IDX]) {
    ADVANCE_TOKEN();
    sym_type_t type;
    if (!parse_expression(parser, data_buff, sym_table, &type, result,
                          input_stream)) {
      return false;
    }
    if (type != INT) {
      set_parser_return_code(parser, TYPE_ERR);
      return false;
    }
  }
  return true;
}
bool parse_range_spec(Parser_t *parser, Data_buff_t *data_buff,
                      sym_table_t *sym_table, Operand *result,
                      Operand *by_result, bool *until_flag,
                      FILE *input_stream) {
  sym_type_t type;
  if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
      parser->keyword_ids[TO_IDX]) {
    ADVANCE_TOKEN();
    if (!parse_expression(parser, data_buff, sym_table, &type, result,
                          input_stream)) {
      return false;
    }

    if (type != INT) {
      set_parser_return_code(parser, TYPE_ERR);
      return false;
    }

    if (!parse_optional_by(parser, data_buff, sym_table, by_result,
                           input_stream)) {
      return false;
    }

    return true;
  } else if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
             parser->keyword_ids[UNTIL_IDX]) {
    ADVANCE_TOKEN();

    if (!parse_expression(parser, data_buff, sym_table, &type, result,
                          input_stream)) {
      return false;
    }

    if (type != INT) {
      set_parser_return_code(parser, TYPE_ERR);
      return false;
    }
    *until_flag = true;

    return true;
  } else {
    return false;
  }
}
bool parse_guards(Parser_t *parser, Data_buff_t *data_buff,
                  sym_table_t *sym_table, int iteration_jump_id,
                  FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) {
    sym_type_t type;
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string == parser->keyword_ids[DO_IDX]) {
      return true;
    }
    if (current_string != parser->keyword_ids[IF_IDX]) {
      return false;
    }
    ADVANCE_TOKEN();
    Operand result;
    if (!parse_expression(parser, data_buff, sym_table, &type, &result,
                          input_stream)) {
      return false;
    }
    if (type != BOOL) {
      set_parser_return_code(parser, TYPE_ERR);
      return false;
    }

    ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(iteration_jump_id),
            result, opr_none());

    if (!parse_guards(parser, data_buff, sym_table, iteration_jump_id,
                      input_stream)) {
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
      sym_type_t type;
      Operand result;

      int while_label = ir_label_new();
      int while_false_label = ir_label_new();

      // jump here if the while condition is still valid
      ir_emit(parser->current_func, I_LABEL, opr_label(while_label), opr_none(),
              opr_none());

      if (!parse_expression(parser, data_buff, sym_table, &type, &result,
                            input_stream)) {
        return false;
      }
      if (type != BOOL) {
        set_parser_return_code(parser, TYPE_ERR);
        return false;
      }

      ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(while_false_label),
              result, opr_none());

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

      ir_emit(parser->current_func, I_JUMP, opr_label(while_label), opr_none(),
              opr_none());

      // jump here when the while condition stops being valid
      ir_emit(parser->current_func, I_LABEL, opr_label(while_false_label),
              opr_none(), opr_none());

      return true;
    }

    if (current_string == parser->keyword_ids[FOR_IDX]) { // for
      ADVANCE_TOKEN();
      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }

      int for_check_label = ir_label_new();
      int for_iteration_label = ir_label_new();
      int for_end_label = ir_label_new();
      int for_end_value = ir_temp_new();
      char var_name[MAX_FUN_NAME_LENGTH];
      strcpy(var_name, parser->current_token.data.string.data);

      if (!scope_enter(parser, false)) {
        return false;
      }

      if (!add_sym_to_scope(parser, sym_table,
                            parser->current_token.data.string.data)) {
        scope_leave(parser, sym_table);
        return false;
      }
      unsigned int key = find_sym_in_scope(
          parser, sym_table, parser->current_token.data.string.data);
      if (key == UINT_MAX) {
        set_parser_return_code(parser, INTERNAL_ERR);
        scope_leave(parser, sym_table);
        return false;
      }
      sym_set_constant(sym_table, key, 1);

      ADVANCE_TOKEN();
      if (parser->current_token.type != LESS_THAN_TOKEN) {
        scope_leave(parser, sym_table);
        return false;
      }
      ADVANCE_TOKEN();
      if (parser->current_token.type != MINUS_TOKEN) {
        scope_leave(parser, sym_table);
        return false;
      }
      ADVANCE_TOKEN();

      if (!is_token_expression_compatible(parser)) {
        scope_leave(parser, sym_table);
        return false;
      }

      sym_type_t type;
      Operand result;
      if (!parse_expression(parser, data_buff, sym_table, &type, &result,
                            input_stream)) {
        scope_leave(parser, sym_table);
        return false;
      }
      if (type != INT) {
        set_parser_return_code(parser, TYPE_ERR);
        scope_leave(parser, sym_table);
        return false;
      }

      sym_set_type_t(sym_table, key, type);
      sym_set_initilized(sym_table, key, 1);

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        scope_leave(parser, sym_table);
        return false;
      }
      Operand range_spec_result;
      // if the loop doesn't have by it will be set to 1
      Operand by_result = opr_int(1);
      bool until_flag = false;
      if (!parse_range_spec(parser, data_buff, sym_table, &range_spec_result,
                            &by_result, &until_flag, input_stream)) {
        scope_leave(parser, sym_table);
        return false;
      }

      unsigned int scope_id = get_current_scope_id(parser);
      ir_emit(parser->current_func, I_MOVE, opr_var(var_name, scope_id), result,
              opr_none());
      ir_emit(parser->current_func, I_MOVE, opr_temp(for_end_value),
              range_spec_result, opr_none());
      ir_emit(parser->current_func, I_LABEL, opr_label(for_check_label),
              opr_none(), opr_none());

      int temp_condition = ir_temp_new();
      if (until_flag) {
        ir_emit(parser->current_func, I_LT, opr_temp(temp_condition),
                opr_var(var_name, scope_id), opr_temp(for_end_value));
      } else {
        ir_emit(parser->current_func, I_LE, opr_temp(temp_condition),
                opr_var(var_name, scope_id), opr_temp(for_end_value));
      }
      ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(for_end_label),
              opr_temp(temp_condition), opr_none());

      if (parser->current_token.type == IDENTIFIER_TOKEN) {
        if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
            parser->keyword_ids[IF_IDX]) {
          if (!parse_guards(parser, data_buff, sym_table, for_iteration_label,
                            input_stream)) {
            scope_leave(parser, sym_table);
            return false;
          }
        }
      }

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        scope_leave(parser, sym_table);
        return false;
      }
      if (sym_lookup(sym_table, parser->current_token.data.string.data) !=
          parser->keyword_ids[DO_IDX]) {
        scope_leave(parser, sym_table);
        return false;
      }

      ADVANCE_TOKEN();
      if (!parse_block(parser, data_buff, sym_table, input_stream)) {
        scope_leave(parser, sym_table);
        return false;
      }

      ir_emit(parser->current_func, I_LABEL, opr_label(for_iteration_label),
              opr_none(), opr_none());
      ir_emit(parser->current_func, I_ADD, opr_var(var_name, scope_id),
              opr_var(var_name, scope_id), by_result);
      ir_emit(parser->current_func, I_JUMP, opr_label(for_check_label),
              opr_none(), opr_none());

      ir_emit(parser->current_func, I_LABEL, opr_label(for_end_label),
              opr_none(), opr_none());

      if (!scope_leave(parser, sym_table)) {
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
    Scope_t *scope = stack_peek(&parser->scope_stack);
    if (parser->current_token.first_on_line) {
      if (parser->current_token.indentation != scope->indentation) {
        return false;
      }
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
    sym_type_t type;
    unsigned int current_string =
        sym_lookup(sym_table, parser->current_token.data.string.data);
    if (current_string != parser->keyword_ids[IF_IDX]) {
      return false;
    }

    ADVANCE_TOKEN();
    Operand result;
    if (!parse_expression(parser, data_buff, sym_table, &type, &result,
                          input_stream)) {
      return false;
    }

    if (type != BOOL) {
      set_parser_return_code(parser, TYPE_ERR);
      return false;
    }

    int if_false_label = ir_label_new();
    int if_end_label = ir_label_new();
    ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(if_false_label),
            result, opr_none());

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

    ir_emit(parser->current_func, I_JUMP, opr_label(if_end_label), opr_none(),
            opr_none());
    ir_emit(parser->current_func, I_LABEL, opr_label(if_false_label),
            opr_none(), opr_none());

    if (!parse_optional_else(parser, data_buff, sym_table, input_stream)) {
      return false;
    }

    ir_emit(parser->current_func, I_LABEL, opr_label(if_end_label), opr_none(),
            opr_none());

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
                      sym_table_t *sym_table, sym_type_t *type, Operand *result,
                      FILE *input_stream) {
  if (parser->current_token.type == IDENTIFIER_TOKEN) { // ternary if expression

    if (sym_lookup(sym_table, parser->current_token.data.string.data) ==
        parser->keyword_ids[IF_IDX]) {
      sym_type_t if_type, then_type, else_type;

      ADVANCE_TOKEN();
      Operand if_result;
      if (psa(parser, data_buff, sym_table, &if_type, &if_result,
              input_stream) == -1) {
        return false;
      }
      if (if_type != BOOL) {
        set_parser_return_code(parser, TYPE_ERR);
        return false;
      }

      int if_false_label = ir_label_new();
      int if_end_label = ir_label_new();
      int temp = ir_temp_new();
      ir_emit(parser->current_func, I_JUMPIFFALSE, opr_label(if_false_label),
              if_result, opr_none());

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (sym_lookup(sym_table, parser->current_token.data.string.data) !=
          parser->keyword_ids[THEN_IDX]) {
        return false;
      }

      ADVANCE_TOKEN();
      Operand then_result;
      if (psa(parser, data_buff, sym_table, &then_type, &then_result,
              input_stream) == -1) {
        return false;
      }

      if (parser->current_token.type != IDENTIFIER_TOKEN) {
        return false;
      }
      if (sym_lookup(sym_table, parser->current_token.data.string.data) !=
          parser->keyword_ids[ELSE_IDX]) {
        return false;
      }

      ir_emit(parser->current_func, I_MOVE, opr_temp(temp), then_result,
              opr_none());

      ir_emit(parser->current_func, I_JUMP, opr_label(if_end_label), opr_none(),
              opr_none());
      ir_emit(parser->current_func, I_LABEL, opr_label(if_false_label),
              opr_none(), opr_none());

      ADVANCE_TOKEN();
      Operand else_result;
      if (psa(parser, data_buff, sym_table, &else_type, &else_result,
              input_stream) == -1) {
        return false;
      }
      if (then_type != else_type) {
        set_parser_return_code(parser, TYPE_ERR);
        return false;
      }
      if (type != NULL) {
        *type = then_type;
      }

      ir_emit(parser->current_func, I_MOVE, opr_temp(temp), else_result,
              opr_none());
      ir_emit(parser->current_func, I_LABEL, opr_label(if_end_label),
              opr_none(), opr_none());

      *result = opr_temp(temp);

      return true;
    }
  }
  if (psa(parser, data_buff, sym_table, type, result, input_stream) ==
      -1) { // normal expression
    return false;
  }
  return true;
}
bool parse_commands_rest(Parser_t *parser, Data_buff_t *data_buff,
                         sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type == SEMICOLON_TOKEN ||
      parser->current_token.first_on_line) {
    if (!parse_optional_semicolon(parser, data_buff, input_stream)) {
      return false;
    }

    Scope_t *scope = stack_peek(&parser->scope_stack);
    if (parser->current_token.first_on_line) {
      if ((parser->current_token.indentation < scope->indentation) ||
          !scope->is_indented) {
        return true; // end of block
      } else if (parser->current_token.indentation > scope->indentation) {
        return false;
      }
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
      if (parser->current_return_type == UNIT) {
        if (parser->current_token.type == UNIT_TOKEN) {
          ADVANCE_TOKEN();
        } else if (!(parser->current_token.first_on_line ||
                     parser->current_token.type == SEMICOLON_TOKEN ||
                     parser->current_token.type == EOF_TOKEN)) {
          set_parser_return_code(
              parser, TYPE_ERR); // function's return type is unit, but it
                                 // returns something other than unit
          return false;
        }
        parser->has_returned = true;

        ir_emit(parser->current_func, I_RETURN, opr_none(), opr_none(),
                opr_none());
        return true;
      } else {
        if (!is_token_expression_compatible(parser) ||
            parser->current_token.type == UNIT_TOKEN) {
          set_parser_return_code(parser,
                                 TYPE_ERR); // return type isn't unit yet it
                                            // returns unit or a non-expression
          return false;
        }
      }

      if (is_token_expression_compatible(parser)) {
        sym_type_t type;
        Operand result;
        if (!parse_expression(parser, data_buff, sym_table, &type, &result,
                              input_stream)) {
          return false;
        }
        if (type != parser->current_return_type) {
          set_parser_return_code(parser, TYPE_ERR);
          return false;
        }

        parser->has_returned = true;
        ir_emit(parser->current_func, I_RETURN, opr_none(), result, opr_none());
        return true;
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
  if (is_token_expression_compatible(parser)) {
    sym_type_t type;
    Operand result;
    if (!parse_expression(parser, data_buff, sym_table, &type, &result,
                          input_stream)) {
      return false;
    }
    return handle_implicit_return(parser, data_buff, input_stream, type,
                                  result);
  }
  return false;
}
bool parse_commands(Parser_t *parser, Data_buff_t *data_buff,
                    sym_table_t *sym_table, FILE *input_stream) {
  if (parser->current_token.type != UNIT_TOKEN) {
    if (!parse_current_command(parser, data_buff, sym_table, input_stream)) {
      return false;
    }
  } else {
    ADVANCE_TOKEN();
  }
  if (!parse_commands_rest(parser, data_buff, sym_table, input_stream)) {
    return false;
  }

  return true;
}
bool parse_block(Parser_t *parser, Data_buff_t *data_buff,
                 sym_table_t *sym_table, FILE *input_stream) {

  if (!scope_enter(parser, true)) {
    return false;
  }

  if (!parse_commands(parser, data_buff, sym_table, input_stream)) {
    scope_leave(parser, sym_table);
    return false;
  }

  if (!scope_leave(parser, sym_table)) {
    return false;
  }

  return true;
}

bool validate_speculative_match(Parser_t *parser, sym_t *spec_func,
                                sym_type_t *real_types,
                                unsigned int real_count) {
  if (spec_func->arg_count != real_count) {
    set_parser_return_code(parser, FUN_ARG_ERR);
    return false;
  }

  for (unsigned int i = 0; i < real_count; i++) {
    if (spec_func->arg_type[i] != ANY && real_types[i] != ANY &&
        spec_func->arg_type[i] != real_types[i]) {
      set_parser_return_code(parser, FUN_ARG_ERR);
      return false;
    }
  }
  return true;
}

void remove_speculative_function(Parser_t *parser, const char *identifier) {
  linked_list_t *list = &parser->sp_functions;
  linked_list_set_head_active(list);

  for (int i = 0; i < list->size; i++) {
    sym_t *tmp = linked_list_get_data(list);
    if (tmp && tmp->identifier && strcmp(tmp->identifier, identifier) == 0) {

      free(tmp->identifier);
      free(tmp->arg_type);
      free(tmp);

      linked_list_delete_active(list, 0);
      break;
    }
    linked_list_next(list);
  }
}

sym_t *find_speculative_function(Parser_t *parser, const char *identifier) {
  linked_list_t *list = &parser->sp_functions;
  linked_list_set_head_active(list);

  for (int i = 0; i < list->size; i++) {
    sym_t *tmp = linked_list_get_data(list);
    if (tmp && tmp->identifier && strcmp(tmp->identifier, identifier) == 0) {
      return tmp;
    }
    linked_list_next(list);
  }

  return NULL;
}

bool handle_implicit_return(Parser_t *parser, Data_buff_t *data_buff,
                            FILE *input_stream, sym_type_t expr_type,
                            Operand result) {
  if (!parse_optional_semicolon(parser, data_buff, input_stream)) {
    return false;
  }

  Scope_t *scope = stack_peek(&parser->scope_stack);
  // last symbol in function
  bool is_last_in_func =
      (parser->scope_stack.top == 2) &&
      (parser->current_token.type == EOF_TOKEN ||
       (parser->current_token.first_on_line &&
        (!scope->is_indented ||
         parser->current_token.indentation < scope->indentation)));

  if (is_last_in_func && !parser->has_returned) {
    if (parser->current_return_type != UNIT) {
      if (expr_type != parser->current_return_type) {
        set_parser_return_code(parser, TYPE_ERR);
        return false;
      }
      ir_emit(parser->current_func, I_RETURN, opr_none(), result, opr_none());
      parser->has_returned = true;
    }
  }
  return true;
}
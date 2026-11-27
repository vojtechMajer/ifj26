/**
 * @file scanner.c
 * @author Vojtěch Majer
 * @brief scanner
 *
 */

#include "scanner.h"
#include "fsm.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Token_t get_token(FILE *in, Data_buff_t *data_buff, NL_Options_t new_line_opt) {
  static unsigned indentation = 0;
  static bool previous_new_line = true;

  State_t curr_state = STATE_START;
  char read_symbol;
  bool new_line_read =
      false; // stores whether newline has been read for multiline comments

  // skip white spaces between tokens
  while ((read_symbol = getc(in)) != EOF && isspace(read_symbol)) {
    if (read_symbol == '\n') {
      indentation = 0;
      previous_new_line = true;
      if (new_line_opt == NL_FORBIDDEN)
        return (Token_t){.type = INVALID_TOKEN};
    }
    if (read_symbol == ' ' && previous_new_line == true) {
      indentation++;
    }
  }

  if (read_symbol == EOF)
    return (Token_t){.type = EOF_TOKEN, .first_on_line = true};
  if (NL_REQUIRED == true)
    return (Token_t){.type = INVALID_TOKEN};

  bool first_on_line = previous_new_line;
  previous_new_line = false;

  ungetc(read_symbol, in); // return read non space character to stdin

  int num_comment_nesting = 0;
  while ((read_symbol = getc(in)) != EOF) {
    State_t next_state =
        fsm_step(curr_state, read_symbol, &num_comment_nesting);

    if (read_symbol == '\n')
      new_line_read = true;

    // waiting for escape sequence
    if (curr_state == STATE_LINE_STRING_1) {
      if (next_state != STATE_ERROR) {
        char escape;
        switch (read_symbol) {
        case 'n':
          escape = '\n';
          break;
        case 't':
          escape = '\t';
          break;
        case 'r':
          escape = '\r';
          break;
        case '\\':
          escape = '\\';
          break;
        case '"':
          escape = '"';
          break;
        default:
          escape = read_symbol;
          break;
        }
        if (data_buff_add_char(data_buff, escape) == -1)
          return (Token_t){MEMORY_ERROR};
      }
    } else if (next_state != STATE_LINE_STRING_1) {
      if (data_buff_should_add(curr_state, read_symbol)) {
        if (data_buff_add_char(data_buff, read_symbol) == -1)
          return (Token_t){MEMORY_ERROR};
      }
    }

    if (next_state == STATE_ERROR) {
      ungetc(read_symbol, in);

      // won't store / and escape char after it
      if (curr_state != STATE_LINE_STRING_1 &&
          next_state != STATE_LINE_STRING_1 &&
          data_buff_should_add(curr_state, read_symbol))
        data_buff->size--; // unget symbol from data_buff

      Token_t token = token_create(curr_state, data_buff, new_line_read,
                                   indentation, first_on_line);
      data_buff->size = 0; // reset current lenght to zero, for future use

      if (token.type == COMMENT_NEW_LINE_TOKEN &&
          new_line_opt == NL_FORBIDDEN) {
        return (Token_t){.type = INVALID_TOKEN};
      } else if ((token.type == COMMENT_NEW_LINE_TOKEN &&
                  new_line_opt == NL_REQUIRED) ||
                 (token.type == COMMENT_NEW_LINE_TOKEN &&
                  new_line_opt == NL_OPTIONAL)) {
        Token_t token;
        indentation = 0;
        previous_new_line = true;
        if ((token = get_token(in, data_buff, new_line_opt)).type ==
            INVALID_TOKEN)
          return (Token_t){.type = INVALID_TOKEN};
        else
          return token;
      }

      if (is_state_final(curr_state))
        return token;
      else
        return (Token_t){.type = INVALID_TOKEN};
    }
    curr_state = next_state;
  }

  if (is_state_final(curr_state)) {
    Token_t token = token_create(curr_state, data_buff, new_line_read,
                                 indentation, first_on_line);
    return token;
  } else
    return (Token_t){.type = INVALID_TOKEN};
}

Data_buff_t data_buff_init(int capacity) {
  Data_buff_t data_buff;
  data_buff.capacity = capacity;
  data_buff.size = 0;
  data_buff.data = malloc(sizeof(char) * capacity);
  return data_buff;
}

void data_buff_free(Data_buff_t *data_buff) {
  if (data_buff->data != NULL)
    free(data_buff->data);
}

int data_buff_add_char(Data_buff_t *data_buff, char ch) {
  if (data_buff->size == data_buff->capacity) {

    void *temp =
        realloc(data_buff->data, data_buff->capacity * INFLATE_MULTIPLIER);
    if (temp == NULL) {
      return -1;
    }

    data_buff->data = temp;
    data_buff->capacity = data_buff->capacity * INFLATE_MULTIPLIER;
  }

  data_buff->data[data_buff->size] = ch;
  data_buff->size++;
  return 0;
}

bool data_buff_should_add(State_t curr_state, char read_symbol) {
  return (!((curr_state != STATE_IDENTIFIER_F && read_symbol == '_') ||
            read_symbol == '"' ||
            (curr_state >= STATE_BLOCK_COMMENT_0 &&
             curr_state <= STATE_LINE_COMMENT_F)));
}

Token_t token_create(State_t state, Data_buff_t *data_buff, bool read_new_line,
                     unsigned int indentation, bool first_on_line) {
  Token_t token;
  token.type = state;
  token.indentation = indentation;
  token.first_on_line = first_on_line;

  switch (state) {
  case STATE_LINE_STRING_F:
  case STATE_MULTI_LINE_STRING_F: {
    token.type = STRING_TOKEN;
    token.data.string.data =
        (char *)malloc(data_buff->size + 1); // add space for \n
    token.data.string.data[data_buff->size] = '\0';
    memcpy(token.data.string.data, data_buff->data, data_buff->size);
    token.data.string.len = data_buff->size;
    return token;
  }

  case STATE_IDENTIFIER_F: {
    token.type = IDENTIFIER_TOKEN;
    token.data.string.data =
        (char *)malloc(data_buff->size + 1); // add space for \n
    memcpy(token.data.string.data, data_buff->data, data_buff->size);
    token.data.string.data[data_buff->size] = '\0';
    token.data.string.len = data_buff->size;
    return token;
  }

  case STATE_INTEGER_F: {
    token.type = INTEGER_TOKEN;
    token.data.integer = atoi(data_buff->data);
    return token;
  }

  case STATE_DOUBLE_SUFFIX_F:
  case STATE_DOUBLE_EXPONENT_F:
  case STATE_DOUBLE_F: {
    token.type = DOUBLE_TOKEN;
    token.data.real = atof(data_buff->data);
    return token;
  }

  case STATE_LINE_COMMENT_0_F:
  case STATE_LINE_COMMENT_F:
    token.type = COMMENT_NEW_LINE_TOKEN;
    token.data.integer = -1;
    return token;

  case STATE_BLOCK_COMMENT_F: {
    if (read_new_line)
      token.type = COMMENT_NEW_LINE_TOKEN;
    else
      token.type = COMMENT_SPACE_TOKEN;
    token.data.integer = -1;
    return token;
  }

  default: /*Tokens without value*/
    return (Token_t){.type = state,
                     .data = {.integer = -1},
                     .indentation = indentation,
                     .first_on_line = first_on_line};
  }
  return (Token_t){.type = -1};
}

void token_free(Token_t token) {
  if (token.type != IDENTIFIER_TOKEN && token.type != STRING_TOKEN)
    return;
  if (token.data.string.data != NULL)
    free(token.data.string.data);
  token.data.string.data = NULL;
  token.type = -1;
}

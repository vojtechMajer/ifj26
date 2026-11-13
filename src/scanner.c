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

/**Doplnit funkce na čtení import */


Token_t get_token(FILE *in, Data_buff_t *data_buff) {
  State_t curr_state = STATE_START;
  char read_symbol;
  bool new_line_read =
      false; // stores whether newline has been read for multiline comments

  // skip white spaces between tokens
  while ((read_symbol = getc(in)) != EOF && isspace(read_symbol)) {
  }

  ungetc(read_symbol, in); // return read non space character to stdin

  while ((read_symbol = getc(in)) != EOF) {
    State_t next_state = fsm_step(curr_state, read_symbol);

    if (read_symbol == '\n')
      new_line_read = true;
  /**Vysvětlení */
    if (!((curr_state != STATE_IDENTIFIER_F && read_symbol == '_') ||
          read_symbol == '"'/* spravit " \" \" " */ ||
          (curr_state >= STATE_BLOCK_COMMENT_0 &&
           curr_state <= STATE_LINE_COMMENT_F))) {
      if (data_buff_add_char(data_buff, read_symbol) == -1)
        return (Token_t){MEMORY_ERROR};
    }

    if (next_state == STATE_ERROR) {
      ungetc(read_symbol, in);

      if (!((curr_state != STATE_IDENTIFIER_F && read_symbol == '_') ||
            read_symbol == '"' /* spravit " \" \" " */||
            (curr_state >= STATE_BLOCK_COMMENT_0 &&
             curr_state <= STATE_LINE_COMMENT_F)))
        data_buff->size--; // unget symbol from data_buff

      Token_t token = token_create(curr_state, data_buff, new_line_read);
      data_buff->size = 0; // reset current lenght to zero, for future use

      if (is_state_final(curr_state))
        return token;
      else
        return (Token_t){.type = INVALID_TOKEN};
    }
    curr_state = next_state;
  }

  if (is_state_final(curr_state)) {
    Token_t token = token_create(curr_state, data_buff, new_line_read);
    return token;
  } else
    return (Token_t){.type = INVALID_TOKEN};

  free(data_buff);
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

Token_t token_create(State_t state, Data_buff_t *data_buff, bool read_new_line) {
  Token_t token;
  token.type = state;

  switch (state) {
  case STATE_LINE_STRING_F:
  case STATE_MULTI_LINE_STRING_F: {
    token.type = STRING;
    token.data.string.data =
        (char *)malloc(data_buff->size + 1); // add space for \n
    token.data.string.data[data_buff->size] = '\0';
    memcpy(token.data.string.data, data_buff->data, data_buff->size);
    token.data.string.len = data_buff->size;
    return token;
  }

  case STATE_IDENTIFIER_F: {
    token.type = IDENTIFIER;
    token.data.string.data =
        (char *)malloc(data_buff->size + 1); // add space for \n
    memcpy(token.data.string.data, data_buff->data, data_buff->size);
    token.data.string.data[data_buff->size] = '\0';
    token.data.string.len = data_buff->size;
    return token;
  }

  case STATE_INTEGER_F: {
    token.type = INTEGER;
    token.data.integer = atoi(data_buff->data);
    return token;
  }

  case STATE_DOUBLE_SUFFIX_F:
  case STATE_DOUBLE_F: {
    token.type = DOUBLE;
    token.data.real = atof(data_buff->data);
    return token;
  }

  case STATE_LINE_COMMENT_0_F:
  case STATE_LINE_COMMENT_F:
    token.type = NEW_LINE_TOKEN;
    token.data.integer = -1;
    return token;

  case STATE_BLOCK_COMMENT_F: {
    if (read_new_line)
      token.type = NEW_LINE_TOKEN;
    else
      token.type = SPACE_TOKEN;
    token.data.integer = -1;
    return token;
  }

  default: /*Tokens without value*/
    return (Token_t){.type = state, .data = {.integer = -1}};
  }
  return (Token_t){.type = -1};
}

void token_free(Token_t token) {
  if (token.data.string.data != NULL)
    free(token.data.string.data);
}

int data_buff_add_char(Data_buff_t *data_buff, char ch) {
  if (data_buff->size == data_buff->capacity) {
    data_buff->data =
        realloc(data_buff->data, data_buff->capacity * INFLATE_MULTIPLIER);
    if (data_buff->data == NULL)
      return -1;
  }

  data_buff->data[data_buff->size] = ch;
  data_buff->size++;
  return 0;
}

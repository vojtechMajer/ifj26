/**
 * 
 */

#include "fsm.h"
#include "scanner.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATA_BUFF_BASE_SIZE 8
#define INFLATE_MULTIPLIER 2

Token_t proccess_data_buff(State state, char *data_buff, int len)
{
  Token_t token;
  token.type = state;

  switch (state) {
  case STATE_LINE_STRING_F:
  case STATE_MULTI_LINE_STRING_F: {
    token.type = STRING;
    token.data.string.data = (char *)malloc(len + 1); // add space for \n
    token.data.string.data[len] = '\0';
    memcpy(token.data.string.data, data_buff, len);
    token.data.string.len = len;
    return token;
  } 
  
  case STATE_IDENTIFIER_F: token.type = IDENTIFIER;
  {
    token.type = IDENTIFIER;
    token.data.string.data = (char *)malloc(len + 1); // add space for \n
    memcpy(token.data.string.data, data_buff, len);
    token.data.string.data[len] = '\0';
    token.data.string.len = len;
    return token;
  }

  case STATE_INTEGER_F:{
    token.type = INTEGER;
    token.data.integer = atoi(data_buff);
    return token;
  }

  case STATE_DOUBLE_SUFFIX_F:
  case STATE_DOUBLE_F:{
    token.type = DOUBLE;
    token.data.real = atof(data_buff);
    return token;
  }

  case STATE_LINE_COMMENT_F:
  case STATE_BLOCK_COMMENT_F:{
    token.type = COMMENT;
    token.data.integer = -1;
    return token;
  }

  default: /*Tokens without value*/
    return (Token_t){.type=state, .data={.integer=-1}};
  }
  return (Token_t){.type=-1};
}

Token_t get_token(FILE *in) {
  State curr_state = STATE_START;
  char read_symbol;

  unsigned short data_buff_curr_len = 0;
  unsigned short capacity = DATA_BUFF_BASE_SIZE;
  char *data_buff = NULL;

  data_buff = (char *)malloc(sizeof(char) * capacity);

  // skip white spaces between tokens
  while ((read_symbol = getc(in)) != EOF && isspace(read_symbol)) {
  }

  ungetc(read_symbol, in); // return read non space character to stdin

  while ((read_symbol = getc(in)) != EOF) {
    State next_state = fsm_step(curr_state, read_symbol);

    // If data_buff reaches its capacity double it
    if (data_buff_curr_len == capacity) {
      data_buff = realloc(data_buff, capacity * INFLATE_MULTIPLIER);
      if (data_buff == NULL)
        return (Token_t){MEMORY_ERROR};
    }

    if(!((curr_state != STATE_IDENTIFIER_F && read_symbol == '_') || read_symbol == '"'))
    {
      data_buff[data_buff_curr_len] = read_symbol;
      data_buff_curr_len++;
    }

    if (next_state == STATE_ERROR) {
      if (is_state_final(curr_state)) {
        ungetc(read_symbol, in);
        if(!((curr_state != STATE_IDENTIFIER_F && read_symbol == '_') || read_symbol == '"'))
          data_buff_curr_len--; // unget symbol from data_buff

        Token_t token = proccess_data_buff(curr_state, data_buff, data_buff_curr_len);
        data_buff_curr_len = 0; // reset current lenght to zero, for future use
        return token;
      } else {
        // in future return correct error
        return (Token_t){.type=INVALID_TOKEN};
      }
    }
    curr_state = next_state;
  }

  if (is_state_final(curr_state))
  {
    Token_t token = proccess_data_buff(curr_state, data_buff, data_buff_curr_len);
    return token;

  } else 
    return (Token_t){.type=INVALID_TOKEN};
  
  free(data_buff);
}
#ifndef __SCANNER_H__
#define __SCANNER_H__

#include "fsm.h"
#include <stdio.h>

typedef enum Token_Type_t {
  MEMORY_ERROR,
  INVALID_TOKEN,
  STRING,
  DOUBLE,
  COMMENT,
  INTEGER           = STATE_INTEGER_F,
  IDENTIFIER        = STATE_IDENTIFIER_F,
  UNIT              = STATE_UNIT_F,
  ASSIGMENT         = STATE_ASSIGMENT_F,
  LESS_THAN         = STATE_LESS_THAN_F,
  MORE_THAN         = STATE_MORE_THAN_F,
  EQUALS            = STATE_EQUALS_F,
  LESS_THAN_EQUALS  = STATE_LESS_THAN_EQUALS_F,
  MORE_THAN_EQUALS  = STATE_MORE_THAN_EQUALS_F,
  NOT_EQUALS        = STATE_NOT_EQUALS_F,
  PLUS              = STATE_PLUS_F,
  MINUS             = STATE_MINUS_F,
  MULTIPLICATION    = STATE_MULTIPLICATION_F,
  DIVISION          = STATE_DIVISION_F
} Token_Type_t;

typedef struct String {
  char *data;
  int len;
} String;

typedef union Token_Data_t {
  int integer;
  double real;
  String string;
} Token_Data_t;

typedef struct Token_t {
  Token_Type_t type;
  Token_Data_t data;
} Token_t;


/**
 * @brief Reads token from specified stream
 * skips all white spaces in between tokens
 * 
 * every read character(-{_,"}) is stored to **data buff**, which is inflatable array
 * for each read char there is step in the lexical automat determining next step
 * input tokens resulting in final states are then proccesssed along with data buff to create final token
 * e.g. "My string" -> results to (STATE_STRING_F, My string); 
 * 
 * @param in specified input stream
 * @return valid token or token with type=INVALID_TOKEN,MEMORY_ERROR
 */

Token_t get_token(FILE* in);

/**
 * @brief creates Token
 * if error occurs 
 * 
 * @param state final state corespondating to read lexical unit
 * @param data_buff contents of lexical unit
 * @param len lenght of data_buff
 * @return valid token or token with type=INVALID_TOKEN
 */
Token_t proccess_data_buff(State state, char *data_buff, int len);


#endif // __SCANNER_H__
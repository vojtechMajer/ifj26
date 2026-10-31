#ifndef __SCANNER_H__
#define __SCANNER_H__

#include <stdio.h>
#include "fsm.h"
#include <stdbool.h>

#define INFLATE_MULTIPLIER 2

typedef enum Token_Type_t {
  MEMORY_ERROR,
  INVALID_TOKEN,
  NEW_LINE_TOKEN,
  SPACE_TOKEN,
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

typedef struct String_t {
  char *data;
  int len;
} String_t;

typedef union Token_Data_t {
  int integer;
  double real;
  String_t string;
} Token_Data_t;

typedef struct Token_t {
  Token_Type_t type;
  Token_Data_t data;
} Token_t;

typedef struct data_buff
{
  char* data;
  int capacity;
  int size;
}Data_buff_t;

/**
 * @brief Initializes dynamic array which grows in powers of INFLATE_MULTIPLIER and starts from capacity
 * 
 * @param capacity 
 * @return Data_buff_t data structure
 */
Data_buff_t data_buff_init(int capacity);

/**
 * @brief adds character to databuff 
 * if theres no more space available grow by INFLATE_MULTIPLIER or return error -1
 * 
 * @param data_buff 
 * @param ch character to add 
 * @return int 0 - succesfully aded char -1 failed allocation
 */
int data_buff_add_char(Data_buff_t* data_buff, char ch);
/**
 * @brief clears data_buffs allocated string (for identifiers and string literals)
 * 
 * @param data_buff 
 */
void data_buff_free(Data_buff_t* data_buff);

/**
 * @brief Returns next token, skips white spaces in between the tokens
 * characters are read from input stream and run through final state machine made to evaluate final token.
 * data buff stores all essential characters to store final values for tokens e.g. "asd" -> asd is read and stored as string in string token 
 * 
 * @param in input stream
 * @param data_buff initialized data_buff (data_buff_init)  
 * @return Token_t resulting token 
 */
Token_t get_token(FILE *in, Data_buff_t* data_buff);

/**
 * @brief Combines state and data to create final token
 * 
 * @param state where fsm ended
 * @param data_buff 
 * @param read_new_line bool check for determining wheter multi line string results to TOKEN_SPACE or TOKEN_NEW_LINE
 * @return Token_t final token
 */
Token_t token_create(State_t state, Data_buff_t* data_buff, bool read_new_line);

/**
 * @brief frees token allocated string data if toekn was already empty does nothing
 * 
 * @param token 
 */
void token_free(Token_t token);

#endif // __SCANNER_H__
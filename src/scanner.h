#ifndef __SCANNER_H__
#define __SCANNER_H__

#include <stdio.h>
#include "fsm.h"
#include <stdbool.h>

#define INFLATE_MULTIPLIER 2

typedef enum Token_Type_t {
  MEMORY_ERROR,
  INVALID_TOKEN,
  COMMENT_NEW_LINE_TOKEN,
  COMMENT_SPACE_TOKEN,
  STRING_TOKEN,
  DOUBLE_TOKEN,
  INTEGER_TOKEN           = STATE_INTEGER_F,
  IDENTIFIER_TOKEN        = STATE_IDENTIFIER_F,
  UNIT_TOKEN              = STATE_UNIT_F,
  ASSIGMENT_TOKEN         = STATE_ASSIGMENT_F,
  LESS_THAN_TOKEN         = STATE_LESS_THAN_F,
  MORE_THAN_TOKEN         = STATE_MORE_THAN_F,
  EQUALS_TOKEN            = STATE_EQUALS_F,
  LESS_THAN_EQUALS_TOKEN  = STATE_LESS_THAN_EQUALS_F,
  MORE_THAN_EQUALS_TOKEN  = STATE_MORE_THAN_EQUALS_F,
  NOT_EQUALS_TOKEN        = STATE_NOT_EQUALS_F,
  PLUS_TOKEN              = STATE_PLUS_F,
  MINUS_TOKEN             = STATE_MINUS_F,
  MULTIPLICATION_TOKEN    = STATE_MULTIPLICATION_F,
  DIVISION_TOKEN          = STATE_DIVISION_F,
  COLON_TOKEN             = STATE_COLON_F,
  CLOSING_BRACE_TOKEN     = STATE_CLOSING_BRACE_F,
  OPENING_BRACE_TOKEN     = STATE_UNIT_UNFINISHED_F, // (
  COMMA_TOKEN             = STATE_COMMA_F,
  SEMICOLON_TOKEN         = STATE_SEMICOLON_F,
  DOT_TOKEN               = STATE_DOUBLE_MISSING_DECIMAL_PART_DOT_F,
  ASTERISK_TOKEN          = STATE_MULTIPLICATION_F,
  AND_TOKEN               = STATE_AND_F,
  OR_TOKEN                = STATE_OR_F,
  NOT_TOKEN               = STATE_NOT_F,
  EOF_TOKEN,
} Token_Type_t;

typedef enum NL_Options_t{
NL_REQUIRED,
NL_FORBIDDEN,
NL_OPTIONAL
}NL_Options_t;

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
  int indentation;
  bool first_on_line;
} Token_t;

typedef struct data_buff
{
  char* data;
  int capacity;
  int size;
}Data_buff_t;

/**
 * @brief Returns next token, skips white spaces in between the tokens
 * characters are read from input stream and run through final state machine made to evaluate final token.
 * data buff stores all essential characters to store final values for tokens e.g. "asd" -> asd is read and stored as string in string token 
 * 
 * @param in input stream
 * @param data_buff initialized data_buff (data_buff_init)  
 * @return Token_t resulting token {.type=INVALID_TOKEN}
 */
Token_t get_token(FILE *in, Data_buff_t* data_buff, NL_Options_t new_line_opt);

/**
 * @brief checks if import is used and nothing was used before it
 * @return returns true if import is present
 */
bool valid_import(FILE *in, Data_buff_t *data_buff);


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
 * @brief determines whether symbol should be added to data_buff
 * 
 * @param curr_state 
 * @param read_symbol 
 * @return true should add/ should remove
 * @return false 
 */
bool data_buff_should_add(State_t curr_state, char read_symbol);


/**
 * @brief clears data_buffs allocated string (for identifiers and string literals)
 * 
 * @param data_buff 
 */
void data_buff_free(Data_buff_t* data_buff);


/**
 * @brief Combines state and data to create final token
 * 
 * @param state where fsm ended
 * @param data_buff 
 * @param read_new_line bool check for determining wheter multi line string results to TOKEN_SPACE or TOKEN_NEW_LINE
 * @param indentation 
 * @param first_on_line
 * @return Token_t final token
 */
Token_t token_create(State_t state, Data_buff_t *data_buff, bool read_new_line, unsigned int indentation, bool first_on_line);

/**
 * @brief frees token allocated string data if toekn was already empty does nothing
 * 
 * @param token 
 */
void token_free(Token_t token);


#endif // __SCANNER_H__
#include "fsm.h"
#include <ctype.h>
#include <stdio.h>

int is_state_final(State state) { return (state > MARK_STATES_FINAL); }

/**
 * Check list
 * ----------------Implemented----Tested 
 * Identifier...........|x|.........| |
 * Integer..............|X|.........| |
 * Double...............|x|.........| |
 * Unit.................| |.........| |
 * Line comments........| |.........| |
 * block comments.......| |.........| |
 * Assigment............| |.........| |
 * Operators............| |.........| |
 * block string litera..| |.........| |
 * Line string literal..| |.........| |
 * 
 */
State fsm_step(State curr_state, char symbol) {
  switch (curr_state) {
  case STATE_START:
    if (isalpha(symbol))  return STATE_IDENTIFIER_F;
    if (symbol == '_')    return STATE_UNDERSCORE;
    if(isdigit(symbol))   return STATE_INTEGER_F;
    if(symbol == '.')     return STATE_DOUBLE_MISSING_DECIMAL_PART;
  return STATE_ERROR;

  case STATE_IDENTIFIER_F:
    if (isalnum(symbol) || symbol == '_')   return STATE_IDENTIFIER_F;
  return STATE_ERROR;

  case STATE_UNDERSCORE:
    if (isalnum(symbol) || symbol == '_')   return STATE_IDENTIFIER_F;
  return STATE_ERROR;

  case STATE_INTEGER_F:
    if (isdigit(symbol))          return STATE_INTEGER_F;
    if (symbol == '_')            return STATE_INTEGER_UNFINISHED_UNDERSCORE;
    if (tolower(symbol) == 'e')   return STATE_DOUBLE_UNFINISHED_EXPONTENT;
    if (symbol == '.')            return STATE_DOUBLE_F;
  return STATE_ERROR;

  case STATE_INTEGER_UNFINISHED_UNDERSCORE:
    if (isdigit(symbol))  return STATE_INTEGER_F;
  return STATE_ERROR;

  case STATE_DOUBLE_UNFINISHED_EXPONTENT:
    if (symbol == '+' || symbol == '-')   return STATE_DOUBLE_UNFINISHED_EXPONTENT_SIGN;
    if (isdigit(symbol))                  return STATE_DOUBLE_F;
  return STATE_ERROR;

  case STATE_DOUBLE_UNFINISHED_EXPONTENT_SIGN:
    if (isdigit(symbol))    return STATE_DOUBLE_F;
  return STATE_ERROR;

  case STATE_DOUBLE_F:
    if (isdigit(symbol))        return STATE_DOUBLE_F;
    if (symbol == '_')          return STATE_DOUBLE_UNFINISHED_UNDERSCORE;
    if (tolower(symbol) == 'e') return STATE_DOUBLE_UNFINISHED_EXPONTENT;
    if (tolower(symbol) == 'd') return STATE_DOUBLE_SUFFIX_F;
  return STATE_ERROR;

  case STATE_DOUBLE_SUFFIX_F:
  return STATE_ERROR;


  case STATE_DOUBLE_UNFINISHED_UNDERSCORE:
    if (isdigit(symbol))  return STATE_DOUBLE_F;
  return STATE_ERROR;

  case STATE_DOUBLE_MISSING_DECIMAL_PART:
    if (isdigit(symbol))  return STATE_DOUBLE_F;
  return STATE_ERROR;


  default:
    return STATE_ERROR;
  }
}

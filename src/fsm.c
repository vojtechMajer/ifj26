/**
 * @file fsm.c
 * @author Vojtěch Majer
 * @brief final state machine for lexical unit analysis
 *
 */

#include "fsm.h"
#include <ctype.h>
#include <stdio.h>

int is_state_final(State_t state) { return (state > MARK_STATES_FINAL); }

/**
 * Check list
 * ----------------Implemented----Tested
 * Identifier...........|x|.........|x|
 * Integer..............|X|.........|x|
 * Double...............|x|.........|x|
 * Unit.................|x|.........|x|
 * Line comments........|x|.........|x|
 * block comments.......|x|.........|x|
 * Assigment............|x|.........|x|
 * Operators............|x|.........|x|
 * block string litera..|x|.........|x|
 * Line string literal..|x|.........|x|
 *
 */
State_t fsm_step(State_t curr_state, char symbol, int *num_comment_starts) {

  switch (curr_state) {
  case STATE_START:
    if (isalpha(symbol) || symbol == '@')
      return STATE_IDENTIFIER_F;
    if (symbol == ':')
      return STATE_COLON_F;
    if (symbol == ';')
      return STATE_SEMICOLON_F;
    if (symbol == ')')
      return STATE_CLOSING_BRACE_F;
    if (symbol == ',')
      return STATE_COMMA_F;

    if (symbol == '&')
      return STATE_AND_0;
    if (symbol == '|')
      return STATE_OR_0;

    if (symbol == '_')
      return STATE_UNDERSCORE;
    if (isdigit(symbol))
      return STATE_INTEGER_F;
    if (symbol == '.')
      return STATE_DOUBLE_MISSING_DECIMAL_PART_DOT_F;
    if (symbol == '(')
      return STATE_UNIT_UNFINISHED_F;

    if (symbol == '=')
      return STATE_ASSIGMENT_F;
    if (symbol == '<')
      return STATE_LESS_THAN_F;
    if (symbol == '>')
      return STATE_MORE_THAN_F;
    if (symbol == '!')
      return STATE_NOT_F;
    if (symbol == '+')
      return STATE_PLUS_F;
    if (symbol == '*')
      return STATE_MULTIPLICATION_F;
    if (symbol == '-')
      return STATE_MINUS_F;
    if (symbol == '/')
      return STATE_DIVISION_F;

    if (symbol == '"')
      return STATE_LINE_STRING_0;

    return STATE_ERROR;

  case STATE_LINE_STRING_0:
    if (isalnum(symbol) || isspace(symbol) || (unsigned char)symbol <= 127)
      return STATE_LINE_STRING_0;
    if (symbol == '\\')
      return STATE_LINE_STRING_1;
    if (symbol == '"')
      return STATE_LINE_STRING_F;
    return STATE_ERROR;

  case STATE_LINE_STRING_1:
    if (symbol == '\\' || symbol == 'n' || symbol == 't' || symbol == 'r')
      return STATE_LINE_STRING_0;
    return STATE_ERROR;

  case STATE_OR_0:
    if (symbol == '|')
      return STATE_OR_F;
    return STATE_ERROR;

  case STATE_AND_0:
    if (symbol == '&')
      return STATE_AND_F;
    return STATE_ERROR;

  case STATE_LINE_STRING_F:
    if (symbol == '"')
      return STATE_MULTI_LINE_STRING_0;
    return STATE_ERROR;

  case STATE_MULTI_LINE_STRING_0:
    if (symbol == '"')
      return STATE_MULTI_LINE_STRING_1;
    if (symbol != '"')
      return STATE_MULTI_LINE_STRING_0;
    return STATE_ERROR;

  case STATE_MULTI_LINE_STRING_1:
    if (symbol == '"')
      return STATE_MULTI_LINE_STRING_2;
    return STATE_ERROR;

  case STATE_MULTI_LINE_STRING_2:
    if (symbol == '"')
      return STATE_MULTI_LINE_STRING_F;
    return STATE_ERROR;

  case STATE_DIVISION_F:
    if (symbol == '/')
      return STATE_LINE_COMMENT_0_F;
    if (symbol == '*') {
      (*num_comment_starts)++;
      return STATE_BLOCK_COMMENT_0;
    }
    return STATE_ERROR;

  case STATE_BLOCK_COMMENT_0: {
    if (symbol == '/')
      return STATE_BLOCK_COMMENT_NESTED;
    if (symbol != '*')
      return STATE_BLOCK_COMMENT_0;
    if (symbol == '*') {
      return STATE_BLOCK_COMMENT_1;
    }
    return STATE_ERROR;
  }

  case STATE_BLOCK_COMMENT_NESTED: {
    if (symbol != '*')
      return STATE_BLOCK_COMMENT_0;
    if (symbol == '*') {
      (*num_comment_starts)++;
      return STATE_BLOCK_COMMENT_1;
    }
    return STATE_ERROR;
  }

  case STATE_BLOCK_COMMENT_1:
    if (symbol != '*' && symbol != '/')
      return STATE_BLOCK_COMMENT_0;
    if (symbol == '*')
      return STATE_BLOCK_COMMENT_1;
    if (symbol == '/') {
      (*num_comment_starts)--;

      if ((*num_comment_starts) == 0)
        return STATE_BLOCK_COMMENT_F;
      else
        return STATE_BLOCK_COMMENT_0;
    }
    return STATE_ERROR;

  case STATE_LINE_COMMENT_0_F:
    if (symbol != '\n' && symbol != '\r' && symbol != EOF)
      return STATE_LINE_COMMENT_0_F;
    if (symbol == '\n' || symbol == '\r' || symbol == EOF)
      return STATE_LINE_COMMENT_F;
    return STATE_ERROR;

  case STATE_LESS_THAN_F:
    if (symbol == '=')
      return STATE_LESS_THAN_EQUALS_F;
    return STATE_ERROR;

  case STATE_MORE_THAN_F:
    if (symbol == '=')
      return STATE_MORE_THAN_EQUALS_F;
    return STATE_ERROR;

  case STATE_NOT_F:
    if (symbol == '=')
      return STATE_NOT_EQUALS_F;
    return STATE_ERROR;

  case STATE_ASSIGMENT_F:
    if (symbol == '=')
      return STATE_EQUALS_F;
    return STATE_ERROR;

  case STATE_UNIT_UNFINISHED_F:
    if (symbol == ')')
      return STATE_UNIT_F;
    return STATE_ERROR;

  case STATE_IDENTIFIER_F:
    if (isalnum(symbol) || symbol == '_')
      return STATE_IDENTIFIER_F;
    return STATE_ERROR;

  case STATE_UNDERSCORE:
    if (isalnum(symbol) || symbol == '_')
      return STATE_IDENTIFIER_F;
    return STATE_ERROR;

  case STATE_INTEGER_F:
    if (isdigit(symbol))
      return STATE_INTEGER_F;
    if (symbol == '_')
      return STATE_INTEGER_UNFINISHED_UNDERSCORE;
    if (tolower(symbol) == 'e')
      return STATE_DOUBLE_UNFINISHED_EXPONTENT;
    if (symbol == '.')
      return STATE_DOUBLE_F;
    return STATE_ERROR;

  case STATE_INTEGER_UNFINISHED_UNDERSCORE:
    if (isdigit(symbol))
      return STATE_INTEGER_F;
    if (symbol == '_')
      return STATE_INTEGER_UNFINISHED_UNDERSCORE;
    return STATE_ERROR;

  case STATE_DOUBLE_UNFINISHED_EXPONTENT:
    if (symbol == '+' || symbol == '-')
      return STATE_DOUBLE_UNFINISHED_EXPONTENT_SIGN;
    if (isdigit(symbol))
      return STATE_DOUBLE_EXPONENT_F;
    return STATE_ERROR;

  case STATE_DOUBLE_UNFINISHED_EXPONTENT_SIGN:
    if (isdigit(symbol))
      return STATE_DOUBLE_EXPONENT_F;
    return STATE_ERROR;

  case STATE_DOUBLE_EXPONENT_F:
    if (isdigit(symbol))
      return STATE_DOUBLE_EXPONENT_F;
    if (tolower(symbol) == 'd')
      return STATE_DOUBLE_SUFFIX_F;
    if (symbol == '_')
      return STATE_DOUBLE_EXPONENT_UNFINISHED_UNDERSCORE;
    return STATE_ERROR;

  case STATE_DOUBLE_EXPONENT_UNFINISHED_UNDERSCORE:
    if (symbol == '_')
      return STATE_DOUBLE_EXPONENT_UNFINISHED_UNDERSCORE;
    if (isdigit(symbol))
      return STATE_DOUBLE_EXPONENT_F;
    return STATE_ERROR;

  case STATE_DOUBLE_F:
    if (isdigit(symbol))
      return STATE_DOUBLE_F;
    if (symbol == '_')
      return STATE_DOUBLE_UNFINISHED_UNDERSCORE;
    if (tolower(symbol) == 'e')
      return STATE_DOUBLE_UNFINISHED_EXPONTENT;
    if (tolower(symbol) == 'd')
      return STATE_DOUBLE_SUFFIX_F;
    return STATE_ERROR;

  case STATE_DOUBLE_SUFFIX_F:
    return STATE_ERROR;

  case STATE_DOUBLE_UNFINISHED_UNDERSCORE:
    if (isdigit(symbol))
      return STATE_DOUBLE_F;
    if (symbol == '_')
      return STATE_DOUBLE_UNFINISHED_UNDERSCORE;
    return STATE_ERROR;

  case STATE_DOUBLE_MISSING_DECIMAL_PART_DOT_F:
    if (isdigit(symbol))
      return STATE_DOUBLE_F;
    return STATE_ERROR;

  default:
    return STATE_ERROR;
  }
}
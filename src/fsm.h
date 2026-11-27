#ifndef FSM_H
#define FSM_H

typedef enum {
  STATE_START,
  STATE_ERROR,
  STATE_UNDERSCORE,
  STATE_INTEGER_UNFINISHED_UNDERSCORE,
  STATE_DOUBLE_UNFINISHED_UNDERSCORE,
  STATE_DOUBLE_UNFINISHED_EXPONTENT,
  STATE_DOUBLE_UNFINISHED_EXPONTENT_SIGN,
  STATE_AND_0,
  STATE_OR_0,
  STATE_LINE_STRING_0,
  STATE_LINE_STRING_1,
  STATE_MULTI_LINE_STRING_0,
  STATE_MULTI_LINE_STRING_1,
  STATE_MULTI_LINE_STRING_2,
  STATE_BLOCK_COMMENT_0,
  STATE_BLOCK_COMMENT_NESTED,
  STATE_BLOCK_COMMENT_1,
  STATE_DOUBLE_EXPONENT_UNFINISHED_UNDERSCORE,


  MARK_STATES_FINAL,
  STATE_LINE_COMMENT_0_F,
  STATE_BLOCK_COMMENT_F,
  STATE_LINE_COMMENT_F,
  STATE_MULTI_LINE_STRING_F,
  STATE_LINE_STRING_F,
  STATE_INTEGER_F,
  STATE_IDENTIFIER_F,
  STATE_DOUBLE_F,
  STATE_DOUBLE_EXPONENT_F,
  STATE_DOUBLE_SUFFIX_F,
  STATE_UNIT_F,
  STATE_UNIT_UNFINISHED_F, // Opening Brace
  STATE_ASSIGMENT_F,
  STATE_LESS_THAN_F,
  STATE_MORE_THAN_F,
  STATE_EQUALS_F,
  STATE_LESS_THAN_EQUALS_F,
  STATE_MORE_THAN_EQUALS_F,
  STATE_NOT_EQUALS_F,
  STATE_PLUS_F,
  STATE_MINUS_F,
  STATE_MULTIPLICATION_F,
  STATE_DIVISION_F,
  STATE_COLON_F,
  STATE_CLOSING_BRACE_F,
  STATE_COMMA_F,
  STATE_SEMICOLON_F,
  STATE_DOT_F,
  STATE_ASTERISK_F,
  STATE_DOUBLE_MISSING_DECIMAL_PART_DOT_F,
  STATE_AND_F,
  STATE_OR_F,
  STATE_NOT_F,

} State_t;


/**
 * @brief final state machine step, moves from one state to next based on input symbol
 * determines whether lexical unit is valid or not
 * states marked with _F are valid others are not
 * @param curr_state 
 * @param symbol next symbol to process
 * @param num_comment_indents stack of / * push \* / pop * /
 * @return State next step of automat
 */
State_t fsm_step(State_t curr_state, char symbol, int* num_comment_starts);

/**
 * @brief Determins whether state is final or not
 * State contains marking value MARK_STATES_FINAL and all Final states are after it
 * so if state is final then it must be true that state > MARK_STATES_FINAL
 * 
 * @param state state to check
 * @return int true/false
 */
int is_state_final(State_t state);

#endif // FSM_H__
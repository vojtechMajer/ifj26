#ifndef __FSM_H__
#define __FSM_H__

typedef enum {
  STATE_START,
  STATE_ERROR,
  STATE_UNDERSCORE,
  STATE_INTEGER_UNFINISHED_UNDERSCORE,
  STATE_DOUBLE_UNFINISHED_UNDERSCORE,
  STATE_DOUBLE_UNFINISHED_EXPONTENT,
  STATE_DOUBLE_UNFINISHED_EXPONTENT_SIGN,
  STATE_DOUBLE_MISSING_DECIMAL_PART,

  MARK_STATES_FINAL,
  STATE_INTEGER_F,
  STATE_IDENTIFIER_F,
  STATE_DOUBLE_F,
  STATE_DOUBLE_SUFFIX_F
} State;


/**
 * @brief final state machine step, moves from one state to next based on input symbol
 * determines whether lexical unit is valid or not
 * states marked with _F are valid others are not
 * @param curr_state 
 * @param symbol next symbol to process
 * @return State next step of automat
 */
State fsm_step(State curr_state, char symbol);

/**
 * @brief Determins whether state is final or not
 * State contains marking value MARK_STATES_FINAL and all Final states are after it
 * so if state is final then it must be true that state > MARK_STATES_FINAL
 * 
 * @param state state to check
 * @return int 
 */
int is_state_final(State state);

#endif // __FSM_H__
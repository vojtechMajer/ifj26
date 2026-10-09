#include "fsm.h"
#include <ctype.h>
#include <stdio.h>

int get_token(FILE* in) {
  State curr_state = STATE_START;
  char read_symbol;

  int debug_counter = 0;

  while ((read_symbol = getc(in)) != EOF && isspace(read_symbol)) {
    // skip white spaces between tokens
  }

  ungetc(read_symbol, in); // return read non space character to stdin

  while ((read_symbol = getc(in)) != EOF) {
    State next_state = fsm_step(curr_state, read_symbol);
    printf("%d. state %d\n", debug_counter, next_state);
    debug_counter++;

    if (next_state == STATE_ERROR) {
      if (is_state_final(curr_state)) {
        ungetc(read_symbol, in);
        // in future return valid token
        return 1;
      } else {
        // in future return correct error
        return -1;
      }
    }
    curr_state = next_state;
  }

  // Handle cases where EOF ends lexical unit
  if (is_state_final(curr_state)) {
    return 1;
  } else {
    return -1;
  }
}
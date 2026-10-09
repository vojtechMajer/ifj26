#include "fsm.h"
#include "scanner.h"
#include <stdio.h>

int main(void) {

  State res = get_token(stdin);
  printf("%d", res);

  return 0;
}
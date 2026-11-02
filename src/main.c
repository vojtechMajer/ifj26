#include "scanner.h"
#include <stdio.h>

#define DATA_BUFF_BASE_CAP 8

int main(void) {

  Token_t res;
  Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

  while ((res = get_token(stdin, &data_buff)).type != INVALID_TOKEN) {
    printf("CODE: %d VALUE: ", res.type);

    if (res.type == STRING) {
      printf("%s\n", res.data.string.data);
    } else if (res.type == IDENTIFIER) {
      printf("%s\n", res.data.string.data);
    } else if (res.type == INTEGER) {
      printf("%d\n", res.data.integer);
    } else if (res.type == DOUBLE) {
      printf("%f\n", res.data.real);
    } else {
      printf("--\n");
    }
  }

  data_buff_free(&data_buff);
  printf("%d\n", res.type);

  return 0;
}
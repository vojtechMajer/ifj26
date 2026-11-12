#include "scanner.h"
#include <stdio.h>
#include <string.h>
#define DATA_BUFF_BASE_CAP 8

int main(void) {
  
  Token_t res;
  Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

  // if (!valid_import(stdin, &data_buff))
  // {
  //   printf("invalid usage or missing import.*\n");
  //   return -1;
  // }

  while ((res = get_token(stdin, &data_buff)).type != INVALID_TOKEN) {
    printf("CODE: %d INDENT: %u VALUE: ", res.type, res.indentation);

    if (res.type == STRING_TOKEN) {
      printf("%s\n", res.data.string.data);
    } else if (res.type == IDENTIFIER_TOKEN) {
      printf("%s\n", res.data.string.data);
    } else if (res.type == INTEGER_TOKEN) {
      printf("%d\n", res.data.integer);
    } else if (res.type == DOUBLE_TOKEN) {
      printf("%f\n", res.data.real);
    } else {
      printf("--\n");
    }
  }

  data_buff_free(&data_buff);
  //printf("%d\n", res.type);

  return 0;
}
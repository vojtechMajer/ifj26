#include "scanner.h"
#include "parser.h"
#define DATA_BUFF_BASE_CAP 8
#define SYM_TABLE_DEFAULT_SIZE 51

int main(void) {
  
  Parser_t parser;
  sym_table_t* sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
  Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

  bool return_value = parse_program(&parser, sym_table, &data_buff, stdin);

  data_buff_free(&data_buff);
  sym_table_free(sym_table);

  return return_value;
}
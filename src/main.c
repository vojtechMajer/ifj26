#include "parser.h"
#include "scanner.h"
#define DATA_BUFF_BASE_CAP 8
#define SYM_TABLE_DEFAULT_SIZE 1025

int main(void) {

  Parser_t parser;
  sym_table_t *sym_table = sym_table_init(SYM_TABLE_DEFAULT_SIZE);
  Data_buff_t data_buff = data_buff_init(DATA_BUFF_BASE_CAP);

  bool parse_return_value =
      parse_program(&parser, sym_table, &data_buff, stdin);

  data_buff_free(&data_buff);
  sym_table_free(sym_table);

  // parsing failed and return code is still 0, assume syntax error
  if (!parse_return_value && parser.return_code == 0) {
    return SYNTAX_ERR;
  }

  if (parser.return_code != 0) {
    return parser.return_code;
  }

  return 0;
}

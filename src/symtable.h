/**
 * Author: Jan Rojíček
 * This header file defines the data structures and functions needed for a
 * symbol table
 */
#ifndef SYM_TABLE_H
#define SYM_TABLE_H

typedef enum { INT, STRING, DOUBLE, UNIT, KEYWORD } sym_type_t;

typedef struct {
  char *identifier;
  sym_type_t type;
  int arg_count;
  sym_type_t *arg_type;
  char constant;
  char initialized;
} sym_t;

typedef struct {
  sym_t *first_elem;
  int table_size;
} sym_table;

sym_table *init_sym_table(unsigned int size);
unsigned int hash_fun(sym_table *tab, char *identifier);
unsigned int insert_sym(sym_table *tab, char *identifier);
char delete_sym(sym_table *tab, unsigned int key);
unsigned int lookup_sym(sym_table *tab, char *identifier);
char is_key_valid(sym_table *tab, unsigned int key);

char set_sym_type_t(sym_table *tab, unsigned int key, sym_type_t type);
char set_sym_arg(sym_table *tab, unsigned int key, unsigned int count,
                 sym_type_t *type);
char set_sym_constant(sym_table *tab, unsigned int key, char value);
char set_sym_initilized(sym_table *tab, unsigned int key, char value);

char get_sym_initilized(sym_table *tab, unsigned int key);
char get_sym_constant(sym_table *tab, unsigned int key);
int get_sym_arg_count(sym_table *tab, unsigned int key);
sym_type_t get_sym_nth_arg_type(sym_table *tab, unsigned int key,
                                unsigned int n);
sym_type_t get_sym_type_t(sym_table *tab, unsigned int key);

#endif
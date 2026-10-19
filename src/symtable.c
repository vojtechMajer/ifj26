#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Author: Jan Rojíček
 * This file implements symbol table
 * symbol table
 */

sym_table_t *init_sym_table(unsigned int size) {
  if (size < 22 || size % 2 == 0)
    return NULL;
  sym_table_t *tmp;
  tmp = malloc(sizeof(sym_table_t));
  if (tmp == NULL)
    return NULL;
  tmp->first_elem = (sym_t **)calloc(size, sizeof(sym_t *));
  if (tmp->first_elem == NULL) {
    free(tmp);
    return NULL;
  }
  tmp->table_size = size;
  init_keywords(tmp);
  return tmp;
}

unsigned int hash_fun(sym_table_t *tab, const char *identifier) {
  if (tab == NULL || tab->table_size == 0)
    return 0;
  unsigned long hash = 5381;
  int c;

  while ((c = *identifier++))
    hash = ((hash << 5) + hash) + c; /* hash * 33 + c */

  return (unsigned int)(hash % tab->table_size);
}

unsigned int insert_sym(sym_table_t *tab, const char *identifier) {
  if (tab == NULL || tab->table_size == 0 || tab->first_elem == NULL ||
      identifier == NULL)
    return 0;

  unsigned int index = hash_fun(tab, identifier);
  unsigned int start = index;
  char check = 0;
  do {
    if (tab->first_elem[index] == NULL)
      break;

    check = 1;
    if (tab->first_elem[index] != NULL)
      index = (index + 2) % tab->table_size;

  } while (index != start);

  if (check == 1 && start == index)
    return tab->table_size + 1;
  sym_t *tmp = calloc(1, sizeof(sym_t));
  if (tmp == NULL)
    return tab->table_size + 1;

  tmp->identifier = malloc(sizeof(char) * (strlen(identifier) + 1));
  if (tmp->identifier == NULL) {
    free(tmp);
    return tab->table_size + 1;
  }
  strcpy(tmp->identifier, identifier);

  tab->first_elem[index] = tmp;

  return index;
}

unsigned int lookup_sym(sym_table_t *tab, const char *identifier) {
  if (tab == NULL || tab->table_size == 0 || tab->first_elem == NULL ||
      identifier == NULL)
    return 0;

  unsigned int index = hash_fun(tab, identifier);
  unsigned int start = index;
  do {
    if (tab->first_elem[index] == NULL)
      break;

    if (tab->first_elem[index] != NULL) {
      if (0 == strcmp(tab->first_elem[index]->identifier, identifier)) {
        return index;
      }
      index = (index + 2) % tab->table_size;
    }

  } while (index != start);

  return tab->table_size + 1;
}

char is_key_valid(sym_table_t *tab, unsigned int key) {
  if (tab == NULL || tab->table_size == 0 || tab->table_size <= key)
    return 0;
  if (tab->first_elem[key] != NULL)
    return (1);

  return 0;
}

char set_sym_type_t(sym_table_t *tab, unsigned int key, sym_type_t type) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key))
    return 0;
  tab->first_elem[key]->type = type;
  return 1;
}

char set_sym_arg(sym_table_t *tab, unsigned int key, unsigned int count,
                 sym_type_t *type) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key) ||
      type == NULL || count == 0)
    return 0;

  sym_type_t *tmp = malloc(count * sizeof(sym_type_t));
  if (tmp == NULL)
    return 0;

  tab->first_elem[key]->arg_type = tmp;
  for (size_t i = 0; i < count; i++) {
    tab->first_elem[key]->arg_type[i] = type[i];
  }

  tab->first_elem[key]->arg_count = count;

  return 1;
}
char set_sym_constant(sym_table_t *tab, unsigned int key, char value) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key) ||
      !((value == 0) || (value == 1)))
    return 0;

  tab->first_elem[key]->constant = value;

  return 1;
}

char set_sym_initilized(sym_table_t *tab, unsigned int key, char value) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key) ||
      !((value == 0) || (value == 1)))
    return 0;

  tab->first_elem[key]->initialized = value;

  return 1;
}

char get_sym_initilized(sym_table_t *tab, unsigned int key) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key))
    return 0;
  return tab->first_elem[key]->initialized;
}

char get_sym_constant(sym_table_t *tab, unsigned int key) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key))
    return 0;
  return tab->first_elem[key]->constant;
}

int get_sym_arg_count(sym_table_t *tab, unsigned int key) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key))
    return 0;
  return tab->first_elem[key]->arg_count;
}

sym_type_t get_sym_nth_arg_type(sym_table_t *tab, unsigned int key,
                                unsigned int n) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key) ||
      n >= tab->first_elem[key]->arg_count)
    return FAILED;
  return tab->first_elem[key]->arg_type[n];
}
sym_type_t get_sym_type_t(sym_table_t *tab, unsigned int key) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key))
    return FAILED;
  return tab->first_elem[key]->type;
}

char init_keywords(sym_table_t *tab) {
  if (tab == NULL || tab->table_size < 22)
    return 0;
  unsigned int *keys = malloc(22 * sizeof(unsigned int));
  keys[21] = insert_sym(tab, "def");
  keys[0] = insert_sym(tab, "do");
  keys[1] = insert_sym(tab, "Double");
  keys[2] = insert_sym(tab, "else");
  keys[3] = insert_sym(tab, "if");
  keys[4] = insert_sym(tab, "import");
  keys[5] = insert_sym(tab, "int");
  keys[6] = insert_sym(tab, "return");
  keys[7] = insert_sym(tab, "String");
  keys[8] = insert_sym(tab, "then");
  keys[9] = insert_sym(tab, "Unit");
  keys[10] = insert_sym(tab, "val");
  keys[11] = insert_sym(tab, "var");
  keys[12] = insert_sym(tab, "while");
  // additional
  keys[13] = insert_sym(tab, "Boolean");
  keys[14] = insert_sym(tab, "case");
  keys[15] = insert_sym(tab, "class");
  keys[16] = insert_sym(tab, "extension");
  keys[17] = insert_sym(tab, "for");
  keys[18] = insert_sym(tab, "List");
  keys[19] = insert_sym(tab, "match");
  keys[20] = insert_sym(tab, "type");
  for (size_t i = 0; i < 22; i++) {
    set_sym_type_t(tab, keys[i], KEYWORD);
  }
  free(keys);
  return 1;
}

char delete_sym(sym_table_t *tab, unsigned int key) {
  if (tab == NULL || tab->table_size == 0 || !is_key_valid(tab, key))
    return 0;
  if (tab->first_elem[key]->identifier != NULL)
    free(tab->first_elem[key]->identifier);
  if (tab->first_elem[key]->arg_type != NULL)
    free(tab->first_elem[key]->arg_type);

  free(tab->first_elem[key]);
  tab->first_elem[key] = NULL;
  return 1;
}

char free_sym_table(sym_table_t *tab) {
  if (tab == NULL || tab->table_size == 0)
    return 0;

  if (tab->first_elem != NULL) {
    for (unsigned int i = 0; i < tab->table_size; i++) {
      if (tab->first_elem[i] != NULL) {
        delete_sym(tab, i);
      }
    }
    free(tab->first_elem);
  }

  free(tab);
  return 1;
}
#include "symtable.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Author: Jan Rojíček
 * This file implements symbol table
 * symbol table
 */

sym_table_t *sym_table_init(unsigned int size) {
  if (size < 50 || size % 2 == 0)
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
  keywords_init(tmp);
  return tmp;
}

unsigned int hash_fun(sym_table_t *tab, const char *identifier) {
  if (tab == NULL || tab->table_size == 0)
    return 0;
/* 
 * DJB2 hash algorithm 
 * Zdroj: http://www.cse.yorku.ca/~oz/hash.html (Daniel J. Bernstein)
 */
  unsigned long hash = 5381;
  int c;

  while ((c = *identifier++))
    hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
//str was renamed as identifier for clarity
  return (unsigned int)(hash % tab->table_size);
}

unsigned int sym_insert(sym_table_t *tab, const char *identifier) {
  if (tab == NULL || tab->table_size == 0 || tab->first_elem == NULL ||
      identifier == NULL)
    return UINT_MAX;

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
  tab->first_elem[index]->arg_count = -1;
  tab->first_elem[index]->arg_type = NULL;
  tab->first_elem[index]->constant = 0;
  tab->first_elem[index]->initialized = 0;
  tab->first_elem[index]->type = UNSET;

  return index;
}

unsigned int sym_lookup(sym_table_t *tab, const char *identifier) {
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
    return 1;

  return 0;
}

char sym_set_type_t(sym_table_t *tab, unsigned int key, sym_type_t type) {
  if (!is_key_valid(tab, key))
    return 0;
  tab->first_elem[key]->type = type;
  return 1;
}

char sym_set_arg(sym_table_t *tab, unsigned int key, unsigned int count,
                 sym_type_t *type) {
  if (!is_key_valid(tab, key) || (type == NULL && count != 0))
    return 0;

  if (count != 0) {
    sym_type_t *tmp = malloc(count * sizeof(sym_type_t));
    if (tmp == NULL)
      return 0;

    tab->first_elem[key]->arg_type = tmp;
    for (size_t i = 0; i < count; i++) {
      tab->first_elem[key]->arg_type[i] = type[i];
    }
  }
  tab->first_elem[key]->arg_count = count;

  return 1;
}
char sym_set_constant(sym_table_t *tab, unsigned int key, char value) {
  if (!is_key_valid(tab, key) || !((value == 0) || (value == 1)))
    return 0;

  tab->first_elem[key]->constant = value;

  return 1;
}

char sym_set_initilized(sym_table_t *tab, unsigned int key, char value) {
  if (!is_key_valid(tab, key) || !((value == 0) || (value == 1)))
    return 0;

  tab->first_elem[key]->initialized = value;

  return 1;
}

char sym_get_initilized(sym_table_t *tab, unsigned int key) {
  if (!is_key_valid(tab, key))
    return 0;
  return tab->first_elem[key]->initialized;
}

char sym_get_constant(sym_table_t *tab, unsigned int key) {
  if (!is_key_valid(tab, key))
    return 0;
  return tab->first_elem[key]->constant;
}

int sym_get_arg_count(sym_table_t *tab, unsigned int key) {
  if (!is_key_valid(tab, key))
    return UINT_MAX;
  return tab->first_elem[key]->arg_count;
}

sym_type_t sym_get_nth_arg_type(sym_table_t *tab, unsigned int key,
                                unsigned int n) {
  if (!is_key_valid(tab, key) || n >= tab->first_elem[key]->arg_count ||
      tab->first_elem[key]->arg_type == NULL)
    return FAILED;
  return tab->first_elem[key]->arg_type[n];
}
sym_type_t sym_get_type_t(sym_table_t *tab, unsigned int key) {
  if (!is_key_valid(tab, key))
    return FAILED;
  return tab->first_elem[key]->type;
}

char keywords_init(sym_table_t *tab) {
  if (tab == NULL || tab->table_size < 27)
    return 0;
  unsigned int keys[27];
  keys[26] = sym_insert(tab, "def");
  keys[0] = sym_insert(tab, "do");
  keys[1] = sym_insert(tab, "Double");
  keys[2] = sym_insert(tab, "else");
  keys[3] = sym_insert(tab, "if");
  keys[4] = sym_insert(tab, "import");
  keys[5] = sym_insert(tab, "Int");
  keys[6] = sym_insert(tab, "return");
  keys[7] = sym_insert(tab, "String");
  keys[8] = sym_insert(tab, "then");
  keys[9] = sym_insert(tab, "Unit");
  keys[10] = sym_insert(tab, "val");
  keys[11] = sym_insert(tab, "var");
  keys[12] = sym_insert(tab, "while");
  // additional
  keys[13] = sym_insert(tab, "Boolean");
  keys[14] = sym_insert(tab, "case");
  keys[15] = sym_insert(tab, "class");
  keys[16] = sym_insert(tab, "extension");
  keys[17] = sym_insert(tab, "for");
  keys[18] = sym_insert(tab, "List");
  keys[19] = sym_insert(tab, "match");
  keys[20] = sym_insert(tab, "type");
  keys[21] = sym_insert(tab, "false");
  keys[22] = sym_insert(tab, "true");
  keys[23] = sym_insert(tab, "to");
  keys[24] = sym_insert(tab, "until");
  keys[25] = sym_insert(tab, "by");
  for (size_t i = 0; i < 27; i++) {
    sym_set_type_t(tab, keys[i], KEYWORD);
  }
  return 1;
}

char sym_delete(sym_table_t *tab, unsigned int key) {
  if (!is_key_valid(tab, key))
    return 0;
  if (tab->first_elem[key]->identifier != NULL)
    free(tab->first_elem[key]->identifier);
  if (tab->first_elem[key]->arg_type != NULL)
    free(tab->first_elem[key]->arg_type);

  free(tab->first_elem[key]);
  tab->first_elem[key] = NULL;
  return 1;
}

char sym_table_free(sym_table_t *tab) {
  if (tab == NULL || tab->table_size == 0)
    return 0;

  if (tab->first_elem != NULL) {
    for (unsigned int i = 0; i < tab->table_size; i++) {
      if (tab->first_elem[i] != NULL) {
        sym_delete(tab, i);
      }
    }
    free(tab->first_elem);
  }

  free(tab);
  return 1;
}

char built_in_functions_init(sym_table_t *tab) {
  if (tab == NULL || tab->table_size == 0)
    return 0;
  unsigned int key;
  sym_type_t args[3];

  // readLine(): String
  key = sym_insert(tab, "readLine");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, STRING);
  sym_set_arg(tab, key, 0, NULL);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // readBooleanMaybe(): Boolean | Unit
  key = sym_insert(tab, "readBooleanMaybe");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, BOOL);
  sym_set_arg(tab, key, 0, NULL);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // readBoolean(): Boolean
  key = sym_insert(tab, "readBoolean");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, BOOL);
  sym_set_arg(tab, key, 0, NULL);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // readIntMaybe(): Int | Unit
  key = sym_insert(tab, "readIntMaybe");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, INT);
  sym_set_arg(tab, key, 0, NULL);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // readInt(): Int
  key = sym_insert(tab, "readInt");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, INT);
  sym_set_arg(tab, key, 0, NULL);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // readDoubleMaybe(): Double | Unit
  key = sym_insert(tab, "readDoubleMaybe");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, DOUBLE);
  sym_set_arg(tab, key, 0, NULL);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // readDouble(): Double
  key = sym_insert(tab, "readDouble");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, DOUBLE);
  sym_set_arg(tab, key, 0, NULL);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // toStr(value: Any): String
  key = sym_insert(tab, "toStr");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, STRING);
  args[0] = ANY;
  sym_set_arg(tab, key, 1, args);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  //  print(value: Any): Unit
  key = sym_insert(tab, "print");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, UNIT);
  args[0] = ANY;
  sym_set_arg(tab, key, 1, args);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // toInt(value: Double): Int
  key = sym_insert(tab, "toInt");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, INT);
  args[0] = DOUBLE;
  sym_set_arg(tab, key, 1, args);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // strLength(value: String): Int
  key = sym_insert(tab, "strLength");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, INT);
  args[0] = STRING;
  sym_set_arg(tab, key, 1, args);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // subStr(value: String, start: Int, end: Int): String
  key = sym_insert(tab, "subStr");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, STRING);
  args[0] = STRING;
  args[1] = INT;
  args[2] = INT;
  sym_set_arg(tab, key, 3, args);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // ord(value: String, index: Int): Int
  key = sym_insert(tab, "ord");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, INT);
  args[0] = STRING;
  args[1] = INT;
  sym_set_arg(tab, key, 2, args);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  // chr(code: Int): String
  key = sym_insert(tab, "chr");
  if (!is_key_valid(tab, key))
    return 0;
  sym_set_type_t(tab, key, STRING);
  args[0] = INT;
  sym_set_arg(tab, key, 1, args);
  sym_set_constant(tab, key, 1);
  sym_set_initilized(tab, key, 1);

  return 1;
}

unsigned int sym_cmp_identifier(sym_table_t *tab, unsigned int key,
                                const char *identifier) {
  if (is_key_valid(tab, key) && identifier != NULL &&
      tab->first_elem[key]->identifier != NULL) {
    if (strcmp(identifier, tab->first_elem[key]->identifier) == 0)
      return 1;
  }
  return 0;
}
#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

unsigned int lookup_sym(sym_table_t *tab,const char *identifier)
{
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
    {
        if(0==strcmp(tab->first_elem[index]->identifier,identifier))
        {
            return index;
        }
              index = (index + 2) % tab->table_size;
    }

  } while (index != start);

    return tab->table_size + 1;
}

char is_key_valid(sym_table_t *tab, unsigned int key)
{
    if (tab == NULL || tab->table_size == 0||tab->table_size <= key)
    return 0;
    if (tab->first_elem[key]!=NULL)
    return(1);
    
    return 0;
}
/**
 * Author: Jan Rojíček
 * This header file defines the data structures and functions needed for a
 * symbol table
 */
#ifndef SYM_TABLE_H
#define SYM_TABLE_H

typedef enum { INT, STRING, DOUBLE, UNIT, KEYWORD, FAILED,BOOL,ANY,UNSET } sym_type_t;

typedef struct {
  char *identifier;
  sym_type_t type;
  int arg_count;
  sym_type_t *arg_type;
  char constant;
  char initialized;
} sym_t;

typedef struct {
  sym_t **first_elem;
  unsigned int table_size;
} sym_table_t;

/**
 * @brief initilizes empty symbol table of size at least 22 and odd
 * @param size
 * @return pointer to sym table / NULL if failed 
 */
sym_table_t *sym_table_init(unsigned int size);

/**
 * @brief calculates index of idntifier in table if there was no collision
 * @param tab - pointer to the table
 * @param identifier - string to be hashed
 * @return hash value of identifier in range of table size
 */
unsigned int hash_fun(sym_table_t *tab, const char *identifier);
/**
 * @brief inserts symbol into the table
 * @param tab - pointer to the table
 * @param identifier - string to be used as key
 * @return returns key to the inserted symbol (returns size of table +1 if table
 * is full)
 */
unsigned int sym_insert(sym_table_t *tab, const char *identifier);
/**
 * @brief deletes symbol in the table
 * @param tab - pointer to the table
 * @param key - key of the element
 * @return returns 1 if successful, else 0
 */
char sym_delete(sym_table_t *tab, unsigned int key);
/**
 * @brief checks if symbol is already in table
 * @param tab - pointer to the table
 * @param identifier - string to look up
 * @return returns key to the symbol if found (returns size of table +1 if not)
 */
unsigned int sym_lookup(sym_table_t *tab, const char *identifier);
/**
 * @brief checks if key is valid for table
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @return returns 1 if valid, else returns 0
 */
char is_key_valid(sym_table_t *tab, unsigned int key);
/**
 * @brief sets symbol type
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @param type - type of symbol
 * @return returns 1 if successful, else returns 0
 */
char sym_set_type_t(sym_table_t *tab, unsigned int key, sym_type_t type);
/**
 * @brief sets argument types of function
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @param count - number of function arguments
 * @param type - array of types
 * @return returns 1 if successful, else returns 0
 */
char sym_set_arg(sym_table_t *tab, unsigned int key, unsigned int count,
                 sym_type_t *type);
/**
 * @brief sets if symbol is constant
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @param value - set 1 if constant, 0 if not
 * @return returns 1 if successful, else returns 0
 */
char sym_set_constant(sym_table_t *tab, unsigned int key, char value);
/**
 * @brief sets if symbol is initilized
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @param value - set 1 if initilized, 0 if not
 * @return returns 1 if successful, else returns 0
 */

char sym_set_initilized(sym_table_t *tab, unsigned int key, char value);
/**
 * @brief checks if sym is already initilized
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @return returns 1 if true, else returns 0
 */
char sym_get_initilized(sym_table_t *tab, unsigned int key);
/**
 * @brief checks if sym is constant
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @return returns 1 if true, else returns 0
 */
char sym_get_constant(sym_table_t *tab, unsigned int key);
/**
 * @brief checks number of aguments
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @return number of arguments
 */
int sym_get_arg_count(sym_table_t *tab, unsigned int key);
/**
 * @brief checks type of nth argument
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @return returns type
 */
sym_type_t sym_get_nth_arg_type(sym_table_t *tab, unsigned int key,
                                unsigned int n);
/**
 * @brief checks type of symbol
 * @param tab - pointer to the table
 * @param key - used as index in the table to be checked
 * @return returns type
 */
sym_type_t sym_get_type_t(sym_table_t *tab, unsigned int key);
/**
 * @brief initilizes keywords of IFJ26
 * @param tab - pointer to the table
 * @return 1 if successfull, 0 if not  
 */
char keywords_init(sym_table_t *tab);
/**
 * @brief Frees the entire symbol table
 * @param tab pointer to the table
 * @return returns 1 if successful, else 0
 */
char sym_table_free(sym_table_t *tab);
/**
 * @brief initilizes built in functions of IFJ26
 * @param tab - pointer to the table
 * @return 1 if successfull, 0 if not  
 */
char built_in_functions_init(sym_table_t *tab);

/**
 * @brief checks if symbol has the same name
 * @param tab - pointer to the table
 * @param key - key to check
 * @param identifier - string to look up
 * @return returns 1 if it does
 */
unsigned int sym_cmp_identifier(sym_table_t *tab, unsigned int key ,const char *identifier);

#endif
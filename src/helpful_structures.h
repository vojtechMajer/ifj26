#ifndef HELPFUL_STRUCTURES_H
#define HELPFUL_STRUCTURES_H
/**
 * Author: Jan Rojíček
 * This header file defines the data structures and functions for double linked list and stack
 */
#define MAG_MAX_SIZE 25

struct node {
    void* data;         
    struct node* next; 
    struct node* prev;  
}; 
typedef struct node node_t;

typedef struct {
    node_t* head;
    node_t* tail;
    node_t* active;
    int size;
} linked_list_t;

typedef struct {
    void* data[MAG_MAX_SIZE];
    int top; 
} stack_t;


void init_stack(stack_t *s);
char is_stack_full(stack_t *s);
char is_stack_empty(stack_t *s);
void stack_push(stack_t *s, void* p);
void* stack_pop(stack_t *s);
void* stack_peek(stack_t *s);
void* stack_access(stack_t* s, unsigned int index);

int linked_list_init(linked_list_t* list);
char linked_list_insert(linked_list_t* list, void* p);
char linked_list_delete_active(linked_list_t* list, char data_free);
void linked_list_next(linked_list_t* list);
void linked_list_prev(linked_list_t* list);
void* linked_list_get_data(linked_list_t* list);
void linked_list_set_head_active(linked_list_t* list);
void linked_list_set_tail_active(linked_list_t* list);

#endif
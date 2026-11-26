#include "helpful_structures.h"
#include <stdio.h>
#include <stdlib.h>

/**
 * Author: Jan Rojíček
 * This file implements functions for double linked list and stack
 */
void init_stack(stack_t *s) { s->top = -1; }

char is_stack_full(stack_t *s) { return s->top == MAG_MAX_SIZE - 1; }

char is_stack_empty(stack_t *s) { return s->top == -1; }

void stack_push(stack_t *s, void *p) {
  if (is_stack_full(s)) {
    return;
  }
  s->data[++(s->top)] = p;
}

void *stack_pop(stack_t *s) {
  if (is_stack_empty(s)) {
    return NULL;
  }
  return s->data[(s->top)--];
}

void *stack_peek(stack_t *s) {
  if (is_stack_empty(s)) {
    return NULL;
  }
  return s->data[s->top];
}

void *stack_access(stack_t *s, unsigned int index) {
  if (is_stack_empty(s) || index > s->top) {
    return NULL;
  }
  return s->data[index];
}

int linked_list_init(linked_list_t *list) {
  if (list == NULL) {
    return 0;
  }

  list->head = NULL;
  list->tail = NULL;
  list->active = NULL;
  list->size = 0;
  return 1;
}

char linked_list_insert(linked_list_t *list, void *p) {
  if (list == NULL) {
    return 0;
  }
  node_t *tmp = malloc(sizeof(node_t));
  if (tmp == NULL) {
    return 0;
  }
  tmp->data = p;

  if (list->head == NULL) {
    list->head = tmp;
  }
  if (list->tail != NULL) {
    list->tail->next = tmp;
  }
  tmp->prev = list->tail;
  tmp->next = NULL;
  list->tail = tmp;

  list->size++;
  return 1;
}

char linked_list_delete_active(linked_list_t *list, char data_free) {
  if (list == NULL) {
    return 0;
  }
  if (list->active == NULL) {
    return 0;
  }

  if (list->head == list->active) {
    list->head = list->active->next;
  }
  if (list->tail == list->active) {
    list->tail = list->active->prev;
  }
  if (list->active->next != NULL) {
    list->active->next->prev = list->active->prev;
  }
  if (list->active->prev != NULL) {
    list->active->prev->next = list->active->next;
  }
  if (list->active->data != NULL && data_free != 0) {
    free(list->active->data);
  }
  node_t *tmp = list->active->next;
  free(list->active);
  list->active = tmp;
  list->size--;
  return 1;
}

void linked_list_next(linked_list_t *list) {
  if (list->active != NULL) {
    list->active = list->active->next;
  }
}

void linked_list_prev(linked_list_t *list) {
  if (list->active != NULL)
    list->active = list->active->prev;
}

void *linked_list_get_data(linked_list_t *list) {
  if (list->active == NULL) {
    return NULL;
  }

  return list->active->data;
}

void linked_list_set_head_active(linked_list_t *list) {
  list->active = list->head;
}

void linked_list_set_tail_active(linked_list_t *list) {
  list->active = list->tail;
}
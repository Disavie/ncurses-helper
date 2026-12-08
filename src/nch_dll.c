#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "nch_dll.h"



static nch_node_t *
nch_node_new(void *data){
  nch_node_t *node = calloc(1, sizeof *node);
  if(node == NULL){
    perror("calloc");
    exit(EXIT_FAILURE);
  }
  node->data = data;
  return node;
}

static nch_node_t *
nch_node_at(const nch_dll *list, size_t pos){
  assert(pos < list->size);
  nch_node_t *current = list->h;
  while(pos--)
    current = current->n;
  return current;
}

void
nch_dll_insert(nch_dll *list, void *data, size_t pos){
  assert(pos <= list->size);
  nch_node_t *add = nch_node_new(data);

  if(pos == 0){
    add->n = list->h;
    if(list->h != NULL)
      list->h->p = add;
    list->h = add;
  }else{
    nch_node_t *prev = nch_node_at(list, pos - 1);
    add->p = prev;
    add->n = prev->n;
    if(prev->n != NULL)
      prev->n->p = add;
    prev->n = add;
  }
  list->size++;
}

void
nch_dll_add(nch_dll *list, void *data){
  nch_dll_insert(list, data, list->size);
}

void *
nch_dll_remove_at(nch_dll *list, size_t pos){
  nch_node_t *current = nch_node_at(list, pos);

  if(current->p != NULL)
    current->p->n = current->n;
  else
    list->h = current->n;
  if(current->n != NULL)
    current->n->p = current->p;

  void *data = current->data;
  free(current);
  list->size--;
  return data;
}

void *
nch_dll_remove(nch_dll *list){
  if(list->size == 0) return NULL;
  return nch_dll_remove_at(list, list->size - 1);
}

void
nch_free_dll(nch_dll *list, void (*free_data)(void *)){
  nch_node_t *current = list->h;
  while(current != NULL){
    nch_node_t *next = current->n;
    if(free_data != NULL)
      free_data(current->data);
    free(current);
    current = next;
  }
  free(list);
}

void
nch_print_dll(const nch_dll *list, void (*print_data)(const void *)){
  for(nch_node_t *c = list->h; c != NULL; c = c->n)
    print_data(c->data);
}

static void
print_int(const void *data){
  printf("%d\n", *(const int *)data);
}



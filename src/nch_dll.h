#ifndef NCH_DLL_H
#define NCH_DLL_H
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct nch_node_t nch_node_t;

struct nch_node_t{
  nch_node_t *n;
  nch_node_t *p;
  void *data;
};

typedef struct{
  nch_node_t *h;
  size_t size;
}nch_dll;


nch_node_t * nch_node_at(const nch_dll *list, size_t pos);

void nch_dll_insert(nch_dll *list, void *data, size_t pos);

void nch_dll_add(nch_dll *list, void *data);

void * nch_dll_remove_at(nch_dll *list, size_t pos);

void * nch_dll_remove(nch_dll *list);

static inline void nch_free_node(nch_node_t *node, void (*free_data)(void *)){
  if(free_data != NULL)
    free_data(node->data);
  free(node);
}
void nch_free_dll(nch_dll *list, void (*free_data)(void *));

void nch_print_dll(const nch_dll *list, void (*print_data)(const void *));
#endif

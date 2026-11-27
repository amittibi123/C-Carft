#include "list.h"
#include <stdlib.h>
#include <string.h>

List list_create(size_t elem_size) {
    List l = { NULL, elem_size, 0, 4 };
    l.data = malloc(l.capacity * elem_size);
    return l;
}

void list_add(List *list, const void *item) {
    if (list->count >= list->capacity) {
        list->capacity *= 2;
        list->data = realloc(list->data, list->capacity * list->elem_size);
    }
    void *target = (char*)list->data + (list->count * list->elem_size);
    memcpy(target, item, list->elem_size);
    list->count++;
} 

void* list_get(const List *list, size_t index) {
    if (index >= list->count) return NULL;
    return (char*)list->data + (index * list->elem_size);
}

void list_remove(List *list, size_t index)
{
  if (index >= list-> count) return;
  for (int j = index; j <=  list->count; j++){
    void *nextItem = (char*)list->data + (j+1 * list->elem_size);
    void *target = (char*)list->data + (j * list->elem_size);
    memcpy(target, nextItem, list->elem_size);
  } 
  list->count--;
}

void list_free(List *list) {
    free(list->data);
    list->data = NULL;
    list->count = 0;
}

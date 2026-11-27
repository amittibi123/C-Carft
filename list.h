#ifndef LIST_H
#define LIST_H

#include <stddef.h> 

typedef struct {
    void *data;         
    size_t elem_size;  
    size_t count;     
    size_t capacity; 
} List;

List list_create(size_t elem_size);
void list_add(List *list, const void *item);
void* list_get(const List *list, size_t index);
void list_remove(List *list, size_t index);
void list_free(List *list);

#endif

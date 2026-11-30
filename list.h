#ifndef LIST_H
#define LIST_H

#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>

typedef struct {
    void *data;
    size_t elem_size;
    size_t count;
    size_t capacity;

    pthread_rwlock_t *lock;

} List;

List list_create(size_t elem_size);

void list_read_lock(const List *list);
void list_read_unlock(const List *list);

void list_write_lock(List *list);
void list_write_unlock(List *list);

const void *list_get_locked(const List *list, size_t index);

bool list_add_locked(List *list, const void *item);
bool list_remove_locked(List *list, size_t index);

void list_add(List *list, const void *item);
void list_remove(List *list, size_t index);

void list_free(List *list);

#endif

#include "list.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

List list_create(size_t elem_size)
{
    List list = {0};

    if (elem_size == 0)
        return list;

    list.lock = malloc(sizeof(pthread_rwlock_t));

    if (!list.lock)
        return (List){0};

    if (pthread_rwlock_init(list.lock, NULL) != 0) {
        free(list.lock);
        return (List){0};
    }

    list.elem_size = elem_size;
    list.capacity = 4;

    if (list.capacity > SIZE_MAX / elem_size) {
        pthread_rwlock_destroy(list.lock);
        free(list.lock);
        return (List){0};
    }

    list.data = malloc(list.capacity * elem_size);

    if (!list.data) {
        pthread_rwlock_destroy(list.lock);
        free(list.lock);
        return (List){0};
    }

    return list;
}

// READ LOCK

void list_read_lock(const List *list)
{
    if (list && list->lock)
        pthread_rwlock_rdlock(list->lock);
}

void list_read_unlock(const List *list)
{
    if (list && list->lock)
        pthread_rwlock_unlock(list->lock);
}

// WRITE LOCK

void list_write_lock(List *list)
{
    if (list && list->lock)
        pthread_rwlock_wrlock(list->lock);
}

void list_write_unlock(List *list)
{
    if (list && list->lock)
        pthread_rwlock_unlock(list->lock);
}

// GET - caller must already hold a read or write lock.

const void *list_get_locked(const List *list, size_t index)
{
    if (!list || index >= list->count)
        return NULL;

    return (const char *)list->data +
           (index * list->elem_size);
}

// ADD - caller must already hold write lock.

bool list_add_locked(List *list, const void *item)
{
    if (!list || !item || !list->data)
        return false;

    if (list->count >= list->capacity) {

        size_t new_capacity = list->capacity * 2;

        if (new_capacity < list->capacity ||
            new_capacity > SIZE_MAX / list->elem_size)
            return false;

        void *new_data = realloc(
            list->data,
            new_capacity * list->elem_size
        );

        if (!new_data)
            return false;

        list->data = new_data;
        list->capacity = new_capacity;
    }

    void *target = (char *)list->data +
                  (list->count * list->elem_size);

    memcpy(target, item, list->elem_size);

    list->count++;

    return true;
}

// REMOVE - caller must already hold write lock.

bool list_remove_locked(List *list, size_t index)
{
    if (!list || index >= list->count)
        return false;

    void *target = (char *)list->data +
                   (index * list->elem_size);

    void *next = (char *)target + list->elem_size;

    size_t remaining = list->count - index - 1;

    memmove(
        target,
        next,
        remaining * list->elem_size
    );

    list->count--;

    return true;
}

// Safe standalone operations.

void list_add(List *list, const void *item)
{
    if (!list || !list->lock)
        return;

    list_write_lock(list);

    list_add_locked(list, item);

    list_write_unlock(list);
}

void list_remove(List *list, size_t index)
{
    if (!list || !list->lock)
        return;

    list_write_lock(list);

    list_remove_locked(list, index);

    list_write_unlock(list);
}

// DESTROY

void list_free(List *list)
{
    if (!list || !list->lock)
        return;

    // All threads using this List must be stopped
    // before calling list_free().

    pthread_rwlock_wrlock(list->lock);

    free(list->data);
    list->data = NULL;
    list->count = 0;
    list->capacity = 0;

    pthread_rwlock_unlock(list->lock);

    pthread_rwlock_destroy(list->lock);

    free(list->lock);

    *list = (List){0};
}

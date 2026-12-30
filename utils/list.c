#include "list.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>


/**
 * @brief Creates an empty dynamically allocated list for elements of the specified byte size and initializes its read/write lock. Returns a zero-initialized list if creation fails.
 * @param elem_size Size in bytes of each element. @return An initialized List, or a zero-initialized List on failure.
 */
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


/**
 * @brief Acquires the list's read lock when the list and its lock are valid.
 * @param list List whose read lock is acquired. @return void.
 */
void list_read_lock(const List *list)
{
    if (list && list->lock)
        pthread_rwlock_rdlock(list->lock);
}


/**
 * @brief Releases a read or write lock held by the calling thread when the list and its lock are valid.
 * @param list List whose held lock is released. @return void.
 */
void list_read_unlock(const List *list)
{
    if (list && list->lock)
        pthread_rwlock_unlock(list->lock);
}

// WRITE LOCK


/**
 * @brief Acquires the list's exclusive write lock when the list and its lock are valid.
 * @param list List whose write lock is acquired. @return void.
 */
void list_write_lock(List *list)
{
    if (list && list->lock)
        pthread_rwlock_wrlock(list->lock);
}


/**
 * @brief Releases the list lock held by the calling thread when the list and its lock are valid.
 * @param list List whose held lock is released. @return void.
 */
void list_write_unlock(List *list)
{
    if (list && list->lock)
        pthread_rwlock_unlock(list->lock);
}

// GET - caller must already hold a read or write lock.


/**
 * @brief Returns a pointer to the element at the requested index, or NULL when the list is invalid or the index is out of range. The caller must already hold a read or write lock.
 * @param list List to read. @param index Zero-based element index. @return Pointer to the element, or NULL if unavailable.
 */
const void *list_get_locked(const List *list, size_t index)
{
    if (!list || index >= list->count)
        return NULL;

    return (const char *)list->data +
           (index * list->elem_size);
}

// ADD - caller must already hold write lock.


/**
 * @brief Appends a copy of one element, growing storage when needed. Returns true on success; the caller must already hold the write lock.
 * @param list List to modify. @param item Element value to copy into the list. @return true on success, otherwise false.
 */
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


/**
 * @brief Removes the element at the requested index and shifts later elements left. Returns true on success; the caller must already hold the write lock.
 * @param list List to modify. @param index Zero-based element index to remove. @return true when removed, otherwise false.
 */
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


/**
 * @brief Appends a copy of an element while holding the list write lock internally. Returns no value; allocation failure leaves the list unchanged.
 * @param list List to modify. @param item Element value to copy into the list. @return void.
 */
void list_add(List *list, const void *item)
{
    if (!list || !list->lock)
        return;

    list_write_lock(list);

    list_add_locked(list, item);

    list_write_unlock(list);
}


/**
 * @brief Removes the element at the requested index while holding the list write lock internally. Returns no value.
 * @param list List to modify. @param index Zero-based element index to remove. @return void.
 */
void list_remove(List *list, size_t index)
{
    if (!list || !list->lock)
        return;

    list_write_lock(list);

    list_remove_locked(list, index);

    list_write_unlock(list);
}

// DESTROY


/**
 * @brief Releases the list storage and lock, then resets the structure. All threads using the list must be stopped before this function is called.
 * @param list List whose resources are released. @return void.
 */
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

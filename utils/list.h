#ifndef LIST_H
#define LIST_H

#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>

/**
 * @brief Stores a dynamically allocated, thread-safe array of fixed-size elements.
 */
typedef struct {
    void *data;                 /**< Allocated storage containing the elements. */
    size_t elem_size;           /**< Size in bytes of each element. */
    size_t count;               /**< Number of elements currently stored. */
    size_t capacity;            /**< Number of elements that fit in the allocated storage. */
    pthread_rwlock_t *lock;     /**< Read/write lock protecting list access. */
} List;

/**
 * @brief Creates an empty list with elements of the specified byte size.
 * @param elem_size Size in bytes of each element; must be greater than zero.
 * @return Initialized List, or a zero-initialized List if creation fails.
 */
List list_create(size_t elem_size);

/**
 * @brief Acquires the list's shared read lock.
 * @param list List whose read lock should be acquired.
 * @return void.
 */
void list_read_lock(const List *list);
/**
 * @brief Releases the read lock held by the calling thread.
 * @param list List whose held lock should be released.
 * @return void.
 */
void list_read_unlock(const List *list);

/**
 * @brief Acquires the list's exclusive write lock.
 * @param list List whose write lock should be acquired.
 * @return void.
 */
void list_write_lock(List *list);
/**
 * @brief Releases the write lock held by the calling thread.
 * @param list List whose held lock should be released.
 * @return void.
 */
void list_write_unlock(List *list);

/**
 * @brief Returns a pointer to an element while the caller holds a list lock.
 * @param list List to access.
 * @param index Zero-based index of the requested element.
 * @return Pointer to the element, or NULL if the list is invalid or the index is out of range.
 */
const void *list_get_locked(const List *list, size_t index);

/**
 * @brief Appends a copy of an element while the caller holds the write lock.
 * @param list List to modify.
 * @param item Element data to copy; must point to at least elem_size readable bytes.
 * @return true if the element was appended, otherwise false.
 */
bool list_add_locked(List *list, const void *item);
/**
 * @brief Removes an element while the caller holds the write lock.
 * @param list List to modify.
 * @param index Zero-based index of the element to remove.
 * @return true if an element was removed, otherwise false.
 */
bool list_remove_locked(List *list, size_t index);

/**
 * @brief Appends a copy of an element, acquiring and releasing the write lock internally.
 * @param list List to modify.
 * @param item Element data to copy.
 * @return void. The operation is skipped if the list is invalid or the append fails.
 */
void list_add(List *list, const void *item);
/**
 * @brief Removes an element, acquiring and releasing the write lock internally.
 * @param list List to modify.
 * @param index Zero-based index of the element to remove.
 * @return void.
 */
void list_remove(List *list, size_t index);

/**
 * @brief Frees the list storage and lock, then resets the list structure.
 * @param list List whose resources should be released. All threads using it must have stopped.
 * @return void.
 */
void list_free(List *list);

#endif

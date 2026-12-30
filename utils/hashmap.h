#ifndef HASHMAP_H
#define HASHMAP_H

#include <stdbool.h>
#include <stddef.h>

/** One key/value pair in a hash map bucket chain. */
typedef struct HashMapEntry {
    struct HashMapEntry *next; /**< Next entry in the same bucket, or NULL. */
    void *key;                 /**< Owned copy of the key bytes. */
    void *value;               /**< Owned copy of the value bytes. */
} HashMapEntry;

/**
 * @brief Maps fixed-size keys to fixed-size values. The map owns copies of both.
 *
 * Keys are compared byte by byte, so a struct key must have its padding zeroed.
 * The map has no lock and is not safe for concurrent modification.
 */
typedef struct {
    HashMapEntry **buckets; /**< Array of bucket chain heads. */
    size_t bucketCount;     /**< Number of buckets in the array. */
    size_t count;           /**< Number of stored entries. */
    size_t keySize;         /**< Size in bytes of every key. */
    size_t valueSize;       /**< Size in bytes of every value. */
} HashMap;

/**
 * @brief Creates an empty hash map.
 * @param keySize Size in bytes of each key; must be greater than zero.
 * @param valueSize Size in bytes of each value; must be greater than zero.
 * @return The new map, or a zero-initialized map if creation fails.
 */
HashMap hashmap_create(size_t keySize, size_t valueSize);

/**
 * @brief Inserts a key and value, replacing the value if the key already exists.
 * @param map Map to modify.
 * @param key Key bytes to copy; keySize bytes are read.
 * @param value Value bytes to copy; valueSize bytes are read.
 * @return true if the value was stored, otherwise false.
 */
bool hashmap_put(HashMap *map, const void *key, const void *value);

/**
 * @brief Looks up the value stored for a key.
 * @param map Map to search.
 * @param key Key to find.
 * @return Pointer to the value owned by the map, or NULL if the key is absent.
 *         The pointer is valid until the entry is removed or the map is freed.
 */
const void *hashmap_get(const HashMap *map, const void *key);

/**
 * @brief Removes a key and its value.
 * @param map Map to modify.
 * @param key Key to remove.
 * @return true if an entry was removed, otherwise false.
 */
bool hashmap_remove(HashMap *map, const void *key);

/**
 * @brief Frees all entries and resets the map.
 * @param map Map to release; may be NULL.
 * @return void.
 */
void hashmap_free(HashMap *map);

#endif

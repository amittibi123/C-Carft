#include "hashmap.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define HASHMAP_INITIAL_BUCKETS 16

/**
 * @brief Computes the FNV-1a hash of a block of bytes.
 * @param data Bytes to hash.
 * @param size Number of bytes to read.
 * @return The hash value.
 */
static uint64_t hash_bytes(const void *data, size_t size)
{
    const unsigned char *bytes = data;
    uint64_t hash = 14695981039346656037ULL;

    for (size_t i = 0; i < size; i++)
    {
        hash ^= bytes[i];
        hash *= 1099511628211ULL;
    }

    return hash;
}

/**
 * @brief Finds the link that points to the entry holding a key.
 * @param map Initialized map to search.
 * @param key Key to find.
 * @return Address of the pointer to the matching entry, or of the NULL pointer
 *         ending the chain if the key is absent.
 */
static HashMapEntry **find_link(const HashMap *map, const void *key)
{
    size_t index = hash_bytes(key, map->keySize) % map->bucketCount;
    HashMapEntry **link = &map->buckets[index];

    while (*link && memcmp((*link)->key, key, map->keySize) != 0)
    {
        link = &(*link)->next;
    }

    return link;
}

/**
 * @brief Doubles the bucket count and redistributes the entries.
 * @param map Map to grow. It stays unchanged if the allocation fails.
 * @return void.
 */
static void grow(HashMap *map)
{
    size_t newCount = map->bucketCount * 2;
    HashMapEntry **newBuckets = calloc(newCount, sizeof(*newBuckets));

    if (!newBuckets)
    {
        return;
    }

    for (size_t i = 0; i < map->bucketCount; i++)
    {
        HashMapEntry *entry = map->buckets[i];

        while (entry)
        {
            HashMapEntry *next = entry->next;
            size_t index = hash_bytes(entry->key, map->keySize) % newCount;

            entry->next = newBuckets[index];
            newBuckets[index] = entry;
            entry = next;
        }
    }

    free(map->buckets);
    map->buckets = newBuckets;
    map->bucketCount = newCount;
}

/**
 * @brief Frees one entry and the key and value copies it owns.
 * @param entry Entry to free.
 * @return void.
 */
static void free_entry(HashMapEntry *entry)
{
    free(entry->key);
    free(entry->value);
    free(entry);
}

HashMap hashmap_create(size_t keySize, size_t valueSize)
{
    HashMap map = {0};

    if (keySize == 0 || valueSize == 0)
    {
        return map;
    }

    map.buckets = calloc(HASHMAP_INITIAL_BUCKETS, sizeof(*map.buckets));

    if (!map.buckets)
    {
        return map;
    }

    map.bucketCount = HASHMAP_INITIAL_BUCKETS;
    map.keySize = keySize;
    map.valueSize = valueSize;

    return map;
}

bool hashmap_put(HashMap *map, const void *key, const void *value)
{
    if (!map || !map->buckets || !key || !value)
    {
        return false;
    }

    HashMapEntry **link = find_link(map, key);

    if (*link)
    {
        memcpy((*link)->value, value, map->valueSize);
        return true;
    }

    HashMapEntry *entry = calloc(1, sizeof(*entry));

    if (!entry)
    {
        return false;
    }

    entry->key = malloc(map->keySize);
    entry->value = malloc(map->valueSize);

    if (!entry->key || !entry->value)
    {
        free_entry(entry);
        return false;
    }

    memcpy(entry->key, key, map->keySize);
    memcpy(entry->value, value, map->valueSize);
    *link = entry;
    map->count++;

    /* Keep the load factor at or below 3/4. */
    if (map->count * 4 > map->bucketCount * 3)
    {
        grow(map);
    }

    return true;
}

const void *hashmap_get(const HashMap *map, const void *key)
{
    if (!map || !map->buckets || !key)
    {
        return NULL;
    }

    HashMapEntry *entry = *find_link(map, key);

    return entry ? entry->value : NULL;
}

bool hashmap_remove(HashMap *map, const void *key)
{
    if (!map || !map->buckets || !key)
    {
        return false;
    }

    HashMapEntry **link = find_link(map, key);
    HashMapEntry *entry = *link;

    if (!entry)
    {
        return false;
    }

    *link = entry->next;
    free_entry(entry);
    map->count--;

    return true;
}

void hashmap_free(HashMap *map)
{
    if (!map || !map->buckets)
    {
        return;
    }

    for (size_t i = 0; i < map->bucketCount; i++)
    {
        HashMapEntry *entry = map->buckets[i];

        while (entry)
        {
            HashMapEntry *next = entry->next;

            free_entry(entry);
            entry = next;
        }
    }

    free(map->buckets);
    *map = (HashMap){0};
}

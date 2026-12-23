#ifndef SAVEGAME_H
#define SAVEGAME_H

#include <stdbool.h>
#include <stddef.h>
#include "inventory.h"

#define SAVES_DIR "saves"
#define SAVE_NAME_MAX 24

typedef struct {
    char name[SAVE_NAME_MAX];
} SaveEntry;

typedef struct {
    int seed;
    int scale;
    float amplitude;
    bool hasPlayer;
    float playerX;
    float playerY;
    float playerZ;
    bool hasInventory;
    Inventory inventory;
    ItemStack bar[INVENTORY_BAR_SIZE];
    ItemStack slots[INVENTORY_STORAGE_SIZE];
} SaveMeta;

typedef enum {
    SAVE_CREATE_OK = 0,
    SAVE_CREATE_EXISTS,
    SAVE_CREATE_INVALID_NAME,
    SAVE_CREATE_ERROR
} SaveCreateResult;

bool save_name_is_valid(const char *name);
bool save_name_char_is_valid(char c);
int save_list(SaveEntry *out, int max);
SaveCreateResult save_create(const char *name);
void save_meta_defaults(SaveMeta *meta);
bool save_load_meta(const char *name, SaveMeta *meta);
bool save_write_meta(const char *name, const SaveMeta *meta);
void save_chunk_dir(const char *name, char *out, size_t out_size);

#endif

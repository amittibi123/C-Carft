#ifndef SAVEGAME_H
#define SAVEGAME_H

#include <stdbool.h>
#include <stddef.h>
#include "inventory.h"

#define SAVES_DIR "saves"
#define SAVE_NAME_MAX 24

/**
 * @brief Stores the name of one save directory returned by save_list.
 */
typedef struct {
    char name[SAVE_NAME_MAX]; /* Null-terminated save name, including its terminating byte. */
} SaveEntry;

/**
 * @brief Stores world-generation settings, player position, and session-side inventory state associated with a save. The current metadata file format writes world settings and player position.
 */
typedef struct {
    int seed;                 /* Seed used to generate the world terrain. */
    int scale;                /* Positive terrain-generation scale parameter. */
    float amplitude;          /* Terrain height amplitude used during generation. */
    bool hasPlayer;            /* Whether playerX, playerY, and playerZ contain saved player data. */
    float playerX;             /* Saved player X position in world coordinates. */
    float playerY;             /* Saved player Y position in world coordinates. */
    float playerZ;             /* Saved player Z position in world coordinates. */
    bool hasInventory;         /* Whether the Inventory member has been populated by the current session. */
    Inventory inventory;       /* Inventory snapshot held in memory by the session; save_write_meta does not currently serialize this member. */
    ItemStack bar[INVENTORY_BAR_SIZE]; /* Additional hotbar stack storage retained in this structure; not currently written by save_write_meta. */
    ItemStack slots[INVENTORY_STORAGE_SIZE]; /* Additional storage-slot data retained in this structure; not currently written by save_write_meta. */
} SaveMeta;

/**
 * @brief Describes the result of attempting to create a save directory.
 */
typedef enum {
    SAVE_CREATE_OK = 0,        /* Save directory and initial metadata were created. */
    SAVE_CREATE_EXISTS,       /* A save with the requested name already exists. */
    SAVE_CREATE_INVALID_NAME, /* The requested save name failed validation. */
    SAVE_CREATE_ERROR          /* A filesystem or metadata operation failed. */
} SaveCreateResult;

/**
 * @brief Validates a complete save name against the allowed characters and length rules.
 * @param name Null-terminated save name to validate.
 * @return true when the name is valid; otherwise false.
 */
bool save_name_is_valid(const char *name);
/**
 * @brief Checks whether one character is allowed in a save name.
 * @param c Character to validate.
 * @return true for ASCII letters, digits, space, underscore, or hyphen; otherwise false.
 */
bool save_name_char_is_valid(char c);
/**
 * @brief Lists valid saves whose directories contain a regular metadata file.
 * @param out Destination array receiving save entries; must contain at least max elements when max is positive.
 * @param max Maximum number of entries to write.
 * @return Number of entries written, sorted alphabetically; zero when no entries are available or arguments are invalid.
 */
int save_list(SaveEntry *out, int max);
/**
 * @brief Creates a save directory, its chunks directory, and default world metadata.
 * @param name Name to validate and use for the new save directory.
 * @return SAVE_CREATE_OK on success, or a result identifying an existing name, invalid name, or filesystem error.
 */
SaveCreateResult save_create(const char *name);
/**
 * @brief Initializes save metadata with the project's default generation and player-position values.
 * @param meta Metadata structure to initialize; must point to writable storage.
 * @return void. Does nothing when meta is NULL.
 */
void save_meta_defaults(SaveMeta *meta);
/**
 * @brief Loads and validates the metadata file for a save.
 * @param name Name of the save directory to read.
 * @param meta Destination structure receiving the validated metadata.
 * @return true when a supported and valid metadata record was loaded; otherwise false.
 */
bool save_load_meta(const char *name, SaveMeta *meta);
/**
 * @brief Validates and atomically replaces a save's metadata file using a temporary file.
 * @param name Name of the save directory to update.
 * @param meta Metadata values to validate and write.
 * @return true when metadata was written successfully; otherwise false.
 */
bool save_write_meta(const char *name, const SaveMeta *meta);
/**
 * @brief Builds the chunks-directory path for a valid save name.
 * @param name Save name used as the directory component.
 * @param out Destination buffer receiving the path; cleared when validation or formatting fails.
 * @param out_size Capacity of out in bytes.
 * @return void. Leaves out empty when the name is invalid or the path does not fit.
 */
void save_chunk_dir(const char *name, char *out, size_t out_size);

#endif

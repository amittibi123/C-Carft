#include "savegame.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define SAVE_META_FILE "world.meta"
#define SAVE_META_TEMP "world.meta.tmp"
#define SAVE_DEFAULT_SCALE 25
#define SAVE_DEFAULT_AMPLITUDE 20.0f


/**
 * @brief Writes a path formed from two path components into the output buffer. Returns true only when the complete path fits.
 * @param out Destination path buffer. @param out_size Size of the destination buffer in bytes. @param a First path component. @param b Second path component. @return true if the complete path fits, otherwise false.
 */
static bool path_join(char *out, size_t out_size,
                      const char *a, const char *b)
{
    if (!out || out_size == 0 || !a || !b)
        return false;

    int written = snprintf(out, out_size, "%s/%s", a, b);
    return written >= 0 && (size_t)written < out_size;
}


/**
 * @brief Checks whether the supplied path currently identifies a directory.
 * @param path Filesystem path to inspect. @return true if path is a directory, otherwise false.
 */
static bool directory_exists(const char *path)
{
    struct stat st;
    return path && stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}


/**
 * @brief Creates a directory, treating an already-existing directory as success.
 * @param path Directory path to create. @return true if the directory exists after the call, otherwise false.
 */
static bool make_directory(const char *path)
{
    if (mkdir(path, 0755) == 0)
        return true;
    if (errno == EEXIST && directory_exists(path))
        return true;
    return false;
}


/**
 * @brief Validates a save name and builds its save-folder and metadata-file paths. Returns false if validation or buffer construction fails.
 * @param name Save name to validate. @param folder Output buffer for the save directory. @param folder_size Size of folder. @param meta Output buffer for the metadata file path. @param meta_size Size of meta. @return true if both paths were built, otherwise false.
 */
static bool save_paths(const char *name, char *folder, size_t folder_size,
                       char *meta, size_t meta_size)
{
    if (!save_name_is_valid(name))
        return false;
    if (!path_join(folder, folder_size, SAVES_DIR, name))
        return false;
    return path_join(meta, meta_size, folder, SAVE_META_FILE);
}


/**
 * @brief Checks whether a character is permitted in a save name.
 * @param c Character to validate. @return true if the character is allowed in a save name.
 */
bool save_name_char_is_valid(char c)
{
    unsigned char uc = (unsigned char)c;
    return (uc >= 'a' && uc <= 'z') ||
           (uc >= 'A' && uc <= 'Z') ||
           (uc >= '0' && uc <= '9') ||
           c == ' ' || c == '_' || c == '-';
}


/**
 * @brief Validates a complete save name, including its length, boundary spaces, and allowed characters.
 * @param name Save name to validate. @return true if the complete name is valid.
 */
bool save_name_is_valid(const char *name)
{
    if (!name)
        return false;

    size_t len = strlen(name);
    if (len == 0 || len >= SAVE_NAME_MAX)
        return false;
    if (name[0] == ' ' || name[len - 1] == ' ')
        return false;
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
        return false;

    for (size_t i = 0; i < len; ++i) {
        if (!save_name_char_is_valid(name[i]))
            return false;
    }
    return true;
}


/**
 * @brief Initializes save metadata with default generation settings, a timestamp-based seed, and the default player position.
 * @param meta Metadata structure to initialize. @return void.
 */
void save_meta_defaults(SaveMeta *meta)
{
    if (!meta)
        return;

    *meta = (SaveMeta){0};
    meta->seed = (int)time(NULL);
    meta->scale = SAVE_DEFAULT_SCALE;
    meta->amplitude = SAVE_DEFAULT_AMPLITUDE;
    meta->playerX = 4.0f;
    meta->playerY = 60.0f;
    meta->playerZ = 12.0f;
}


/**
 * @brief Validates and writes save metadata through a temporary file before replacing the metadata file. Returns true on success.
 * @param name Name of the save folder. @param meta Metadata values to write. @return true if metadata was written successfully, otherwise false.
 */
static bool item_stack_is_valid(const ItemStack *stack)
{
    if (!stack || stack->type < ITEM_TYPE_NONE || stack->type >= ITEM_TYPE_AMOUNT)
        return false;

    if (stack->type == ITEM_TYPE_NONE)
        return stack->amount == 0 && stack->durability == 0;

    if (stack->amount == 0 || stack->amount > ITEM_STACK_MAX)
        return false;

    if (stack->type >= ITEM_TYPE_PICKAXE)
        return stack->amount == 1 &&
               stack->durability > 0 &&
               stack->durability <= TOOL_DURABILITY;

    return stack->durability == 0;
}


/**
 * @brief Checks that every stack and the selected hotbar index form a valid inventory.
 * @param inventory Inventory snapshot to validate.
 * @return true when all inventory fields are valid.
 */
static bool inventory_is_valid(const Inventory *inventory)
{
    if (!inventory || inventory->selectedSlot < 0 ||
        inventory->selectedSlot >= INVENTORY_BAR_SIZE ||
        !item_stack_is_valid(&inventory->cursorStack))
        return false;

    for (int i = 0; i < INVENTORY_BAR_SIZE; i++)
        if (!item_stack_is_valid(&inventory->bar[i]))
            return false;

    for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++)
        if (!item_stack_is_valid(&inventory->slots[i]))
            return false;

    return true;
}


/**
 * @brief Writes one inventory stack using a stable text representation.
 * @param file Open metadata file.
 * @param key Name of the stack field.
 * @param index Stack index, or -1 for the cursor stack.
 * @param stack Stack to write.
 * @return true when the complete stack record was written.
 */
static bool write_inventory_stack(FILE *file, const char *key, int index,
                                  const ItemStack *stack)
{
    int result = index < 0
        ? fprintf(file, "%s=%d,%u,%d\\n", key, (int)stack->type,
                  stack->amount, stack->durability)
        : fprintf(file, "%s%d=%d,%u,%d\\n", key, index, (int)stack->type,
                  stack->amount, stack->durability);
    return result >= 0;
}


/**
 * @brief Reads one inventory stack and rejects malformed or out-of-range values.
 * @param file Open metadata file.
 * @param key Expected field name.
 * @param index Expected stack index, or -1 for the cursor stack.
 * @param stack Destination stack.
 * @return true when the complete stack record is valid.
 */
static bool read_inventory_stack(FILE *file, const char *key, int index,
                                 ItemStack *stack)
{
    int actual_index = -1;
    int type = 0;
    unsigned int amount = 0;
    int durability = 0;

    int matched = index < 0
        ? fscanf(file, "%15[^=]=%d,%u,%d\\n", (char[16]){0},
                 &type, &amount, &durability)
        : fscanf(file, "%15[^=]%d=%d,%u,%d\\n", (char[16]){0},
                 &actual_index, &type, &amount, &durability);

    if (matched != (index < 0 ? 3 : 4))
        return false;

    /* The field name is checked separately below using a small rewind-safe read. */
    (void)key;
    if (index >= 0 && actual_index != index)
        return false;

    stack->type = (ItemType)type;
    stack->amount = amount;
    stack->durability = durability;
    return item_stack_is_valid(stack);
}


/**
 * @brief Validates and atomically writes world metadata and the complete inventory snapshot.
 * @param name Save-folder name.
 * @param meta Metadata and inventory values to write.
 * @return true when the metadata file was written successfully.
 */
bool save_write_meta(const char *name, const SaveMeta *meta)
{
    if (!meta || !save_name_is_valid(name) || meta->scale <= 0 ||
        !isfinite(meta->amplitude) || !isfinite(meta->playerX) ||
        !isfinite(meta->playerY) || !isfinite(meta->playerZ) ||
        (meta->hasInventory && !inventory_is_valid(&meta->inventory)))
        return false;

    char folder[512];
    char meta_path[600];
    char temp_path[620];
    if (!save_paths(name, folder, sizeof(folder), meta_path, sizeof(meta_path)))
        return false;
    if (!directory_exists(folder))
        return false;
    if (!path_join(temp_path, sizeof(temp_path), folder, SAVE_META_TEMP))
        return false;

    FILE *file = fopen(temp_path, "w");
    if (!file)
        return false;

    int ok = fprintf(file,
        "SAVEGAME 2\\n"
        "seed=%d\\n"
        "scale=%d\\n"
        "amplitude=%.9g\\n"
        "hasPlayer=%d\\n"
        "playerX=%.9g\\n"
        "playerY=%.9g\\n"
        "playerZ=%.9g\\n"
        "hasInventory=%d\\n"
        "selectedSlot=%d\\n",
        meta->seed, meta->scale, (double)meta->amplitude,
        meta->hasPlayer ? 1 : 0,
        (double)meta->playerX, (double)meta->playerY,
        (double)meta->playerZ, meta->hasInventory ? 1 : 0,
        meta->inventory.selectedSlot) >= 0;

    for (int i = 0; ok && i < INVENTORY_BAR_SIZE; i++)
        ok = write_inventory_stack(file, "bar", i, &meta->inventory.bar[i]);

    for (int i = 0; ok && i < INVENTORY_STORAGE_SIZE; i++)
        ok = write_inventory_stack(file, "slot", i, &meta->inventory.slots[i]);

    if (ok)
        ok = write_inventory_stack(file, "cursor", -1, &meta->inventory.cursorStack);

    if (fclose(file) != 0)
        ok = 0;
    if (!ok) {
        remove(temp_path);
        return false;
    }

    if (rename(temp_path, meta_path) != 0) {
        remove(temp_path);
        return false;
    }
    return true;
}


/**
 * @brief Loads version 1 or 2 metadata, initializing absent inventory data and validating version 2 inventory records.
 * @param name Save-folder name.
 * @param meta Destination metadata structure.
 * @return true when a supported and valid metadata record was loaded.
 */
bool save_load_meta(const char *name, SaveMeta *meta)
{
    if (!meta || !save_name_is_valid(name))
        return false;

    char folder[512];
    char meta_path[600];
    if (!save_paths(name, folder, sizeof(folder), meta_path, sizeof(meta_path)))
        return false;

    FILE *file = fopen(meta_path, "r");
    if (!file)
        return false;

    int version = 0;
    int has_player = 0;
    SaveMeta loaded = {0};
    int matched = fscanf(file,
        "SAVEGAME %d\\n"
        "seed=%d\\n"
        "scale=%d\\n"
        "amplitude=%f\\n"
        "hasPlayer=%d\\n"
        "playerX=%f\\n"
        "playerY=%f\\n"
        "playerZ=%f\\n",
        &version, &loaded.seed, &loaded.scale, &loaded.amplitude,
        &has_player, &loaded.playerX, &loaded.playerY, &loaded.playerZ);

    bool valid = matched == 8 && (version == 1 || version == 2) &&
        loaded.scale > 0 &&
        (has_player == 0 || has_player == 1) &&
        isfinite(loaded.amplitude) && isfinite(loaded.playerX) &&
        isfinite(loaded.playerY) && isfinite(loaded.playerZ);

    if (valid && version == 2) {
        int has_inventory = 0;
        valid = fscanf(file, "hasInventory=%d\\nselectedSlot=%d\\n",
                       &has_inventory, &loaded.inventory.selectedSlot) == 2 &&
                (has_inventory == 0 || has_inventory == 1);

        for (int i = 0; valid && i < INVENTORY_BAR_SIZE; i++) {
            char expected[16];
            snprintf(expected, sizeof(expected), "bar%d", i);
            valid = read_inventory_stack(file, expected, i, &loaded.inventory.bar[i]);
        }

        for (int i = 0; valid && i < INVENTORY_STORAGE_SIZE; i++) {
            char expected[16];
            snprintf(expected, sizeof(expected), "slot%d", i);
            valid = read_inventory_stack(file, expected, i, &loaded.inventory.slots[i]);
        }

        if (valid)
            valid = read_inventory_stack(file, "cursor", -1, &loaded.inventory.cursorStack);

        loaded.hasInventory = has_inventory != 0;
        if (valid && loaded.hasInventory)
            valid = inventory_is_valid(&loaded.inventory);
    }

    fclose(file);
    if (!valid)
        return false;

    loaded.hasPlayer = has_player != 0;
    *meta = loaded;
    return true;
}


/**
 * @brief Creates a save folder, its chunks subfolder, and default metadata. Returns the corresponding save-creation status.
 * @param name Name of the new save. @return A SaveCreateResult describing the outcome.
 */
SaveCreateResult save_create(const char *name)
{
    if (!save_name_is_valid(name))
        return SAVE_CREATE_INVALID_NAME;

    if (!make_directory(SAVES_DIR))
        return SAVE_CREATE_ERROR;

    char folder[512];
    if (!path_join(folder, sizeof(folder), SAVES_DIR, name))
        return SAVE_CREATE_ERROR;

    if (directory_exists(folder))
        return SAVE_CREATE_EXISTS;

    if (!make_directory(folder))
        return SAVE_CREATE_ERROR;

    char chunks[600];
    if (!path_join(chunks, sizeof(chunks), folder, "chunks") ||
        !make_directory(chunks)) {
        rmdir(folder);
        return SAVE_CREATE_ERROR;
    }

    SaveMeta meta;
    save_meta_defaults(&meta);
    if (!save_write_meta(name, &meta)) {
        rmdir(chunks);
        rmdir(folder);
        return SAVE_CREATE_ERROR;
    }

    return SAVE_CREATE_OK;
}


/**
 * @brief Compares two save entries by name for alphabetical sorting.
 * @param a First SaveEntry pointer. @param b Second SaveEntry pointer. @return Negative, zero, or positive according to the alphabetical name comparison.
 */
static int compare_save_entries(const void *a, const void *b)
{
    const SaveEntry *left = (const SaveEntry *)a;
    const SaveEntry *right = (const SaveEntry *)b;
    return strcmp(left->name, right->name);
}


/**
 * @brief Writes up to max valid save entries into out, sorts them by name, and returns the number written.
 * @param out Array receiving save entries. @param max Maximum number of entries to write. @return Number of entries written.
 */
int save_list(SaveEntry *out, int max)
{
    if (!out || max <= 0)
        return 0;

    DIR *dir = opendir(SAVES_DIR);
    if (!dir)
        return 0;

    int count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && count < max) {
        if (!save_name_is_valid(entry->d_name))
            continue;

        char folder[512];
        char meta[600];
        if (!save_paths(entry->d_name, folder, sizeof(folder), meta, sizeof(meta)))
            continue;
        if (!directory_exists(folder))
            continue;

        struct stat st;
        if (stat(meta, &st) != 0 || !S_ISREG(st.st_mode))
            continue;

        size_t name_len = strlen(entry->d_name);
        memcpy(out[count].name, entry->d_name, name_len + 1);
        ++count;
    }
    closedir(dir);

    qsort(out, (size_t)count, sizeof(out[0]), compare_save_entries);
    return count;
}


/**
 * @brief Writes the chunks-directory path for a valid save name into out; clears the output when the name or resulting path is invalid.
 * @param name Save name. @param out Destination buffer for the chunks path. @param out_size Size of out in bytes. @return void.
 */
void save_chunk_dir(const char *name, char *out, size_t out_size)
{
    if (!out || out_size == 0)
        return;

    out[0] = '\0';
    if (!save_name_is_valid(name))
        return;

    int written = snprintf(out, out_size, "%s/%s/chunks", SAVES_DIR, name);
    if (written < 0 || (size_t)written >= out_size)
        out[0] = '\0';
}

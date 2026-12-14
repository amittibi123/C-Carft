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

static bool path_join(char *out, size_t out_size,
                      const char *a, const char *b)
{
    if (!out || out_size == 0 || !a || !b)
        return false;

    int written = snprintf(out, out_size, "%s/%s", a, b);
    return written >= 0 && (size_t)written < out_size;
}

static bool directory_exists(const char *path)
{
    struct stat st;
    return path && stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static bool make_directory(const char *path)
{
    if (mkdir(path, 0755) == 0)
        return true;
    if (errno == EEXIST && directory_exists(path))
        return true;
    return false;
}

static bool save_paths(const char *name, char *folder, size_t folder_size,
                       char *meta, size_t meta_size)
{
    if (!save_name_is_valid(name))
        return false;
    if (!path_join(folder, folder_size, SAVES_DIR, name))
        return false;
    return path_join(meta, meta_size, folder, SAVE_META_FILE);
}

bool save_name_char_is_valid(char c)
{
    unsigned char uc = (unsigned char)c;
    return (uc >= 'a' && uc <= 'z') ||
           (uc >= 'A' && uc <= 'Z') ||
           (uc >= '0' && uc <= '9') ||
           c == ' ' || c == '_' || c == '-';
}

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

void save_meta_defaults(SaveMeta *meta)
{
    if (!meta)
        return;

    meta->seed = (int)time(NULL);
    meta->scale = SAVE_DEFAULT_SCALE;
    meta->amplitude = SAVE_DEFAULT_AMPLITUDE;
    meta->hasPlayer = false;
    meta->playerX = 4.0f;
    meta->playerY = 60.0f;
    meta->playerZ = 12.0f;
}

bool save_write_meta(const char *name, const SaveMeta *meta)
{
    if (!meta || !save_name_is_valid(name) || meta->scale <= 0 ||
        !isfinite(meta->amplitude) || !isfinite(meta->playerX) ||
        !isfinite(meta->playerY) || !isfinite(meta->playerZ))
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
        "SAVEGAME 1\n"
        "seed=%d\n"
        "scale=%d\n"
        "amplitude=%.9g\n"
        "hasPlayer=%d\n"
        "playerX=%.9g\n"
        "playerY=%.9g\n"
        "playerZ=%.9g\n",
        meta->seed, meta->scale, (double)meta->amplitude,
        meta->hasPlayer ? 1 : 0,
        (double)meta->playerX, (double)meta->playerY,
        (double)meta->playerZ) >= 0;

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
    SaveMeta loaded;
    int matched = fscanf(file,
        "SAVEGAME %d\n"
        "seed=%d\n"
        "scale=%d\n"
        "amplitude=%f\n"
        "hasPlayer=%d\n"
        "playerX=%f\n"
        "playerY=%f\n"
        "playerZ=%f\n",
        &version, &loaded.seed, &loaded.scale, &loaded.amplitude,
        &has_player, &loaded.playerX, &loaded.playerY, &loaded.playerZ);
    fclose(file);

    if (matched != 8 || version != 1 || loaded.scale <= 0 ||
        (has_player != 0 && has_player != 1) ||
        !isfinite(loaded.amplitude) || !isfinite(loaded.playerX) ||
        !isfinite(loaded.playerY) || !isfinite(loaded.playerZ))
        return false;

    loaded.hasPlayer = has_player != 0;
    *meta = loaded;
    return true;
}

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

static int compare_save_entries(const void *a, const void *b)
{
    const SaveEntry *left = (const SaveEntry *)a;
    const SaveEntry *right = (const SaveEntry *)b;
    return strcmp(left->name, right->name);
}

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

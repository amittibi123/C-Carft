#include "world.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "frustum.h"

#define DEFAULT_CHUNK_CACHE_DIR "chunks_bin"
#define CHUNK_PATH_MAX (WORLD_DIR_MAX + 96)

/* -------------------- Disk Format -------------------- */

typedef struct {
    int startX;
    int startY;
    int startZ;

    Block blocks[CHANK_SIZE][CHANK_SIZE][CHANK_HIGHT];
} ChunkDiskData;


/* -------------------- Storage State -------------------- */

struct StorageState {
    pthread_t thread;

    pthread_mutex_t mutex;
    pthread_cond_t condition;

    World *world;

    bool stop;
    bool pending;
    bool busy;
    bool has_request;

    float cam_x;
    float cam_z;

    int render_radius;

    int last_chunk_x;
    int last_chunk_z;
    int last_radius;

    int seed;
    int scale;
    float amplitude;
};


/* -------------------- Utilities -------------------- */

/**
 * @brief Floor Div Chunk.
 * @param pos Pos input used by this function.
 * @return static int result.
 */
static int floor_div_chunk(float pos) {
    return (int)floorf(pos / (float)CHANK_SIZE);
}


/*
 * Creates a directory and all missing parent directories.
 * For example: saves/world1/chunks
 */
/**
 * @brief Ensure Directory Path.
 * @param path Path input used by this function.
 * @return static bool result.
 */
static bool ensure_directory_path(const char *path) {
    if (!path || !path[0])
        return false;

    char temp[WORLD_DIR_MAX];

    size_t length = strlen(path);

    if (length >= sizeof(temp))
        return false;

    memcpy(temp, path, length + 1);

    for (char *p = temp + 1; *p; p++) {
        if (*p != '/')
            continue;

        *p = '\0';

        if (mkdir(temp, 0755) != 0 && errno != EEXIST)
            return false;

        *p = '/';
    }

    if (mkdir(temp, 0755) != 0 && errno != EEXIST)
        return false;

    struct stat st;

    return stat(temp, &st) == 0 && S_ISDIR(st.st_mode);
}


/**
 * @brief Ensure Cache Dir.
 * @param world World input used by this function.
 * @return static bool result.
 */
static bool ensure_cache_dir(const World *world) {
    if (!world || !world->dir[0])
        return false;

    return ensure_directory_path(world->dir);
}


/**
 * @brief Chunk Bin Path.
 * @param world World input used by this function.
 * @param buf Buf input used by this function.
 * @param size Size input used by this function.
 * @param startX StartX input used by this function.
 * @param startY StartY input used by this function.
 * @param startZ StartZ input used by this function.
 * @return static bool result.
 */
static bool chunk_bin_path(
    const World *world,
    char *buf,
    size_t size,
    int startX,
    int startY,
    int startZ
) {
    if (!world || !world->dir[0] || !buf || size == 0)
        return false;

    int written = snprintf(
        buf,
        size,
        "%s/chunk_%d_%d_%d.bin",
        world->dir,
        startX,
        startY,
        startZ
    );

    return written >= 0 && (size_t)written < size;
}


/* -------------------- Save Chunk -------------------- */

/**
 * @brief Chunk Save Bin.
 * @param world World input used by this function.
 * @param chunk Chunk input used by this function.
 * @return static bool result.
 */
static bool chunk_save_bin(const World *world, const Chank *chunk) {
    if (!world || !chunk)
        return false;

    if (!ensure_cache_dir(world))
        return false;

    char path[CHUNK_PATH_MAX];

    if (!chunk_bin_path(
        world,
        path,
        sizeof(path),
        chunk->startX,
        chunk->startY,
        chunk->startZ
    )) {
        return false;
    }

    FILE *f = fopen(path, "wb");

    if (!f)
        return false;

    ChunkDiskData *data = malloc(sizeof(ChunkDiskData));

    if (!data) {
        fclose(f);
        return false;
    }

    data->startX = chunk->startX;
    data->startY = chunk->startY;
    data->startZ = chunk->startZ;

    memcpy(
        data->blocks,
        chunk->blocks,
        sizeof(data->blocks)
    );

    size_t written = fwrite(data, sizeof(*data), 1, f);

    free(data);

    bool close_ok = fclose(f) == 0;

    return written == 1 && close_ok;
}


/* -------------------- Load Chunk -------------------- */

/**
 * @brief Chunk Load Bin.
 * @param world World input used by this function.
 * @param out_chunk Out Chunk input used by this function.
 * @param startX StartX input used by this function.
 * @param startY StartY input used by this function.
 * @param startZ StartZ input used by this function.
 * @return static bool result.
 */
static bool chunk_load_bin(
    const World *world,
    Chank *out_chunk,
    int startX,
    int startY,
    int startZ
) {
    if (!world || !out_chunk)
        return false;

    char path[CHUNK_PATH_MAX];

    if (!chunk_bin_path(
        world,
        path,
        sizeof(path),
        startX,
        startY,
        startZ
    )) {
        return false;
    }

    FILE *f = fopen(path, "rb");

    if (!f)
        return false;

    ChunkDiskData *data = malloc(sizeof(ChunkDiskData));

    if (!data) {
        fclose(f);
        return false;
    }

    size_t read_ok = fread(data, sizeof(*data), 1, f);

    fclose(f);

    if (read_ok != 1) {
        free(data);
        return false;
    }

    /*
     * Make sure the file actually contains the requested chunk.
     */
    if (
        data->startX != startX ||
        data->startY != startY ||
        data->startZ != startZ
    ) {
        free(data);
        return false;
    }

    out_chunk->startX = data->startX;
    out_chunk->startY = data->startY;
    out_chunk->startZ = data->startZ;

    memcpy(
        out_chunk->blocks,
        data->blocks,
        sizeof(data->blocks)
    );

    free(data);

    return true;
}


/* -------------------- World -------------------- */

/**
 * @brief World Create.
 * @return World result.
 */
World world_create(void) {
    World world = {0};

    world.chunks = list_create(sizeof(Chank));

    snprintf(
        world.dir,
        sizeof(world.dir),
        "%s",
        DEFAULT_CHUNK_CACHE_DIR
    );

    return world;
}


/*
 * Set the directory used by this world's chunk cache.
 * Call this before starting the storage thread.
 */
/**
 * @brief World Set Directory.
 * @param world World input used by this function.
 * @param directory Directory input used by this function.
 * @return bool result.
 */
bool world_set_directory(World *world, const char *directory) {
    if (!world || !directory || !directory[0])
        return false;

    if (world->storage)
        return false;

    size_t length = strlen(directory);

    if (length >= sizeof(world->dir))
        return false;

    char old_dir[WORLD_DIR_MAX];

    memcpy(old_dir, world->dir, sizeof(old_dir));

    memcpy(world->dir, directory, length + 1);

    if (!ensure_cache_dir(world)) {
        memcpy(world->dir, old_dir, sizeof(world->dir));
        return false;
    }

    return true;
}


/**
 * @brief Appends a copy of a chunk to the world.
 * @param world World receiving the chunk; nothing happens if NULL.
 * @param chunk Chunk to copy; nothing happens if NULL.
 * @return void.
 */
void world_add_chunk(World *world, const Chank *chunk) {
    if (!world || !chunk)
        return;

    list_add(&world->chunks, chunk);
}


/**
 * @brief World Has Chunk At.
 * @param world World input used by this function.
 * @param startX StartX input used by this function.
 * @param startY StartY input used by this function.
 * @param startZ StartZ input used by this function.
 * @return bool result.
 */
bool world_has_chunk_at(
    const World *world,
    int startX,
    int startY,
    int startZ
) {
    if (!world)
        return false;

    bool found = false;

    list_read_lock(&world->chunks);

    for (size_t i = 0; i < world->chunks.count; i++) {
        const Chank *chunk =
            list_get_locked(&world->chunks, i);

        if (!chunk)
            continue;

        if (
            chunk->startX == startX &&
            chunk->startY == startY &&
            chunk->startZ == startZ
        ) {
            found = true;
            break;
        }
    }

    list_read_unlock(&world->chunks);

    return found;
}


/**
 * @brief Finds a block by world coordinates while the caller holds the chunk-list lock.
 * @param world World containing the loaded chunks.
 * @param x World-space X coordinate.
 * @param y World-space Y coordinate.
 * @param z World-space Z coordinate.
 * @return Pointer to the matching block, or NULL when no loaded chunk contains it.
 */
Block *world_get_block_at_locked(
    World *world,
    int x,
    int y,
    int z
) {
    if (!world)
        return NULL;

    for (size_t i = 0; i < world->chunks.count; i++) {
        Chank *chunk = (Chank *)list_get_locked(
            &world->chunks,
            i
        );

        if (!chunk)
            continue;

        int localX = x - chunk->startX;
        int localY = y - chunk->startY;
        int localZ = z - chunk->startZ;

        if (
            localX < 0 || localX >= CHANK_SIZE ||
            localY < 0 || localY >= CHANK_HIGHT ||
            localZ < 0 || localZ >= CHANK_SIZE
        ) {
            continue;
        }

        return &chunk->blocks[localX][localZ][localY];
    }

    return NULL;
}


/**
 * @brief World Set Block At.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param type Type input used by this function.
 * @return bool result.
 */
bool world_set_block_at(
    World *world,
    int x,
    int y,
    int z,
    BlockType type
) {
    if (!world)
        return false;

    bool changed = false;

    list_write_lock(&world->chunks);

    Block *block = world_get_block_at_locked(world, x, y, z);

    if (block) {
        block->type = type;
        block->size = (type == BLOCK_AIR) ? 0.0f : 1.0f;

        block->x = x;
        block->y = y;
        block->z = z;

        changed = true;
    }

    list_write_unlock(&world->chunks);

    return changed;
}


/* -------------------- Remove Distant Chunks -------------------- */

/**
 * @brief Storage Remove Distant Chunks.
 * @param world World input used by this function.
 * @param cam_cx Cam Cx input used by this function.
 * @param cam_cz Cam Cz input used by this function.
 * @param keep_radius Keep Radius input used by this function.
 * @return static void result.
 */
static void storage_remove_distant_chunks(
    World *world,
    int cam_cx,
    int cam_cz,
    int keep_radius
) {
    size_t i = 0;

    while (1) {
        Chank *snapshot = NULL;

        int startX;
        int startY;
        int startZ;

        bool distant = false;

        list_read_lock(&world->chunks);

        if (i >= world->chunks.count) {
            list_read_unlock(&world->chunks);
            break;
        }

        const Chank *chunk =
            list_get_locked(&world->chunks, i);

        if (!chunk) {
            list_read_unlock(&world->chunks);
            i++;
            continue;
        }

        startX = chunk->startX;
        startY = chunk->startY;
        startZ = chunk->startZ;

        int cx = floor_div_chunk((float)startX);
        int cz = floor_div_chunk((float)startZ);

        int dx = abs(cx - cam_cx);
        int dz = abs(cz - cam_cz);

        distant = dx > keep_radius || dz > keep_radius;

        if (distant) {
            snapshot = malloc(sizeof(Chank));

            if (snapshot)
                memcpy(snapshot, chunk, sizeof(Chank));
        }

        list_read_unlock(&world->chunks);

        if (!distant || !snapshot) {
            free(snapshot);
            i++;
            continue;
        }

        /*
         * Save the chunk to this world's directory.
         */
        bool saved = chunk_save_bin(world, snapshot);

        free(snapshot);

        if (!saved) {
            i++;
            continue;
        }

        /*
         * Remove the chunk from memory after it was saved.
         */
        bool removed = false;

        list_write_lock(&world->chunks);

        for (size_t j = 0; j < world->chunks.count; j++) {
            const Chank *current =
                list_get_locked(&world->chunks, j);

            if (!current)
                continue;

            if (
                current->startX == startX &&
                current->startY == startY &&
                current->startZ == startZ
            ) {
                removed = list_remove_locked(
                    &world->chunks,
                    j
                );

                break;
            }
        }

        list_write_unlock(&world->chunks);

        if (!removed)
            i++;
    }
}


/* -------------------- Update Chunks -------------------- */

/**
 * @brief Storage Update Chunks.
 * @param world World input used by this function.
 * @param cam_x Cam X input used by this function.
 * @param cam_z Cam Z input used by this function.
 * @param render_radius Render Radius input used by this function.
 * @param seed Seed input used by this function.
 * @param scale Scale input used by this function.
 * @param amplitude Amplitude input used by this function.
 * @return static void result.
 */
static void storage_update_chunks(
    World *world,
    float cam_x,
    float cam_z,
    int render_radius,
    int seed,
    int scale,
    float amplitude
) {
    if (!world || render_radius < 0)
        return;

    int cam_cx = floor_div_chunk(cam_x);
    int cam_cz = floor_div_chunk(cam_z);

    int keep_radius = render_radius + 1;

    /*
     * First, remove distant chunks.
     */
    storage_remove_distant_chunks(
        world,
        cam_cx,
        cam_cz,
        keep_radius
    );

    /*
     * Then, load or generate missing chunks.
     */
    for (int dz = -render_radius; dz <= render_radius; dz++) {
        for (int dx = -render_radius; dx <= render_radius; dx++) {
            int startX = (cam_cx + dx) * CHANK_SIZE;
            int startY = 0;
            int startZ = (cam_cz + dz) * CHANK_SIZE;

            if (world_has_chunk_at(
                world,
                startX,
                startY,
                startZ
            )) {
                continue;
            }

            Chank *chunk = malloc(sizeof(Chank));

            if (!chunk)
                continue;

            /*
             * Try this world's save directory first.
             * If the chunk does not exist, generate it.
             */
            if (!chunk_load_bin(
                world,
                chunk,
                startX,
                startY,
                startZ
            )) {
                chank_gen(
                    NULL,
                    chunk,
                    startX,
                    startY,
                    startZ,
                    seed,
                    scale,
                    amplitude
                );
            }

            world_add_chunk(world, chunk);

            free(chunk);
        }
    }
}


/* -------------------- Storage Thread -------------------- */

static void *storage_thread(void *arg) {
    StorageState *state = arg;

    while (1) {
        pthread_mutex_lock(&state->mutex);

        while (!state->stop && !state->pending) {
            pthread_cond_wait(
                &state->condition,
                &state->mutex
            );
        }

        if (state->stop) {
            pthread_mutex_unlock(&state->mutex);
            break;
        }

        float cam_x = state->cam_x;
        float cam_z = state->cam_z;

        int radius = state->render_radius;

        state->pending = false;
        state->busy = true;

        pthread_mutex_unlock(&state->mutex);

        storage_update_chunks(
            state->world,
            cam_x,
            cam_z,
            radius,
            state->seed,
            state->scale,
            state->amplitude
        );

        pthread_mutex_lock(&state->mutex);

        state->busy = false;

        pthread_cond_broadcast(&state->condition);

        pthread_mutex_unlock(&state->mutex);
    }

    return NULL;
}


/* -------------------- Start Storage -------------------- */

/**
 * @brief World Storage Start.
 * @param world World input used by this function.
 * @param seed Seed input used by this function.
 * @param scale Scale input used by this function.
 * @param amplitude Amplitude input used by this function.
 * @return bool result.
 */
bool world_storage_start(
    World *world,
    int seed,
    int scale,
    float amplitude
) {
    if (!world || !world->chunks.lock || !world->chunks.data)
        return false;

    StorageState *state = calloc(1, sizeof(StorageState));

    if (!state)
        return false;

    state->world = world;

    state->seed = seed;
    state->scale = scale;
    state->amplitude = amplitude;

    if (pthread_mutex_init(&state->mutex, NULL) != 0) {
        free(state);
        return false;
    }

    if (pthread_cond_init(&state->condition, NULL) != 0) {
        pthread_mutex_destroy(&state->mutex);
        free(state);
        return false;
    }

    world->storage = state;

    if (pthread_create(
        &state->thread,
        NULL,
        storage_thread,
        state
    ) != 0) {
        world->storage = NULL;

        pthread_cond_destroy(&state->condition);
        pthread_mutex_destroy(&state->mutex);

        free(state);

        return false;
    }

    return true;
}


/* -------------------- Request Update -------------------- */

/**
 * @brief World Storage Request Update.
 * @param world World input used by this function.
 * @param cam_x Cam X input used by this function.
 * @param cam_z Cam Z input used by this function.
 * @param render_radius Render Radius input used by this function.
 * @return void.
 */
void world_storage_request_update(
    World *world,
    float cam_x,
    float cam_z,
    int render_radius
) {
    if (!world || !world->storage || render_radius < 0)
        return;

    StorageState *state = world->storage;

    int cx = floor_div_chunk(cam_x);
    int cz = floor_div_chunk(cam_z);

    pthread_mutex_lock(&state->mutex);

    if (
        state->has_request &&
        state->last_chunk_x == cx &&
        state->last_chunk_z == cz &&
        state->last_radius == render_radius
    ) {
        pthread_mutex_unlock(&state->mutex);
        return;
    }

    state->cam_x = cam_x;
    state->cam_z = cam_z;
    state->render_radius = render_radius;

    state->last_chunk_x = cx;
    state->last_chunk_z = cz;
    state->last_radius = render_radius;

    state->has_request = true;
    state->pending = true;

    pthread_cond_signal(&state->condition);

    pthread_mutex_unlock(&state->mutex);
}


/* -------------------- Wait Until Idle -------------------- */

/**
 * @brief World Storage Wait.
 * @param world World input used by this function.
 * @return void.
 */
void world_storage_wait(World *world) {
    if (!world || !world->storage)
        return;

    StorageState *state = world->storage;

    pthread_mutex_lock(&state->mutex);

    while (state->pending || state->busy) {
        pthread_cond_wait(
            &state->condition,
            &state->mutex
        );
    }

    pthread_mutex_unlock(&state->mutex);
}


/* -------------------- Rendering -------------------- */

/**
 * @brief World Draw.
 * @param world World input used by this function.
 * @return void.
 */
void world_draw(const World *world) {
    if (!world)
        return;

    Frustum frustum = frustum_from_gl();

    block_reset_drawn_faces();

    list_read_lock(&world->chunks);

    for (size_t i = 0; i < world->chunks.count; i++) {
        const Chank *chunk =
            list_get_locked(&world->chunks, i);

        if (!chunk)
            continue;

        /* Skip chunks entirely outside the view; blocks are centered on integer coordinates. */
        if (!frustum_box_visible(
            &frustum,
            chunk->startX - 0.5f,
            chunk->startY - 0.5f,
            chunk->startZ - 0.5f,
            chunk->startX + CHANK_SIZE - 0.5f,
            chunk->startY + CHANK_HIGHT - 0.5f,
            chunk->startZ + CHANK_SIZE - 0.5f
        )) {
            continue;
        }

        for (int x = 0; x < CHANK_SIZE; x++) {
            for (int z = 0; z < CHANK_SIZE; z++) {
                for (int y = 0; y < CHANK_HIGHT; y++) {
                    block_drew(
                        world,
                        chunk->blocks,
                        x,
                        y,
                        z,
                        &frustum
                    );
                }
            }
        }
    }

    list_read_unlock(&world->chunks);
}


/**
 * @brief World Has Block At Locked.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @return bool result.
 */
bool world_has_block_at_locked(
    const World *world,
    int x,
    int y,
    int z
) {
    if (!world)
        return false;

    for (size_t i = 0; i < world->chunks.count; i++) {
        const Chank *chunk =
            list_get_locked(&world->chunks, i);

        if (!chunk)
            continue;

        int localX = x - chunk->startX;
        int localY = y - chunk->startY;
        int localZ = z - chunk->startZ;

        if (
            localX < 0 || localX >= CHANK_SIZE ||
            localZ < 0 || localZ >= CHANK_SIZE ||
            localY < 0 || localY >= CHANK_HIGHT
        ) {
            continue;
        }

        return chunk->blocks[localX][localZ][localY].size > 0.0f;
    }

    return false;
}


/* -------------------- Stop & Free -------------------- */

/**
 * @brief World Free.
 * @param world World input used by this function.
 * @return void.
 */
void world_free(World *world) {
    if (!world)
        return;

    /*
     * Stop the storage thread first.
     */
    if (world->storage) {
        StorageState *state = world->storage;

        pthread_mutex_lock(&state->mutex);

        state->stop = true;

        pthread_cond_broadcast(&state->condition);

        pthread_mutex_unlock(&state->mutex);

        pthread_join(state->thread, NULL);

        pthread_cond_destroy(&state->condition);
        pthread_mutex_destroy(&state->mutex);

        free(state);

        world->storage = NULL;
    }

    /*
     * Save all remaining chunks into this world's directory.
     */
    list_read_lock(&world->chunks);

    for (size_t i = 0; i < world->chunks.count; i++) {
        const Chank *chunk =
            list_get_locked(&world->chunks, i);

        if (chunk)
            chunk_save_bin(world, chunk);
    }

    list_read_unlock(&world->chunks);

    list_free(&world->chunks);
}
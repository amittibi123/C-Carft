#include "world.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>

#define CHUNK_CACHE_DIR "chunks_bin"

typedef struct {
    int startX;
    int startY;
    int startZ;
    Block blocks[CHANK_SIZE][CHANK_SIZE];
} ChunkDiskData;

static int floor_div_chunk(float pos) {
    return (int)floorf(pos / (float)CHANK_SIZE);
}

static void ensure_cache_dir(void) {
    struct stat st = {0};
    if (stat(CHUNK_CACHE_DIR, &st) == -1) {
        mkdir(CHUNK_CACHE_DIR, 0755);
    }
}

static void chunk_bin_path(char *buf, size_t size, int startX, int startY, int startZ) {
    snprintf(buf, size, "%s/chunk_%d_%d_%d.bin", CHUNK_CACHE_DIR, startX, startY, startZ);
}

static bool chunk_save_bin(const Chank *c) {
    if (!c) return false;
    ensure_cache_dir();

    char path[256];
    chunk_bin_path(path, sizeof(path), c->startX, c->startY, c->startZ);

    FILE *f = fopen(path, "wb");
    if (!f) return false;

    ChunkDiskData data;
    data.startX = c->startX;
    data.startY = c->startY;
    data.startZ = c->startZ;
    for (int x = 0; x < CHANK_SIZE; x++) {
        for (int z = 0; z < CHANK_SIZE; z++) {
            data.blocks[x][z] = c->blocks[x][z];
        }
    }

    size_t written = fwrite(&data, sizeof(ChunkDiskData), 1, f);
    fclose(f);
    return written == 1;
}

static bool chunk_load_bin(Chank *out_chunk, int startX, int startY, int startZ) {
    if (!out_chunk) return false;

    char path[256];
    chunk_bin_path(path, sizeof(path), startX, startY, startZ);

    FILE *f = fopen(path, "rb");
    if (!f) return false;

    ChunkDiskData data;
    size_t read_ok = fread(&data, sizeof(ChunkDiskData), 1, f);
    fclose(f);

    if (read_ok != 1) return false;

    *out_chunk = chank_gen(NULL, startX, startY, startZ, 42, 12, 8.0f);
    out_chunk->startX = data.startX;
    out_chunk->startY = data.startY;
    out_chunk->startZ = data.startZ;
    for (int x = 0; x < CHANK_SIZE; x++) {
        for (int z = 0; z < CHANK_SIZE; z++) {
            out_chunk->blocks[x][z] = data.blocks[x][z];
        }
    }
    return true;
}

World world_create(void) {
    World world;
    world.chunks = list_create(sizeof(Chank));
    ensure_cache_dir();
    return world;
}

void world_add_chunk(World *world, Chank chunk) {
    if (!world) return;
    list_add(&world->chunks, &chunk);
}

bool world_has_chunk_at(const World *world, int startX, int startY, int startZ) {
    if (!world) return false;

    for (size_t i = 0; i < world->chunks.count; i++) {
        const Chank *c = (const Chank *)list_get(&world->chunks, i);
        if (c && c->startX == startX && c->startY == startY && c->startZ == startZ) {
            return true;
        }
    }
    return false;
}

void world_update_chunks(World *world, float cam_x, float cam_z, int render_radius) {
    if (!world || render_radius < 0) return;

    int cam_cx = floor_div_chunk(cam_x);
    int cam_cz = floor_div_chunk(cam_z);
    // צ'אנקים שרחוקים יותר מ-render_radius + 1 יוצאים מה-RAM ונשמרים ל-.bin
    int keep_in_ram_radius = render_radius + 1;

    size_t i = 0;
    while (i < world->chunks.count) {
        const Chank *c = (const Chank *)list_get(&world->chunks, i);
        if (!c) {
            i++;
            continue;
        }

        int cx = floor_div_chunk((float)c->startX);
        int cz = floor_div_chunk((float)c->startZ);
        int dx = abs(cx - cam_cx);
        int dz = abs(cz - cam_cz);

        if (dx > keep_in_ram_radius || dz > keep_in_ram_radius) {
            chunk_save_bin(c);
            list_remove(&world->chunks, i);
        } else {
            i++;
        }
    }

    for (int dz = -render_radius; dz <= render_radius; dz++) {
        for (int dx = -render_radius; dx <= render_radius; dx++) {
            int startX = (cam_cx + dx) * CHANK_SIZE;
            int startY = 0;
            int startZ = (cam_cz + dz) * CHANK_SIZE;

            if (!world_has_chunk_at(world, startX, startY, startZ)) {
                Chank ch;
                if (!chunk_load_bin(&ch, startX, startY, startZ)) {
                    ch = chank_gen(&world->chunks, startX, startY, startZ, 42, 12, 8.0f);
                }
                world_add_chunk(world, ch);
            }
        }
    }
}

void world_draw(const World *world) {
    if (!world) return;

    block_reset_drawn_faces();

    for (size_t i = 0; i < world->chunks.count; i++) {
        const Chank *c = (const Chank *)list_get(&world->chunks, i);
        if (!c) continue;

        for (int x = 0; x < CHANK_SIZE; x++) {
            for (int z = 0; z < CHANK_SIZE; z++) {
                block_drew(c->blocks, x, z);
            }
        }
    }
}

void world_free(World *world) {
    if (!world) return;
    for (size_t i = 0; i < world->chunks.count; i++) {
        const Chank *c = (const Chank *)list_get(&world->chunks, i);
        if (c) {
            chunk_save_bin(c);
        }
    }
    list_free(&world->chunks);
}

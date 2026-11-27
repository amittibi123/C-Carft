#include "world.h"
#include <stddef.h>

World world_create(void) {
    World world;
    world.chunks = list_create(sizeof(Chank));
    return world;
}

void world_add_chunk(World *world, Chank chunk) {
    if (!world) return;
    list_add(&world->chunks, &chunk);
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
    list_free(&world->chunks);
}

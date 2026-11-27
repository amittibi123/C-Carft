#ifndef WORLD_H
#define WORLD_H

#include "list.h"
#include "block.h"
#include "chank.h"

typedef struct {
    List chunks;
} World;

World world_create(void);
void world_add_chunk(World *world, Chank chunk);
void world_draw(const World *world);
void world_free(World *world);

#endif

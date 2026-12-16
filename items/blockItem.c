#include "blockItem.h"

#include "../entities/player.h"
#include "../world.h"

#include <math.h>

static bool block_intersects_player(const Player *player, int x, int y, int z)
{
    if (!player)
        return true;

    const Entity *entity = &player->entity;

    const float blockHalf = 0.5f;
    const float playerHalfX = entity->width * 0.5f;
    const float playerHalfY = entity->height * 0.5f;
    const float playerHalfZ = entity->depth * 0.5f;

    return (
        fabsf(entity->x - (float)x) < playerHalfX + blockHalf &&
        fabsf(entity->y - (float)y) < playerHalfY + blockHalf &&
        fabsf(entity->z - (float)z) < playerHalfZ + blockHalf
    );
}

bool block_item_use(const Item *item, Player *player, World *world)
{
    if (!item || !player || !world)
        return false;

    const BlockItem *blockItem = (const BlockItem *)item;
    if (blockItem->blockType == BLOCK_AIR)
        return false;

    if (!player_raycast(player, world, 6.0f))
        return false;

    RaycastHit *hit = &player->raycast;
    int x = hit->previous_x;
    int y = hit->previous_y;
    int z = hit->previous_z;

    /* Plants, water and lava may be placed where the player stands. */
    if (block_type_is_collidable(blockItem->blockType) &&
        block_intersects_player(player, x, y, z))
        return false;

    return world_set_block_at(world, x, y, z, blockItem->blockType);
}

void block_item_attack(const Item *item, Player *player, World *world)
{
    /* Block breaking is handled by the world interaction in main for now. */
    (void)item;
    (void)player;
    (void)world;
}
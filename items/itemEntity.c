#include "itemEntity.h"

#include "itemObject.h"
#include "block.h"
#include "../world.h"

#include <SDL2/SDL_opengl.h>

ItemEntity item_entity_create(
    float x,
    float y,
    float z,
    ItemType itemType,
    unsigned int amount,
    const ItemObject *itemObject
)
{
    ItemEntity itemEntity = {
        .entity = entity_create(x, y, z, 0.35f, 0.35f, 0.35f),
        .itemType = itemType,
        .amount = amount,
        .rotationY = 0.0f,
        .model = item_object_get_model(itemObject, itemType)
    };

    itemEntity.entity.type = ENTITY_TYPE_ITEM;
    itemEntity.entity.useGravity = true;
    itemEntity.entity.yVelocity = 1.4f;
    return itemEntity;
}

void init_item_entity(EntityObject *entityObject)
{
    init_entity_type(
        entityObject,
        ENTITY_TYPE_ITEM,
        item_entity_update,
        entity_set_gravity,
        entity_enable_gravity,
        item_entity_draw
    );
}

void item_entity_update(void *ptr, const World *world, float dt)
{
    ItemEntity *itemEntity = ptr;

    if (!itemEntity || !itemEntity->entity.isActive)
        return;

    Entity *entity = &itemEntity->entity;

    if (entity->isGrounded) {
        Block *block = world_get_block_at_locked(
            world,
            entity->x,
            entity->y+1,
            entity->z
        );

        if (block && block->type != BLOCK_AIR) {
            entity->isGrounded = false;
        
            entity->yVelocity = 9.0f;
        }
    }

    entity_update(entity, world, dt);

    itemEntity->rotationY += 90.0f * dt;

    if (itemEntity->rotationY >= 360.0f)
        itemEntity->rotationY -= 360.0f;
}

void item_entity_draw(const void *ptr)
{
    const ItemEntity *itemEntity = ptr;
    if (!itemEntity || !itemEntity->entity.isActive)
        return;

    glPushMatrix();
    glTranslatef(itemEntity->entity.x, itemEntity->entity.y, itemEntity->entity.z);
    glRotatef(itemEntity->rotationY, 0.0f, 1.0f, 0.0f);
    block_draw_item(
        item_object_block_from_item(itemEntity->itemType),
        0.35f
    );
    glPopMatrix();
}
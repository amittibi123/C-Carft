#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>

typedef enum {
    ENTITY_TYPE_NONE = 0,
    ENTITY_TYPE_PLAYER,
    ENTITY_TYPE_ITEM,
    ENTITY_TYPE_AMOUNT
} EntityType;

typedef struct World World;

typedef struct {
    EntityType type;

    float x;
    float y;
    float z;

    float width;
    float height;
    float depth;

    float xVelocity;
    float yVelocity;
    float zVelocity;

    float gravity;
    bool useGravity;

    bool isGrounded;
    bool isActive;
} Entity;


/* Create */

Entity entity_create(
    float x,
    float y,
    float z,
    float width,
    float height,
    float depth
);


/* Update */

void entity_update(void *ptr, const World *world, float dt);


/* Physics */

void entity_apply_gravity(Entity *entity, float dt);
void entity_set_gravity(void *ptr, float gravity);
void entity_enable_gravity(void *ptr, bool enabled);


/* Render */

void entity_draw(const void *ptr);

#endif

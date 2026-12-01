#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>

typedef struct World World;

typedef struct {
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

void entity_update(Entity *entity, const World *world, float dt);


/* Physics */

void entity_apply_gravity(Entity *entity, float dt);
void entity_set_gravity(Entity *entity, float gravity);
void entity_enable_gravity(Entity *entity, bool enabled);


/* Render */

void entity_draw(const Entity *entity);

#endif

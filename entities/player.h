#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

#include "entity.h"
#include "camera.h"
#include "world.h"
#include "entityObject.h"

typedef struct World World;

typedef struct {
    bool hit;
    int x, y, z;
    int previous_x, previous_y, previous_z;
} RaycastHit;

typedef struct {
    Entity entity;
    Camera *camera;

    float movementSpeed;
    float jumpForce;

    bool isMoving;
    bool jumpWasPressed;

    RaycastHit raycast;
} Player;

void init_player(EntityObject *entityObject);

/* Create */

Player player_create(float x, float y, float z, Camera *cam);

/* Update */
//Inherited
void player_update(void *ptr, const World *world, float dt);


/* Movement */

void player_jump(Player *player);

void player_move(Player *player, float forward, float right);


/* Camera */

void player_update_camera(Player *player);
Block *player_raycast(
    Player *player,
    const World *world,
    float max_distance
);
Block *world_get_block_at_locked(
    World *world,
    int x,
    int y,
    int z
);
/* Raycast */



/* Render */
//Inherited
void player_draw(const void *ptr);

#endif

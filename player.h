#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

#include "entity.h"
#include "camera.h"

typedef struct World World;

typedef struct {
    Entity entity;
    Camera *camera;

    float movementSpeed;
    float jumpForce;

    bool isMoving;
    bool jumpWasPressed;
} Player;


/* Create */

Player player_create(
    float x,
    float y,
    float z,
    Camera *cam
);


/* Update */

void player_update(
    Player *player,
    const World *world,
    float dt
);


/* Movement */

void player_jump(Player *player);

void player_move(
    Player *player,
    float forward,
    float right
);


/* Camera */

void player_update_camera(Player *player);


/* Render */

void player_draw(Player *player);

#endif

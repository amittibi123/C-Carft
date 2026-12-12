#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

#include "entity.h"
#include "../block.h"
#include "camera.h"
#include "world.h"
#include "entityObject.h"

typedef struct {
    bool hit;
    int x, y, z;
    int previous_x, previous_y, previous_z;
    BlockType blockType;
} RaycastHit;

typedef struct Player {
    Entity entity; /* Keep first: Player* can be passed through Entity*. */
    Camera *camera;

    float movementSpeed;
    float jumpForce;

    bool isMoving;
    bool jumpWasPressed;
    bool controlsEnabled;

    RaycastHit raycast;
} Player;

void init_player(EntityObject *entityObject);
Player player_create(float x, float y, float z, Camera *cam);
void player_update(void *ptr, const World *world, float dt);
void player_jump(Player *player);
void player_move(Player *player, float forward, float right);
void player_update_camera(Player *player);
bool player_raycast(Player *player, const World *world, float max_distance);
void player_set_controls_enabled(Player *player, bool enabled);
void player_draw(const void *ptr);

#endif

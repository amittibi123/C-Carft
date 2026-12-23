#ifndef ITEM_OBJECT_H
#define ITEM_OBJECT_H

#include <SDL2/SDL_opengl.h>
#include <stdbool.h>

#include "item.h"
#include "blockItem.h"
#include "../model/model.h"
#include "tools/toolObject.h"

/* Block damage per second with an empty hand */
#define HAND_DAMAGE 5.0f

struct Player;
struct World;

typedef bool (*ItemUseFunction)(const Item *, struct Player *, struct World *);
typedef void (*ItemAttackFunction)(const Item *, struct Player *, struct World *,
                                   const struct ItemObject *, List *);

typedef struct ItemObject {
    Item *items[ITEM_TYPE_AMOUNT];
    BlockItem blockItems[ITEM_TYPE_AMOUNT];
    ToolObject tools;

    ItemUseFunction use[ITEM_TYPE_AMOUNT];
    ItemAttackFunction attack[ITEM_TYPE_AMOUNT];

    /* Block damage per second. Index ITEM_TYPE_NONE is the empty hand. */
    float damage[ITEM_TYPE_AMOUNT];

    GLuint inventoryTextures[ITEM_TYPE_AMOUNT];
    Model models[ITEM_TYPE_AMOUNT];
} ItemObject;

bool item_object_init(ItemObject *object);
bool item_object_register(
    ItemObject *object,
    Item *item,
    ItemUseFunction useFunction,
    ItemAttackFunction attackFunction
);
void item_object_free(ItemObject *object);

bool item_object_use(ItemObject *object, ItemType type, struct Player *player, struct World *world);
void item_object_attack(ItemObject *object, ItemType type, struct Player *player,
                        struct World *world, List *drops);
float item_object_get_damage(const ItemObject *object, ItemType type, BlockType block);

ItemType item_object_item_from_block(BlockType blockType);
BlockType item_object_block_from_item(ItemType itemType);
const Model *item_object_get_model(const ItemObject *object, ItemType type);
GLuint item_object_get_icon(const ItemObject *object, ItemType type);
void item_object_get_icon_color(ItemType type, float *red, float *green, float *blue);

#endif

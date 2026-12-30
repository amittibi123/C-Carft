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

/**
 * Callback signature for using an item.
 * @param item Item instance being used.
 * @param player Player performing the action.
 * @param world World containing the interaction.
 * @return true when the use action succeeds; otherwise false.
 */
typedef bool (*ItemUseFunction)(const Item *, struct Player *, struct World *);
/**
 * Callback signature for an item's attack action.
 * @param item Item instance performing the attack, or NULL for the empty hand.
 * @param player Player performing the attack.
 * @param world World containing the target block.
 * @param object Item registry used to create drops and access item data.
 * @param drops List that receives dropped item entities.
 * @return void.
 */
typedef void (*ItemAttackFunction)(const Item *, struct Player *, struct World *,
                                   const struct ItemObject *, List *);

/** Owns item instances, callbacks, damage values, models, and inventory textures. */
typedef struct ItemObject {
    Item *items[ITEM_TYPE_AMOUNT]; /**< Item instance indexed by ItemType. */
    BlockItem blockItems[ITEM_TYPE_AMOUNT]; /**< Storage for placeable block-item instances. */
    ToolObject tools; /**< Storage for the wooden and stone tool instances. */
    Item stick; /**< Stick crafting material. */

    ItemUseFunction use[ITEM_TYPE_AMOUNT]; /**< Use callback for each item type. */
    ItemAttackFunction attack[ITEM_TYPE_AMOUNT]; /**< Attack callback for each item type. */

    /* Block damage per second. Index ITEM_TYPE_NONE is the empty hand. */
    float damage[ITEM_TYPE_AMOUNT]; /**< Default block damage per second for each item type. */

    GLuint inventoryTextures[ITEM_TYPE_AMOUNT]; /**< OpenGL inventory icon texture for each item type. */
    Model models[ITEM_TYPE_AMOUNT]; /**< World model for each item type. */
} ItemObject;

/**
 * Initializes item storage, block-item models and icons, and all tool instances.
 * @param object Item registry that owns item data, models, and callbacks.
 * @return The result or value produced by the operation.
 */
bool item_object_init(ItemObject *object);
/**
 * Stores an item and its use and attack callbacks in the item registry.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param item Item being inspected or used.
 * @param useFunction Callback invoked when the item is used.
 * @param attackFunction Callback invoked when the item attacks.
 * @return The result or value produced by the operation.
 */
bool item_object_register(
    ItemObject *object,
    Item *item,
    ItemUseFunction useFunction,
    ItemAttackFunction attackFunction
);
/**
 * Releases item models and inventory textures owned by the item registry.
 * @param object Item registry that owns item data, models, and callbacks.
 * @return void.
 */
void item_object_free(ItemObject *object);

/**
 * Runs the registered use callback for a valid item type.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param type Item type to create, validate, or look up.
 * @param player Player performing the interaction.
 * @param world World in which the interaction takes place.
 * @return The result or value produced by the operation.
 */
bool item_object_use(ItemObject *object, ItemType type, struct Player *player, struct World *world);
/**
 * Runs the registered attack callback for a valid item type.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param type Item type to create, validate, or look up.
 * @param player Player performing the interaction.
 * @param world World in which the interaction takes place.
 * @param drops List that receives dropped item entities.
 * @return void.
 */
void item_object_attack(ItemObject *object, ItemType type, struct Player *player,
                        struct World *world, List *drops);
/**
 * Returns the damage for an item, applying tool effectiveness rules when the item is a tool.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param type Item type to create, validate, or look up.
 * @param block Block type being tested or damaged.
 * @return The result or value produced by the operation.
 */
float item_object_get_damage(const ItemObject *object, ItemType type, BlockType block);

/**
 * Converts a non-air block type to its matching item type.
 * @param blockType Value used by item object item from block.
 * @return The result or value produced by the operation.
 */
ItemType item_object_item_from_block(BlockType blockType);
/**
 * Converts a block item type to its block type; non-block items map to air.
 * @param itemType Type of item represented by the entity.
 * @return The result or value produced by the operation.
 */
BlockType item_object_block_from_item(ItemType itemType);
const Model *item_object_get_model(const ItemObject *object, ItemType type);
/**
 * Returns the inventory texture handle associated with a valid item type.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param type Item type to create, validate, or look up.
 * @return The result or value produced by the operation.
 */
GLuint item_object_get_icon(const ItemObject *object, ItemType type);
/**
 * Writes the average icon color for an item type to the supplied output values.
 * @param type Item type to create, validate, or look up.
 * @param red Output pointer for the red color component.
 * @param green Output pointer for the green color component.
 * @param blue Output pointer for the blue color component.
 * @return void.
 */
void item_object_get_icon_color(ItemType type, float *red, float *green, float *blue);

#endif

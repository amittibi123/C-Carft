#include "itemObject.h"

#include "blockItem.h"
#include "itemIcon.h"
#include "../textures.h"

#include <string.h>
#include <stdio.h>

/* Block items come first and match BlockType. Tools come after them. */
_Static_assert(
    (int)ITEM_TYPE_PICKAXE == (int)BLOCK_TYPE_COUNT,
    "Block items must match BlockType, with tools after them"
);

/* Average color of each icon, filled by item_object_init. */
static float item_colors[ITEM_TYPE_AMOUNT][3];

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
)
{
    if (!object || !item || item->type <= ITEM_TYPE_NONE || item->type >= ITEM_TYPE_AMOUNT)
        return false;

    object->items[item->type] = item;
    object->use[item->type] = useFunction;
    object->attack[item->type] = attackFunction;
    return true;
}

/**
 * @brief Registers the stick, a material with no use action.
 * @param object Item registry that receives the item.
 * @return true on success, otherwise false.
 */
static bool register_stick(ItemObject *object)
{
    static const char *const stick_art[ITEM_ICON_SIZE] = {
        "................", "................", "...........SS...", "..........SSS...",
        ".........SSS....", "........SSS.....", ".......SSS......", "......SSS.......",
        ".....SSS........", "....SSS.........", "...SSS..........", "..SSS...........",
        "..SS............", "................", "................", "................"
    };
    static const uint8_t noHead[3] = {0, 0, 0};

    object->stick = item_create(ITEM_TYPE_STICK);

    /* NULL use = right click does nothing. */
    if (!item_object_register(object, &object->stick, NULL, item_attack))
        return false;

    object->inventoryTextures[ITEM_TYPE_STICK] = item_icon_create(stick_art, noHead);
    return true;
}

/**
 * Initializes item storage, block-item models and icons, and all tool instances.
 * @param object Item registry that owns item data, models, and callbacks.
 * @return The result or value produced by the operation.
 */
bool item_object_init(ItemObject *object)
{
    if (!object)
        return false;

    memset(object, 0, sizeof(*object));

    /* Every item hits like a hand. Change single items here, e.g. tools. */
    for (int i = 0; i < ITEM_TYPE_AMOUNT; i++)
        object->damage[i] = HAND_DAMAGE;

    /* The empty hand is not registered below, so set its attack here */
    object->attack[ITEM_TYPE_NONE] = item_attack;

    if (!block_textures_create_icons(
        object->inventoryTextures,
        item_colors,
        BLOCK_TYPE_COUNT
    )) {
        fprintf(stderr, "Item icons unavailable, using white.\n");

        for (int i = 1; i < BLOCK_TYPE_COUNT; i++)
            item_colors[i][0] = item_colors[i][1] = item_colors[i][2] = 1.0f;
    }

    for (int i = 1; i < BLOCK_TYPE_COUNT; i++) {
        object->blockItems[i].item.type = (ItemType)i;
        object->blockItems[i].blockType = (BlockType)i;

        if (!item_object_register(
            object,
            &object->blockItems[i].item,
            block_item_use,
            item_attack
        )) {
            item_object_free(object);
            return false;
        }

        ModelBlockInfo modelBlock = {
            .scaleX = 0.45f,
            .scaleY = 0.45f,
            .scaleZ = 0.45f,
            .red = item_colors[i][0],
            .green = item_colors[i][1],
            .blue = item_colors[i][2],
            .alpha = 1.0f,
            .texturePath = NULL
        };

        if (!model_create(&object->models[i], &modelBlock, 1)) {
            item_object_free(object);
            return false;
        }
    }

    if (!tool_object_init(&object->tools, object) || !register_stick(object)) {
        item_object_free(object);
        return false;
    }

    for (int i = BLOCK_TYPE_COUNT; i < ITEM_TYPE_AMOUNT; i++)
        item_colors[i][0] = item_colors[i][1] = item_colors[i][2] = 1.0f;

    return true;
}

/**
 * Releases item models and inventory textures owned by the item registry.
 * @param object Item registry that owns item data, models, and callbacks.
 * @return void.
 */
void item_object_free(ItemObject *object)
{
    if (!object)
        return;

    for (int i = 1; i < ITEM_TYPE_AMOUNT; i++) {
        model_destroy(&object->models[i]);
        model_texture_free(object->inventoryTextures[i]);
        object->inventoryTextures[i] = 0;
    }
}

/**
 * Runs the registered use callback for a valid item type.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param type Item type to create, validate, or look up.
 * @param player Player performing the interaction.
 * @param world World in which the interaction takes place.
 * @return The result or value produced by the operation.
 */
bool item_object_use(ItemObject *object, ItemType type, struct Player *player, struct World *world)
{
    if (!object || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT || !object->use[type])
        return false;

    if (!object->items[type])
        return false;

    return object->use[type](object->items[type], player, world);
}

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
                        struct World *world, List *drops)
{
    if (!object || type < ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT || !object->attack[type])
        return;

    object->attack[type](object->items[type], player, world, object, drops);
}

/**
 * Returns the damage for an item, applying tool effectiveness rules when the item is a tool.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param type Item type to create, validate, or look up.
 * @param block Block type being tested or damaged.
 * @return The result or value produced by the operation.
 */
float item_object_get_damage(const ItemObject *object, ItemType type, BlockType block)
{
    if (!object || type < ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        return HAND_DAMAGE;

    /* Downcast: Item -> Tool, safe because Item is Tool's first field */
    if (item_type_is_tool(type) && object->items[type])
        return tool_get_damage((const Tool *)object->items[type], block, HAND_DAMAGE);

    return object->damage[type];
}

/**
 * Converts a non-air block type to its matching item type.
 * @param blockType Value used by item object item from block.
 * @return The result or value produced by the operation.
 */
ItemType item_object_item_from_block(BlockType blockType)
{
    if (blockType <= BLOCK_AIR || blockType >= BLOCK_TYPE_COUNT)
        return ITEM_TYPE_NONE;

    return (ItemType)blockType;
}

/**
 * Converts a block item type to its block type; non-block items map to air.
 * @param itemType Type of item represented by the entity.
 * @return The result or value produced by the operation.
 */
BlockType item_object_block_from_item(ItemType itemType)
{
    if (itemType <= ITEM_TYPE_NONE || (int)itemType >= (int)BLOCK_TYPE_COUNT)
        return BLOCK_AIR;   /* tools are not blocks */

    return (BlockType)itemType;
}

const Model *item_object_get_model(const ItemObject *object, ItemType type)
{
    if (!object || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        return NULL;
    return &object->models[type];
}

/**
 * Returns the inventory texture handle associated with a valid item type.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param type Item type to create, validate, or look up.
 * @return The result or value produced by the operation.
 */
GLuint item_object_get_icon(const ItemObject *object, ItemType type)
{
    if (!object || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        return 0;
    return object->inventoryTextures[type];
}

/**
 * Writes the average icon color for an item type to the supplied output values.
 * @param type Item type to create, validate, or look up.
 * @param red Output pointer for the red color component.
 * @param green Output pointer for the green color component.
 * @param blue Output pointer for the blue color component.
 * @return void.
 */
void item_object_get_icon_color(ItemType type, float *red, float *green, float *blue)
{
    if (type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT) {
        if (red) *red = 1.0f;
        if (green) *green = 1.0f;
        if (blue) *blue = 1.0f;
        return;
    }

    if (red) *red = item_colors[type][0];
    if (green) *green = item_colors[type][1];
    if (blue) *blue = item_colors[type][2];
}

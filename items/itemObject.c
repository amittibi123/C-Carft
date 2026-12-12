#include "itemObject.h"

#include "blockItem.h"

#include <string.h>
#include <stdio.h>

static const char *item_icon_paths[ITEM_TYPE_AMOUNT] = {
    NULL, /* NONE */
    NULL, /* GRASS BLOCK: add image path when assets are selected */
    NULL, /* DIRT BLOCK */
    NULL, /* STONE BLOCK */
    NULL  /* SAND BLOCK */
};

static const char *item_model_paths[ITEM_TYPE_AMOUNT] = {
    NULL,
    NULL, /* GRASS BLOCK model texture */
    NULL, /* DIRT BLOCK model texture */
    NULL, /* STONE BLOCK model texture */
    NULL  /* SAND BLOCK model texture */
};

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

bool item_object_init(ItemObject *object)
{
    if (!object)
        return false;

    memset(object, 0, sizeof(*object));

    const BlockType blockTypes[ITEM_TYPE_AMOUNT] = {
        BLOCK_AIR,
        BLOCK_GRASS,
        BLOCK_DIRT,
        BLOCK_STONE,
        BLOCK_SAND
    };

    const float colors[ITEM_TYPE_AMOUNT][3] = {
        {0.0f, 0.0f, 0.0f},
        {0.30f, 0.68f, 0.20f},
        {0.48f, 0.29f, 0.15f},
        {0.55f, 0.57f, 0.60f},
        {0.83f, 0.75f, 0.48f}
    };

    for (int i = 1; i < ITEM_TYPE_AMOUNT; i++) {
        object->blockItems[i].item.type = (ItemType)i;
        object->blockItems[i].blockType = blockTypes[i];

        if (!item_object_register(
            object,
            &object->blockItems[i].item,
            block_item_use,
            block_item_attack
        )) {
            item_object_free(object);
            return false;
        }

        ModelBlockInfo modelBlock = {
            .scaleX = 0.45f,
            .scaleY = 0.45f,
            .scaleZ = 0.45f,
            .red = colors[i][0],
            .green = colors[i][1],
            .blue = colors[i][2],
            .alpha = 1.0f,
            .texturePath = item_model_paths[i]
        };

        if (!model_create(&object->models[i], &modelBlock, 1)) {
            item_object_free(object);
            return false;
        }

        if (item_icon_paths[i]) {
            object->inventoryTextures[i] = model_texture_load(item_icon_paths[i]);
            if (object->inventoryTextures[i] == 0)
                fprintf(stderr, "Using fallback color for item icon '%s'.\n", item_icon_paths[i]);
        }
    }

    return true;
}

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

bool item_object_use(ItemObject *object, ItemType type, struct Player *player, struct World *world)
{
    if (!object || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT || !object->use[type])
        return false;

    if (!object->items[type])
        return false;

    return object->use[type](object->items[type], player, world);
}

void item_object_attack(ItemObject *object, ItemType type, struct Player *player, struct World *world)
{
    if (!object || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT || !object->attack[type])
        return;

    if (object->items[type])
        object->attack[type](object->items[type], player, world);
}

ItemType item_object_item_from_block(BlockType blockType)
{
    switch (blockType) {
        case BLOCK_GRASS: return ITEM_TYPE_GRASS_BLOCK;
        case BLOCK_DIRT: return ITEM_TYPE_DIRT_BLOCK;
        case BLOCK_STONE: return ITEM_TYPE_STONE_BLOCK;
        case BLOCK_SAND: return ITEM_TYPE_SAND_BLOCK;
        case BLOCK_AIR:
        default: return ITEM_TYPE_NONE;
    }
}

BlockType item_object_block_from_item(ItemType itemType)
{
    switch (itemType) {
        case ITEM_TYPE_GRASS_BLOCK: return BLOCK_GRASS;
        case ITEM_TYPE_DIRT_BLOCK: return BLOCK_DIRT;
        case ITEM_TYPE_STONE_BLOCK: return BLOCK_STONE;
        case ITEM_TYPE_SAND_BLOCK: return BLOCK_SAND;
        case ITEM_TYPE_NONE:
        case ITEM_TYPE_AMOUNT:
        default: return BLOCK_AIR;
    }
}

const Model *item_object_get_model(const ItemObject *object, ItemType type)
{
    if (!object || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        return NULL;
    return &object->models[type];
}

GLuint item_object_get_icon(const ItemObject *object, ItemType type)
{
    if (!object || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        return 0;
    return object->inventoryTextures[type];
}

void item_object_get_icon_color(ItemType type, float *red, float *green, float *blue)
{
    static const float colors[ITEM_TYPE_AMOUNT][3] = {
        {0.0f, 0.0f, 0.0f},
        {0.30f, 0.68f, 0.20f},
        {0.48f, 0.29f, 0.15f},
        {0.55f, 0.57f, 0.60f},
        {0.83f, 0.75f, 0.48f}
    };

    if (type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT) {
        if (red) *red = 1.0f;
        if (green) *green = 1.0f;
        if (blue) *blue = 1.0f;
        return;
    }

    if (red) *red = colors[type][0];
    if (green) *green = colors[type][1];
    if (blue) *blue = colors[type][2];
}

#include "toolObject.h"
#include "../itemObject.h"
#include "../itemIcon.h"

#include <SDL2/SDL_opengl.h>
#include <stdint.h>

#define ICON_SIZE ITEM_ICON_SIZE

/* Head colors of the two tool materials */
static const uint8_t wood_head[3] = {190, 140, 75};
static const uint8_t stone_head[3] = {165, 168, 175};

/* '.' = transparent, 'H' = head, 'S' = stick */
static const char *const pickaxe_art[ICON_SIZE] = {
    "................", "....HHHHHHH.....", "...HHHHHHHHHH...", "..........HHHH..",
    ".........SSHHH..", "........SSS.HHH.", ".......SSS..HHH.", "......SSS....HH.",
    ".....SSS.....HH.", "....SSS......H..", "...SSS..........", "..SSS...........",
    ".SSS............", ".SS.............", "................", "................"
};

static const char *const axe_art[ICON_SIZE] = {
    "................", "........HH......", ".......HHHH.....", "......HHHHHH....",
    ".....HHHHHSHH...", "......HHHSSHHH..", ".......HSSSHHH..", ".......SSS.HH...",
    "......SSS.......", ".....SSS........", "....SSS.........", "...SSS..........",
    "..SSS...........", ".SSS............", ".SS.............", "................"
};

static const char *const shovel_art[ICON_SIZE] = {
    "................", "..........HHH...", ".........HHHHH..", "........HHHHHH..",
    "........HHHHHH..", ".........SHHH...", "........SSSH....", ".......SSS......",
    "......SSS.......", ".....SSS........", "....SSS.........", "...SSS..........",
    "..SSS...........", ".SSS............", ".SS.............", "................"
};

/**
 * Registers a tool's Item base and attack callback, then creates its inventory icon.
 * @param object Item registry that receives the tool.
 * @param tool Tool instance to register.
 * @param art 16-by-16 ASCII representation of the tool icon.
 * @param headColor RGB color of the tool head.
 * @return The value produced by the operation.
 */
static bool register_tool(ItemObject *object, Tool *tool,
                          const char *const art[ICON_SIZE], const uint8_t headColor[3])
{
    /* Upcast: Tool -> Item. NULL use = right click does nothing. */
    if (!item_object_register(object, &tool->base, NULL, item_attack))
        return false;

    object->inventoryTextures[tool->base.type] = item_icon_create(art, headColor);
    return true;
}

/**
 * Initializes and registers the pickaxe, axe, and shovel instances.
 * @param tools Storage for the concrete tool instances.
 * @param object Item registry that receives the tool.
 * @return The value produced by the operation.
 */
bool tool_object_init(ToolObject *tools, ItemObject *object)
{
    if (!tools || !object)
        return false;

    pickaxe_init(&tools->pickaxe);
    axe_init(&tools->axe);
    shovel_init(&tools->shovel);
    stone_pickaxe_init(&tools->stonePickaxe);
    stone_axe_init(&tools->stoneAxe);
    stone_shovel_init(&tools->stoneShovel);

    return register_tool(object, &tools->pickaxe.base, pickaxe_art, wood_head) &&
           register_tool(object, &tools->axe.base, axe_art, wood_head) &&
           register_tool(object, &tools->shovel.base, shovel_art, wood_head) &&
           register_tool(object, &tools->stonePickaxe.base, pickaxe_art, stone_head) &&
           register_tool(object, &tools->stoneAxe.base, axe_art, stone_head) &&
           register_tool(object, &tools->stoneShovel.base, shovel_art, stone_head);
}

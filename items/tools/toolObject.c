#include "toolObject.h"
#include "../itemObject.h"

#include <SDL2/SDL_opengl.h>
#include <stdint.h>

#define ICON_SIZE 16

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
 * Creates an OpenGL texture from the supplied 16-by-16 ASCII art and returns its handle.
 * @param art 16-by-16 ASCII representation of the tool icon.
 * @return The value produced by the operation.
 */
static GLuint create_icon(const char *const art[ICON_SIZE])
{
    uint8_t pixels[ICON_SIZE][ICON_SIZE][4] = {0};
    GLuint texture = 0;

    for (int y = 0; y < ICON_SIZE; y++) {
        /* OpenGL rows go from the bottom up */
        const char *row = art[ICON_SIZE - 1 - y];

        for (int x = 0; x < ICON_SIZE; x++) {
            if (row[x] == '.')
                continue;

            bool head = row[x] == 'H';
            pixels[y][x][0] = head ? 180 : 140;
            pixels[y][x][1] = head ? 185 : 95;
            pixels[y][x][2] = head ? 195 : 45;
            pixels[y][x][3] = 255;
        }
    }

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ICON_SIZE, ICON_SIZE, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

/**
 * Registers a tool's Item base and attack callback, then creates its inventory icon.
 * @param object Item registry that receives the tool.
 * @param tool Tool instance to register.
 * @param art 16-by-16 ASCII representation of the tool icon.
 * @return The value produced by the operation.
 */
static bool register_tool(ItemObject *object, Tool *tool,
                          const char *const art[ICON_SIZE])
{
    /* Upcast: Tool -> Item. NULL use = right click does nothing. */
    if (!item_object_register(object, &tool->base, NULL, item_attack))
        return false;

    object->inventoryTextures[tool->base.type] = create_icon(art);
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

    return register_tool(object, &tools->pickaxe.base, pickaxe_art) &&
           register_tool(object, &tools->axe.base, axe_art) &&
           register_tool(object, &tools->shovel.base, shovel_art);
}

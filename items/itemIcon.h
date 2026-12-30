#ifndef ITEM_ICON_H
#define ITEM_ICON_H

#include <SDL2/SDL_opengl.h>
#include <stdint.h>

#define ITEM_ICON_SIZE 16

/**
 * @brief Creates an icon texture from 16x16 ASCII art.
 * @param art Rows of the icon from top to bottom: '.' is transparent,
 *            'H' uses the head color, any other character is wood.
 * @param headColor RGB color of the 'H' pixels.
 * @return The OpenGL texture handle; the caller owns it.
 */
GLuint item_icon_create(const char *const art[ITEM_ICON_SIZE], const uint8_t headColor[3]);

#endif

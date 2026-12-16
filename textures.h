#ifndef TEXTURES_H
#define TEXTURES_H

#include <SDL2/SDL_opengl.h>
#include <stdbool.h>

bool block_textures_init(void);

void block_textures_bind(void);
void block_textures_unbind(void);

void block_textures_free(void);

/*
 * Creates one icon texture and one average color per block type.
 * Index = BlockType. Index 0 (air) is left untouched.
 * The caller owns the textures.
 */
bool block_textures_create_icons(
    GLuint icons[],
    float colors[][3],
    int count
);

#endif
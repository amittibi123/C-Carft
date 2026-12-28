#ifndef TEXTURES_H
#define TEXTURES_H

#include <SDL2/SDL_opengl.h>
#include <stdbool.h>

/**
 * @brief Initializes the shared block texture atlas.
 * @return true if the atlas is ready, otherwise false.
 */
bool block_textures_init(void);

/**
 * @brief Binds the atlas texture and enables the required texture state.
 * @return void.
 */
void block_textures_bind(void);
/**
 * @brief Unbinds the atlas and disables texture state.
 * @return void.
 */
void block_textures_unbind(void);

/**
 * @brief Deletes the atlas texture and resets its handle.
 * @return void.
 */
void block_textures_free(void);

/*
 * Creates one icon texture and one average color per block type.
 * Index = BlockType. Index 0 (air) is left untouched.
 * The caller owns the textures.
 */
/**
 * @brief Creates per-block icon textures and average RGB colors.
 * @param icons Output texture-handle array indexed by BlockType.
 * @param colors Output RGB array indexed by BlockType.
 * @param count Number of block entries to process.
 * @return true on success, otherwise false.
 */
bool block_textures_create_icons(
    GLuint icons[],
    float colors[][3],
    int count
);

#endif
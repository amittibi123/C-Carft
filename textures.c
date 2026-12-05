#include "textures.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_opengl.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* -------------------- Constants -------------------- */

#define ATLAS_PATH "textures/atlas.png"

#define ATLAS_WIDTH 64
#define ATLAS_HEIGHT 16


/* -------------------- Texture -------------------- */

static GLuint atlas_texture = 0;


/* -------------------- Image Loading -------------------- */

static bool load_atlas_pixels(
    unsigned char **out_pixels
)
{
    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {

        fprintf(
            stderr,
            "SDL_image initialization failed: %s\n",
            IMG_GetError()
        );

        IMG_Quit();

        return false;
    }


    /* -------------------- Load PNG -------------------- */

    SDL_Surface *loaded = IMG_Load(ATLAS_PATH);

    IMG_Quit();


    if (!loaded) {

        fprintf(
            stderr,
            "Failed to load %s: %s\n",
            ATLAS_PATH,
            IMG_GetError()
        );

        return false;
    }


    /* -------------------- Validate Dimensions -------------------- */

    if (
        loaded->w != ATLAS_WIDTH ||
        loaded->h != ATLAS_HEIGHT
    ) {

        fprintf(
            stderr,
            "Invalid atlas dimensions: %dx%d\n"
            "Expected: %dx%d\n",
            loaded->w,
            loaded->h,
            ATLAS_WIDTH,
            ATLAS_HEIGHT
        );

        SDL_FreeSurface(loaded);

        return false;
    }


    /* -------------------- Convert to RGBA -------------------- */

    SDL_Surface *rgba = SDL_ConvertSurfaceFormat(
        loaded,
        SDL_PIXELFORMAT_RGBA32,
        0
    );

    SDL_FreeSurface(loaded);


    if (!rgba) {

        fprintf(
            stderr,
            "Failed to convert atlas: %s\n",
            SDL_GetError()
        );

        return false;
    }


    /* -------------------- Allocate Pixels -------------------- */

    const size_t row_size = ATLAS_WIDTH * 4;

    const size_t image_size =
        row_size * ATLAS_HEIGHT;


    unsigned char *pixels = malloc(image_size);

    if (!pixels) {

        fprintf(
            stderr,
            "Failed to allocate atlas pixels.\n"
        );

        SDL_FreeSurface(rgba);

        return false;
    }


    /* -------------------- Copy Pixels -------------------- */

    /*
     * SDL images are stored from top to bottom.
     *
     * OpenGL expects the first uploaded row
     * to represent the bottom of the texture.
     *
     * Therefore, we reverse the rows.
     */

    for (int y = 0; y < ATLAS_HEIGHT; y++) {

        int source_y = ATLAS_HEIGHT - 1 - y;

        const unsigned char *source =
            (const unsigned char *)rgba->pixels +
            source_y * rgba->pitch;

        unsigned char *destination =
            pixels + y * row_size;

        memcpy(
            destination,
            source,
            row_size
        );
    }


    SDL_FreeSurface(rgba);

    *out_pixels = pixels;

    return true;
}


/* -------------------- Initialization -------------------- */

bool block_textures_init(void)
{
    if (atlas_texture != 0)
        return true;


    unsigned char *pixels = NULL;


    if (!load_atlas_pixels(&pixels))
        return false;


    /* -------------------- Create OpenGL Texture -------------------- */

    glGenTextures(
        1,
        &atlas_texture
    );


    if (atlas_texture == 0) {

        fprintf(
            stderr,
            "Failed to create OpenGL texture.\n"
        );

        free(pixels);

        return false;
    }


    glBindTexture(
        GL_TEXTURE_2D,
        atlas_texture
    );


    /* -------------------- Filtering -------------------- */

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_NEAREST
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_NEAREST
    );


    /* -------------------- Wrapping -------------------- */

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );


    /* -------------------- Upload -------------------- */

    GLint old_alignment = 4;

    glGetIntegerv(
        GL_UNPACK_ALIGNMENT,
        &old_alignment
    );

    glPixelStorei(
        GL_UNPACK_ALIGNMENT,
        1
    );


    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        ATLAS_WIDTH,
        ATLAS_HEIGHT,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels
    );


    glPixelStorei(
        GL_UNPACK_ALIGNMENT,
        old_alignment
    );


    /* -------------------- Cleanup -------------------- */

    glBindTexture(
        GL_TEXTURE_2D,
        0
    );

    free(pixels);


    printf(
        "Loaded texture atlas: %s (%dx%d)\n",
        ATLAS_PATH,
        ATLAS_WIDTH,
        ATLAS_HEIGHT
    );

    return true;
}


/* -------------------- Bind -------------------- */

void block_textures_bind(void)
{
    if (!atlas_texture)
        return;

    glEnable(GL_TEXTURE_2D);

    glBindTexture(
        GL_TEXTURE_2D,
        atlas_texture
    );
}


/* -------------------- Unbind -------------------- */

void block_textures_unbind(void)
{
    glBindTexture(
        GL_TEXTURE_2D,
        0
    );

    glDisable(GL_TEXTURE_2D);
}


/* -------------------- Cleanup -------------------- */

void block_textures_free(void)
{
    if (atlas_texture) {

        glDeleteTextures(
            1,
            &atlas_texture
        );

        atlas_texture = 0;
    }
}

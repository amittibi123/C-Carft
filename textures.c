#include "textures.h"
#include "block.h"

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

#define ATLAS_WIDTH 1024
#define ATLAS_HEIGHT 1024

#define TILE_SIZE 64
#define TILES_PER_ROW 16

/* Set to 1 if the inventory icons appear upside down. */
#define ICON_FLIP_Y 0


/* -------------------- Texture -------------------- */

static GLuint atlas_texture = 0;


/* -------------------- Image Loading -------------------- */


/**
 * @brief Loads the texture atlas PNG, validates its dimensions, converts it to RGBA, flips its rows for OpenGL, and returns the allocated pixel buffer through out_pixels. Returns false on failure; the caller owns the returned buffer.
 * @param out_pixels Receives the allocated RGBA pixel buffer on success. @return true on success, otherwise false.
 */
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


/**
 * @brief Loads the atlas pixels and creates/configures the OpenGL atlas texture. Returns true when the texture is initialized or was already initialized.
 * @return true if the atlas texture is ready, otherwise false.
 */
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


/* -------------------- Item Icons -------------------- */


/**
 * @brief Creates per-block OpenGL icon textures and calculates their average visible tint colors. Returns false if the inputs or atlas loading are invalid.
 * @param icons Output array of OpenGL icon texture handles. @param colors Output array of average RGB values for each icon. @param count Number of block entries to process. @return true on success, otherwise false.
 */
bool block_textures_create_icons(
    GLuint icons[],
    float colors[][3],
    int count
)
{
    unsigned char *atlas = NULL;

    if (!icons || !colors || !load_atlas_pixels(&atlas))
        return false;

    static unsigned char icon[TILE_SIZE * TILE_SIZE * 4];

    GLint old_alignment = 4;
    GLint old_texture = 0;

    glGetIntegerv(GL_UNPACK_ALIGNMENT, &old_alignment);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &old_texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (int i = 1; i < count && i < BLOCK_TYPE_COUNT; i++) {

        int tile = 0;
        float tint[3];

        block_get_icon_info((BlockType)i, &tile, tint);

        int left = (tile % TILES_PER_ROW) * TILE_SIZE;
        int top = (tile / TILES_PER_ROW) * TILE_SIZE;

        float sum[3] = {0.0f, 0.0f, 0.0f};
        int solid = 0;

        for (int y = 0; y < TILE_SIZE; y++) {

            int image_y = top + (ICON_FLIP_Y ? TILE_SIZE - 1 - y : y);

            /* The loaded atlas is stored bottom row first. */
            const unsigned char *source =
                atlas +
                ((ATLAS_HEIGHT - 1 - image_y) * ATLAS_WIDTH + left) * 4;

            for (int x = 0; x < TILE_SIZE; x++) {

                unsigned char *pixel = &icon[(y * TILE_SIZE + x) * 4];

                for (int c = 0; c < 3; c++)
                    pixel[c] = (unsigned char)(source[x * 4 + c] * tint[c]);

                pixel[3] = source[x * 4 + 3];

                if (pixel[3] > 127) {
                    for (int c = 0; c < 3; c++)
                        sum[c] += pixel[c] / 255.0f;
                    solid++;
                }
            }
        }

        for (int c = 0; c < 3; c++)
            colors[i][c] = solid ? sum[c] / solid : 1.0f;

        glGenTextures(1, &icons[i]);
        glBindTexture(GL_TEXTURE_2D, icons[i]);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RGBA,
            TILE_SIZE, TILE_SIZE, 0,
            GL_RGBA, GL_UNSIGNED_BYTE,
            icon
        );
    }

    glBindTexture(GL_TEXTURE_2D, (GLuint)old_texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, old_alignment);

    free(atlas);

    return true;
}


/* -------------------- Bind -------------------- */


/**
 * @brief Enables the required texture and alpha-test state and binds the atlas texture when initialized.
 * @return void.
 */
void block_textures_bind(void)
{
    if (!atlas_texture)
        return;

    glEnable(GL_TEXTURE_2D);

    /* Skip transparent pixels (leaves, glass, plants). */
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);

    glBindTexture(
        GL_TEXTURE_2D,
        atlas_texture
    );
}


/* -------------------- Unbind -------------------- */


/**
 * @brief Unbinds the current 2D texture and disables the texture and alpha-test states.
 * @return void.
 */
void block_textures_unbind(void)
{
    glBindTexture(
        GL_TEXTURE_2D,
        0
    );

    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
}


/* -------------------- Cleanup -------------------- */


/**
 * @brief Deletes the atlas OpenGL texture when it exists and resets its stored handle.
 * @return void.
 */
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
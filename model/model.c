#include "model.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Creates a heap-allocated copy of a string.
 * @param source Null-terminated source string; may be NULL.
 * @return Pointer to the copied string, or NULL on failure or NULL input.
 */
static char *copy_string(const char *source)
{
    if (!source)
        return NULL;

    size_t length = strlen(source) + 1;
    char *copy = malloc(length);
    if (copy)
        memcpy(copy, source, length);
    return copy;
}

/**
 * @brief Loads an image file and creates an OpenGL RGBA texture.
 * @param path Image file path.
 * @return OpenGL texture handle, or 0 on failure.
 */
GLuint model_texture_load(const char *path)
{
    if (!path || !*path)
        return 0;

    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
        fprintf(stderr, "SDL_image initialization failed: %s\n", IMG_GetError());
        return 0;
    }

    SDL_Surface *loaded = IMG_Load(path);
    if (!loaded) {
        fprintf(stderr, "Could not load image '%s': %s\n", path, IMG_GetError());
        IMG_Quit();
        return 0;
    }

    SDL_Surface *rgba = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(loaded);
    if (!rgba) {
        fprintf(stderr, "Could not convert image '%s': %s\n", path, SDL_GetError());
        IMG_Quit();
        return 0;
    }

    const size_t rowSize = (size_t)rgba->w * 4u;
    const size_t imageSize = rowSize * (size_t)rgba->h;
    unsigned char *pixels = malloc(imageSize);
    if (!pixels) {
        SDL_FreeSurface(rgba);
        IMG_Quit();
        return 0;
    }

    /* SDL surfaces are top-to-bottom; OpenGL texture memory is bottom-to-top. */
    for (int y = 0; y < rgba->h; y++) {
        const unsigned char *source =
            (const unsigned char *)rgba->pixels + (size_t)(rgba->h - 1 - y) * (size_t)rgba->pitch;
        unsigned char *destination = pixels + (size_t)y * rowSize;
        memcpy(destination, source, rowSize);
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);
    if (texture != 0) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        GLint oldAlignment = 4;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &oldAlignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RGBA,
            rgba->w, rgba->h, 0,
            GL_RGBA, GL_UNSIGNED_BYTE, pixels
        );
        glPixelStorei(GL_UNPACK_ALIGNMENT, oldAlignment);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    free(pixels);
    SDL_FreeSurface(rgba);
    IMG_Quit();
    return texture;
}

/**
 * @brief Deletes an OpenGL texture when its handle is nonzero.
 * @param texture Texture handle to delete.
 * @return void.
 */
void model_texture_free(GLuint texture)
{
    if (texture != 0)
        glDeleteTextures(1, &texture);
}

/**
 * @brief Creates a model by copying block definitions and loading their textures.
 * @param model Model to initialize.
 * @param blocks Array of block definitions.
 * @param blockCount Number of definitions in the array.
 * @return true if the model was created, otherwise false.
 */
bool model_create(Model *model, const ModelBlockInfo *blocks, size_t blockCount)
{
    if (!model || (blockCount > 0 && !blocks))
        return false;

    *model = (Model){0};
    if (blockCount == 0)
        return true;

    model->blocks = calloc(blockCount, sizeof(*model->blocks));
    if (!model->blocks)
        return false;

    model->blockCount = blockCount;

    for (size_t i = 0; i < blockCount; i++) {
        ModelBlock *destination = &model->blocks[i];
        const ModelBlockInfo *source = &blocks[i];

        destination->x = source->x;
        destination->y = source->y;
        destination->z = source->z;
        destination->rotationX = source->rotationX;
        destination->rotationY = source->rotationY;
        destination->rotationZ = source->rotationZ;
        destination->scaleX = source->scaleX;
        destination->scaleY = source->scaleY;
        destination->scaleZ = source->scaleZ;
        destination->red = source->red;
        destination->green = source->green;
        destination->blue = source->blue;
        destination->alpha = source->alpha;
        destination->texturePath = copy_string(source->texturePath);

        if (source->texturePath && !destination->texturePath) {
            model_destroy(model);
            return false;
        }

        if (destination->texturePath) {
            destination->texture = model_texture_load(destination->texturePath);
            if (destination->texture == 0) {
                /* Keep the model usable with its fallback color. */
                fprintf(stderr, "Using fallback color for model texture '%s'.\n", destination->texturePath);
            }
        }
    }

    return true;
}

/**
 * @brief Creates a model containing one uniformly scaled cube.
 * @param model Model to initialize.
 * @param scale Uniform cube scale.
 * @param red Red color component.
 * @param green Green color component.
 * @param blue Blue color component.
 * @return true if the cube model was created, otherwise false.
 */
bool model_create_cube(Model *model, float scale, float red, float green, float blue)
{
    ModelBlockInfo block = {
        .scaleX = scale,
        .scaleY = scale,
        .scaleZ = scale,
        .red = red,
        .green = green,
        .blue = blue,
        .alpha = 1.0f,
        .texturePath = NULL
    };

    return model_create(model, &block, 1);
}

/**
 * @brief Emits the six faces of a unit cube with texture coordinates.
 * @return void.
 */
static void draw_textured_cube(void)
{
    glBegin(GL_QUADS);

    /* Front (+Z) */
    glTexCoord2f(0, 0); glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(1, 0); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(1, 1); glVertex3f( 0.5f,  0.5f,  0.5f);
    glTexCoord2f(0, 1); glVertex3f(-0.5f,  0.5f,  0.5f);

    /* Back (-Z) */
    glTexCoord2f(0, 0); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1, 0); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1, 1); glVertex3f(-0.5f,  0.5f, -0.5f);
    glTexCoord2f(0, 1); glVertex3f( 0.5f,  0.5f, -0.5f);

    /* Top (+Y) */
    glTexCoord2f(0, 0); glVertex3f(-0.5f,  0.5f,  0.5f);
    glTexCoord2f(1, 0); glVertex3f( 0.5f,  0.5f,  0.5f);
    glTexCoord2f(1, 1); glVertex3f( 0.5f,  0.5f, -0.5f);
    glTexCoord2f(0, 1); glVertex3f(-0.5f,  0.5f, -0.5f);

    /* Bottom (-Y) */
    glTexCoord2f(0, 0); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1, 0); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1, 1); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(0, 1); glVertex3f(-0.5f, -0.5f,  0.5f);

    /* Right (+X) */
    glTexCoord2f(0, 0); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(1, 0); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1, 1); glVertex3f( 0.5f,  0.5f, -0.5f);
    glTexCoord2f(0, 1); glVertex3f( 0.5f,  0.5f,  0.5f);

    /* Left (-X) */
    glTexCoord2f(0, 0); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1, 0); glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(1, 1); glVertex3f(-0.5f,  0.5f,  0.5f);
    glTexCoord2f(0, 1); glVertex3f(-0.5f,  0.5f, -0.5f);

    glEnd();
}

/**
 * @brief Renders every block in a model using its transform, color, and optional texture.
 * @param model Model to render.
 * @return void.
 */
void model_draw(const Model *model)
{
    if (!model || !model->blocks)
        return;

    for (size_t i = 0; i < model->blockCount; i++) {
        const ModelBlock *block = &model->blocks[i];

        glPushMatrix();
        glTranslatef(block->x, block->y, block->z);
        glRotatef(block->rotationX, 1.0f, 0.0f, 0.0f);
        glRotatef(block->rotationY, 0.0f, 1.0f, 0.0f);
        glRotatef(block->rotationZ, 0.0f, 0.0f, 1.0f);
        glScalef(block->scaleX, block->scaleY, block->scaleZ);
        glColor4f(block->red, block->green, block->blue, block->alpha);

        if (block->texture != 0) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, block->texture);
        } else {
            glDisable(GL_TEXTURE_2D);
        }

        draw_textured_cube();
        glBindTexture(GL_TEXTURE_2D, 0);
        glPopMatrix();
    }

    glDisable(GL_TEXTURE_2D);
    glColor4f(1, 1, 1, 1);
}

/**
 * @brief Releases every block texture and owned texture path, frees the block array, and resets the model.
 * @param model Model whose resources should be released; NULL is ignored.
 * @return void.
 */
void model_destroy(Model *model)
{
    if (!model)
        return;

    for (size_t i = 0; i < model->blockCount; i++) {
        model_texture_free(model->blocks[i].texture);
        free(model->blocks[i].texturePath);
    }

    free(model->blocks);
    *model = (Model){0};
}

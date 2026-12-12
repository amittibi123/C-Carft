#ifndef MODEL_H
#define MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <SDL2/SDL_opengl.h>

typedef struct {
    float x, y, z;
    float rotationX, rotationY, rotationZ;
    float scaleX, scaleY, scaleZ;
    float red, green, blue, alpha;
    const char *texturePath;
} ModelBlockInfo;

typedef struct {
    float x, y, z;
    float rotationX, rotationY, rotationZ;
    float scaleX, scaleY, scaleZ;
    float red, green, blue, alpha;
    char *texturePath;
    GLuint texture;
} ModelBlock;

typedef struct {
    ModelBlock *blocks;
    size_t blockCount;
} Model;

/* Copies the definitions and loads their textures while an OpenGL context exists. */
bool model_create(Model *model, const ModelBlockInfo *blocks, size_t blockCount);
bool model_create_cube(Model *model, float scale, float red, float green, float blue);
void model_draw(const Model *model);
void model_destroy(Model *model);

/* Shared loader for 2D item icons and model textures. Returns 0 on failure. */
GLuint model_texture_load(const char *path);
void model_texture_free(GLuint texture);

#endif

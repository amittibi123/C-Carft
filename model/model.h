#ifndef MODEL_H
#define MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <SDL2/SDL_opengl.h>

/** Describes a model block before it is copied into a Model. */
typedef struct {
    float x, y, z;                         /**< Initial position on each axis. */
    float rotationX, rotationY, rotationZ; /**< Rotation in degrees around each axis. */
    float scaleX, scaleY, scaleZ;          /**< Scale factor on each axis. */
    float red, green, blue, alpha;         /**< RGBA color components. */
    const char *texturePath;               /**< Optional image path used for the block texture. */
} ModelBlockInfo;

/** Runtime model block with owned texture-path storage and an OpenGL texture. */
typedef struct {
    float x, y, z;                         /**< Position on each axis. */
    float rotationX, rotationY, rotationZ; /**< Rotation in degrees around each axis. */
    float scaleX, scaleY, scaleZ;          /**< Scale factor on each axis. */
    float red, green, blue, alpha;         /**< RGBA color components. */
    char *texturePath;                     /**< Owned copy of the optional texture path. */
    GLuint texture;                        /**< OpenGL texture handle, or zero when unavailable. */
} ModelBlock;

/** Collection of model blocks owned by the model. */
typedef struct {
    ModelBlock *blocks; /**< Dynamically allocated array of model blocks. */
    size_t blockCount;  /**< Number of entries in the blocks array. */
} Model;

/* Copies the definitions and loads their textures while an OpenGL context exists. */
/**
 * @brief Creates a model by copying block definitions and loading their textures.
 * @param model Model to initialize.
 * @param blocks Array of block definitions.
 * @param blockCount Number of definitions.
 * @return true on success, otherwise false.
 */
bool model_create(Model *model, const ModelBlockInfo *blocks, size_t blockCount);
/**
 * @brief Creates a model containing one uniformly scaled cube.
 * @param model Model to initialize.
 * @param scale Uniform cube scale.
 * @param red Red color component.
 * @param green Green color component.
 * @param blue Blue color component.
 * @return true on success, otherwise false.
 */
bool model_create_cube(Model *model, float scale, float red, float green, float blue);
/**
 * @brief Renders every block in a model.
 * @param model Model to render.
 * @return void.
 */
void model_draw(const Model *model);
/**
 * @brief Releases all model resources and resets the model.
 * @param model Model to destroy.
 * @return void.
 */
void model_destroy(Model *model);

/* Shared loader for 2D item icons and model textures. Returns 0 on failure. */
/**
 * @brief Loads an image and creates an OpenGL RGBA texture.
 * @param path Image file path.
 * @return Texture handle, or 0 on failure.
 */
GLuint model_texture_load(const char *path);
/**
 * @brief Deletes an OpenGL texture when its handle is nonzero.
 * @param texture Texture handle to delete.
 * @return void.
 */
void model_texture_free(GLuint texture);

#endif

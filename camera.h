#ifndef CAMERA_H
#define CAMERA_H

#define DEG2RAD 0.01745329251994329577f

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

/**
 * @brief Stores camera data.
 */
typedef struct {
    float x, y, z;
    /* yaw. */
    float yaw;
    /* pitch. */
    float pitch;
} Camera;

/* Replacement for gluPerspective (avoids the GLU dependency, which on macOS
   can resolve to a different OpenGL implementation than the active context). */
/**
 * @brief Camera set perspective.
 * @param fovy_deg Parameter used by camera set perspective.
 * @param aspect Parameter used by camera set perspective.
 * @param znear Parameter used by camera set perspective.
 * @param zfar Parameter used by camera set perspective.
 * @return No value.
 */
void camera_set_perspective(double fovy_deg, double aspect, double znear, double zfar);

/**
 * @brief Camera apply.
 * @param cam Parameter used by camera apply.
 * @return No value.
 */
void camera_apply(const Camera *cam);

/**
 * @brief Camera update.
 * @param cam Parameter used by camera update.
 * @param dt Parameter used by camera update.
 * @return No value.
 */
void camera_update(Camera *cam, float dt);

/**
 * @brief Draw center crosshair.
 * @param size_ndc Parameter used by draw center crosshair.
 * @param r Parameter used by draw center crosshair.
 * @param g Parameter used by draw center crosshair.
 * @param b Parameter used by draw center crosshair.
 * @param line_width Parameter used by draw center crosshair.
 * @return No value.
 */
void draw_center_crosshair(
    float size_ndc,
    float r,
    float g,
    float b,
    float line_width
);

#endif

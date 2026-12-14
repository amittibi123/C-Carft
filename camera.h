#ifndef CAMERA_H
#define CAMERA_H

#define DEG2RAD 0.01745329251994329577f

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

typedef struct {
    float x, y, z;
    float yaw;
    float pitch;
} Camera;

/* Replacement for gluPerspective (avoids the GLU dependency, which on macOS
   can resolve to a different OpenGL implementation than the active context). */
void camera_set_perspective(double fovy_deg, double aspect, double znear, double zfar);

void camera_apply(const Camera *cam);

void camera_update(Camera *cam, float dt);

void draw_center_crosshair(
    float size_ndc,
    float r,
    float g,
    float b,
    float line_width
);

#endif

#ifndef CAMERA_H
#define CAMERA_H

#define DEG2RAD 0.01745329251994329577f

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <GL/glu.h>

typedef struct {
    float x, y, z;
    float yaw;
    float pitch;
} Camera;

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

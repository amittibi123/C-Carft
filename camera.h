#ifndef CAMERA_H
#define CAMERA_H

#define DEG2RAD 0.01745329251994329577f

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

/**
 * @brief Stores the position and orientation of the viewer.
 */
typedef struct {
    float x;     /**< Camera position on the world X axis. */
    float y;     /**< Camera position on the world Y axis. */
    float z;     /**< Camera position on the world Z axis. */
    float yaw;   /**< Horizontal viewing angle in degrees. */
    float pitch; /**< Vertical viewing angle in degrees. */
} Camera;

/**
 * @brief Sets the OpenGL perspective projection.
 * @param fovy_deg Vertical field of view in degrees.
 * @param aspect Viewport width-to-height ratio.
 * @param znear Distance to the near clipping plane.
 * @param zfar Distance to the far clipping plane.
 * @return void.
 */
void camera_set_perspective(double fovy_deg, double aspect, double znear, double zfar);

/**
 * @brief Applies the camera orientation and position to the model-view matrix.
 * @param cam Camera state to apply.
 * @return void.
 */
void camera_apply(const Camera *cam);

/**
 * @brief Updates camera movement from the current keyboard state.
 * @param cam Camera state to update.
 * @param dt Elapsed frame time in seconds.
 * @return void.
 */
void camera_update(Camera *cam, float dt);

/**
 * @brief Draws a crosshair at the center of the screen.
 * @param size_ndc Half-size of each arm in normalized-device coordinates.
 * @param r Red color component.
 * @param g Green color component.
 * @param b Blue color component.
 * @param line_width OpenGL line width.
 * @return void.
 */
void draw_center_crosshair(
    float size_ndc,
    float r,
    float g,
    float b,
    float line_width
);

#endif

#include "camera.h"
#include <math.h>
/* -------------------- Projection -------------------- */


/**
 * @brief Configures the OpenGL perspective projection using the supplied field of view, viewport aspect ratio, and clipping planes.
 * @param fovy_deg Vertical field of view in degrees. @param aspect Viewport width-to-height ratio. @param znear Near clipping-plane distance. @param zfar Far clipping-plane distance. @return void.
 */
void camera_set_perspective(double fovy_deg, double aspect, double znear, double zfar)
{
    double top = znear * tan(fovy_deg * 0.5 * 3.14159265358979323846 / 180.0);
    double right = top * aspect;

    glFrustum(-right, right, -top, top, znear, zfar);
}


/* -------------------- Camera -------------------- */


/**
 * @brief Resets the model-view matrix and applies the camera rotations and translation.
 * @param cam Camera whose orientation and position are applied. @return void.
 */
void camera_apply(const Camera *cam)
{
    glLoadIdentity();

    glRotatef(-cam->pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-cam->yaw, 0.0f, 1.0f, 0.0f);

    glTranslatef(-cam->x, -cam->y, -cam->z);
}


/* -------------------- Camera Movement -------------------- */


/**
 * @brief Updates the camera position from the current keyboard state and elapsed frame time.
 * @param cam Camera to move. @param dt Elapsed time in seconds. @return void.
 */
void camera_update(Camera *cam, float dt)
{
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    const float speed = 16.0f;

    float yaw = cam->yaw * DEG2RAD;

    float forward_x = -sinf(yaw);
    float forward_z = -cosf(yaw);

    float right_x = cosf(yaw);
    float right_z = -sinf(yaw);

    float move_x = 0.0f;
    float move_z = 0.0f;
    float move_y = 0.0f;

    if (keys[SDL_SCANCODE_W]) {
        move_x += forward_x;
        move_z += forward_z;
    }

    if (keys[SDL_SCANCODE_S]) {
        move_x -= forward_x;
        move_z -= forward_z;
    }

    if (keys[SDL_SCANCODE_D]) {
        move_x += right_x;
        move_z += right_z;
    }

    if (keys[SDL_SCANCODE_A]) {
        move_x -= right_x;
        move_z -= right_z;
    }

    if (keys[SDL_SCANCODE_SPACE])
        move_y += 1.0f;

    if (keys[SDL_SCANCODE_LSHIFT])
        move_y -= 1.0f;

    float length = sqrtf(move_x * move_x + move_z * move_z);

    if (length > 0.0f) {
        move_x /= length;
        move_z /= length;
    }

    float velocity = speed * dt;

    cam->x += move_x * velocity;
    cam->y += move_y * velocity;
    cam->z += move_z * velocity;
}


/* -------------------- Crosshair -------------------- */


/**
 * @brief Draws a crosshair at the center of the screen using normalized-device coordinates and the supplied color and line width.
 * @param size_ndc Half-size of each crosshair arm in normalized-device coordinates. @param r Red color component. @param g Green color component. @param b Blue color component. @param line_width OpenGL line width. @return void.
 */
void draw_center_crosshair(
    float size_ndc,
    float r,
    float g,
    float b,
    float line_width
) {
    GLboolean depth_was_enabled = glIsEnabled(GL_DEPTH_TEST);

    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glLineWidth(line_width);
    glColor3f(r, g, b);

    glBegin(GL_LINES);

        // קו אופקי
        glVertex2f(-size_ndc, 0.0f);
        glVertex2f( size_ndc, 0.0f);

        // קו אנכי
        glVertex2f(0.0f, -size_ndc);
        glVertex2f(0.0f,  size_ndc);

    glEnd();

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    if (depth_was_enabled)
        glEnable(GL_DEPTH_TEST);
}

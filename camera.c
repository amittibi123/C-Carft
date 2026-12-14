#include "camera.h"
#include <math.h>
/* -------------------- Projection -------------------- */

void camera_set_perspective(double fovy_deg, double aspect, double znear, double zfar)
{
    double top = znear * tan(fovy_deg * 0.5 * 3.14159265358979323846 / 180.0);
    double right = top * aspect;

    glFrustum(-right, right, -top, top, znear, zfar);
}


/* -------------------- Camera -------------------- */

void camera_apply(const Camera *cam)
{
    glLoadIdentity();

    glRotatef(-cam->pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-cam->yaw, 0.0f, 1.0f, 0.0f);

    glTranslatef(-cam->x, -cam->y, -cam->z);
}


/* -------------------- Camera Movement -------------------- */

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

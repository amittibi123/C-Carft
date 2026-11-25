#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <GL/glu.h>
#include <stdbool.h>
#include <math.h>
#include "block.h"

#define SCREEN_W 800
#define SCREEN_H 600
#define DEG2RAD 0.01745329251994329577f

typedef struct {
    float x, y, z;
    float yaw;
    float pitch;
} Camera;

static void camera_apply(const Camera *cam) {
    glRotatef(-cam->pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-cam->yaw,   0.0f, 1.0f, 0.0f);
    glTranslatef(-cam->x, -cam->y, -cam->z);
}


static void draw_center_crosshair(float size_ndc, float r, float g, float b, float line_width) {
    GLboolean depth_was_enabled = glIsEnabled(GL_DEPTH_TEST);
    if (depth_was_enabled) {
        glDisable(GL_DEPTH_TEST);
    }

    // שומרים את מטריצות ההקרנה והמודל הקיימות של התלת-ממד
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
        // אלכסון ראשון: מפינה שמאלית-עליונה לימנית-תחתונה
        glVertex2f(-size_ndc,  size_ndc);
        glVertex2f( size_ndc, -size_ndc);

        // אלכסון שני: מפינה שמאלית-תחתונה לימנית-עליונה
        glVertex2f(-size_ndc, -size_ndc);
        glVertex2f( size_ndc,  size_ndc);
    glEnd();

    // מחזירים את המטריצות של התלת-ממד בדיוק כפי שהיו
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    if (depth_was_enabled) {
        glEnable(GL_DEPTH_TEST);
    }
}

static void camera_update(Camera *cam, float dt) {
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    float speed = 6.0f * dt;

    float yaw_rad = cam->yaw * DEG2RAD;
    float fwd_x = sinf(yaw_rad);
    float fwd_z = -cosf(yaw_rad);
    float right_x = cosf(yaw_rad);
    float right_z = sinf(yaw_rad);

    if (keys[SDL_SCANCODE_W]) {
        cam->x += fwd_x * speed;
        cam->z += fwd_z * speed;
    }
    if (keys[SDL_SCANCODE_S]) {
        cam->x -= fwd_x * speed;
        cam->z -= fwd_z * speed;
    }
    if (keys[SDL_SCANCODE_D]) {
        cam->x += right_x * speed;
        cam->z += right_z * speed;
    }
    if (keys[SDL_SCANCODE_A]) {
        cam->x -= right_x * speed;
        cam->z -= right_z * speed;
    }
    if (keys[SDL_SCANCODE_SPACE]) {
        cam->y += speed;
    }
    if (keys[SDL_SCANCODE_LSHIFT]) {
        cam->y -= speed;
    }
}

int main(void) {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window *win = SDL_CreateWindow(
        "3D Camera + Blocks",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H,
        SDL_WINDOW_OPENGL
    );

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(win);
    glEnable(GL_DEPTH_TEST);

    // נעילת העכבר לקבלת תנועה יחסית למצלמה
    SDL_SetRelativeMouseMode(SDL_TRUE);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)SCREEN_W / (double)SCREEN_H, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);

    // כמה בלוקים במרחב כדי שתרגיש תנועה ועומק בזמן הליכה עם המצלמה
    Block blocks[] = {
        block_create(0, 0, -5, 1.0f, 0.90f, 0.25f, 0.25f),
        block_create(2, 0, -5, 1.0f, 0.25f, 0.85f, 0.35f),
        block_create(-2, 0, -5, 1.0f, 0.25f, 0.50f, 0.95f),
        block_create(0, 1, -7, 1.0f, 0.95f, 0.85f, 0.20f)
    };
    int num_blocks = sizeof(blocks) / sizeof(blocks[0]);

    Camera cam = {
        .x = 0.0f,
        .y = 1.0f,
        .z = 2.0f,
        .yaw = 0.0f,
        .pitch = 0.0f
    };

    bool running = true;
    bool mouse_captured = true;
    SDL_Event event;
    Uint64 last_counter = SDL_GetPerformanceCounter();
    double freq = (double)SDL_GetPerformanceFrequency();

    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)((double)(now - last_counter) / freq);
        last_counter = now;
        if (dt > 0.05f) dt = 0.05f;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
                // מקש TAB לשחרור/החזרת העכבר בזמן בדיקות
                if (event.key.keysym.sym == SDLK_TAB) {
                    mouse_captured = !mouse_captured;
                    SDL_SetRelativeMouseMode(mouse_captured ? SDL_TRUE : SDL_FALSE);
                }
            }
            if (event.type == SDL_MOUSEMOTION && mouse_captured) {
                float sensitivity = 0.15f;
                cam.yaw   -= (float)event.motion.xrel * sensitivity;
                cam.pitch -= (float)event.motion.yrel * sensitivity;

                if (cam.pitch > 89.0f)  cam.pitch = 89.0f;
                if (cam.pitch < -89.0f) cam.pitch = -89.0f;
            }
        }

        camera_update(&cam, dt);

        glClearColor(0.08f, 0.09f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // קודם מעדכנים את המצלמה, ורק אז מציירים את הבלוקים
        camera_apply(&cam);

        for (int i = 0; i < num_blocks; i++) {
            block_drew(&blocks[i]);
        }

        draw_center_crosshair(0.03f, 1.0f, 1.0f, 1.0f, 2.0f);

        SDL_GL_SwapWindow(win);
    }

    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

#ifndef FRUSTUM_H
#define FRUSTUM_H

#include <SDL2/SDL_opengl.h>
#include <stdbool.h>
#include <math.h>

typedef struct {
    float a, b, c, d;
} FrustumPlane;

typedef struct Frustum {
    float cam_x;
    float cam_y;
    float cam_z;

    FrustumPlane planes[6];
} Frustum;

enum {
    FRUSTUM_LEFT = 0,
    FRUSTUM_RIGHT,
    FRUSTUM_BOTTOM,
    FRUSTUM_TOP,
    FRUSTUM_NEAR,
    FRUSTUM_FAR
};

static inline void frustum_normalize(FrustumPlane *p)
{
    float len = sqrtf(
        p->a * p->a +
        p->b * p->b +
        p->c * p->c
    );

    if (len <= 0.0f)
        return;

    p->a /= len;
    p->b /= len;
    p->c /= len;
    p->d /= len;
}

static inline Frustum frustum_from_gl(void)
{
    Frustum f = {0};

    float proj[16];
    float view[16];
    float vp[16];

    glGetFloatv(GL_PROJECTION_MATRIX, proj);
    glGetFloatv(GL_MODELVIEW_MATRIX, view);

    /*
     * Extract camera position from inverse ModelView.
     */

    f.cam_x = -(
        view[0] * view[12] +
        view[1] * view[13] +
        view[2] * view[14]
    );

    f.cam_y = -(
        view[4] * view[12] +
        view[5] * view[13] +
        view[6] * view[14]
    );

    f.cam_z = -(
        view[8] * view[12] +
        view[9] * view[13] +
        view[10] * view[14]
    );

    /*
     * Calculate ViewProjection matrix.
     *
     * vp = Projection * ModelView
     */

    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {

            vp[col * 4 + row] =
                proj[row]      * view[col * 4] +
                proj[4 + row]  * view[col * 4 + 1] +
                proj[8 + row]  * view[col * 4 + 2] +
                proj[12 + row] * view[col * 4 + 3];
        }
    }

    /*
     * Extract frustum planes.
     */

    // Left
    f.planes[FRUSTUM_LEFT] = (FrustumPlane) {
        vp[3] + vp[0],
        vp[7] + vp[4],
        vp[11] + vp[8],
        vp[15] + vp[12]
    };

    // Right
    f.planes[FRUSTUM_RIGHT] = (FrustumPlane) {
        vp[3] - vp[0],
        vp[7] - vp[4],
        vp[11] - vp[8],
        vp[15] - vp[12]
    };

    // Bottom
    f.planes[FRUSTUM_BOTTOM] = (FrustumPlane) {
        vp[3] + vp[1],
        vp[7] + vp[5],
        vp[11] + vp[9],
        vp[15] + vp[13]
    };

    // Top
    f.planes[FRUSTUM_TOP] = (FrustumPlane) {
        vp[3] - vp[1],
        vp[7] - vp[5],
        vp[11] - vp[9],
        vp[15] - vp[13]
    };

    // Near
    f.planes[FRUSTUM_NEAR] = (FrustumPlane) {
        vp[3] + vp[2],
        vp[7] + vp[6],
        vp[11] + vp[10],
        vp[15] + vp[14]
    };

    // Far
    f.planes[FRUSTUM_FAR] = (FrustumPlane) {
        vp[3] - vp[2],
        vp[7] - vp[6],
        vp[11] - vp[10],
        vp[15] - vp[14]
    };

    for (int i = 0; i < 6; i++)
        frustum_normalize(&f.planes[i]);

    return f;
}

/*
 * Checks whether an AABB intersects the camera frustum.
 */

static inline bool frustum_box_visible(
    const Frustum *f,
    float min_x,
    float min_y,
    float min_z,
    float max_x,
    float max_y,
    float max_z
)
{
    float cx = (min_x + max_x) * 0.5f;
    float cy = (min_y + max_y) * 0.5f;
    float cz = (min_z + max_z) * 0.5f;

    float hx = (max_x - min_x) * 0.5f;
    float hy = (max_y - min_y) * 0.5f;
    float hz = (max_z - min_z) * 0.5f;

    for (int i = 0; i < 6; i++) {

        FrustumPlane p = f->planes[i];

        float distance =
            p.a * cx +
            p.b * cy +
            p.c * cz +
            p.d;

        float radius =
            fabsf(p.a) * hx +
            fabsf(p.b) * hy +
            fabsf(p.c) * hz;

        if (distance + radius < 0.0f)
            return false;
    }

    return true;
}

#endif

#ifndef FRUSTUM_H
#define FRUSTUM_H

#include <SDL2/SDL_opengl.h>
#include <stdbool.h>
#include <math.h>

/**
 * @brief Represents one plane of the view frustum using the equation ax + by + cz + d = 0.
 */
typedef struct {
    float a; /* X coefficient of the plane normal. */
    float b; /* Y coefficient of the plane normal. */
    float c; /* Z coefficient of the plane normal. */
    float d; /* Plane distance term. */
} FrustumPlane;

/**
 * @brief Stores the camera position and six normalized clipping planes of the view frustum.
 */
typedef struct Frustum {
    float cam_x; /* Camera X position in world coordinates. */
    float cam_y; /* Camera Y position in world coordinates. */
    float cam_z; /* Camera Z position in world coordinates. */

    FrustumPlane planes[6]; /* Left, right, bottom, top, near, and far clipping planes. */
} Frustum;

/**
 * @brief Indices used to access the six planes in Frustum. The order matches the clip-plane extraction code.
 */
enum {
    FRUSTUM_LEFT = 0, /* Left clipping plane. */
    FRUSTUM_RIGHT,    /* Right clipping plane. */
    FRUSTUM_BOTTOM,   /* Bottom clipping plane. */
    FRUSTUM_TOP,      /* Top clipping plane. */
    FRUSTUM_NEAR,     /* Near clipping plane. */
    FRUSTUM_FAR       /* Far clipping plane. */
};

/**
 * @brief Normalizes a frustum plane so its normal vector has unit length.
 * @param p Plane to normalize; must point to a writable FrustumPlane.
 * @return void. Leaves a zero-normal plane unchanged.
 */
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

/**
 * @brief Extracts the camera position and six clipping planes from the current OpenGL matrices.
 * @return Frustum containing the extracted camera position and normalized clipping planes. Reads GL_PROJECTION_MATRIX and GL_MODELVIEW_MATRIX from the active OpenGL context.
 */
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

/**
 * @brief Tests an axis-aligned bounding box against all six planes of a view frustum.
 * @param f Frustum used for visibility testing; must point to a valid Frustum.
 * @param min_x Minimum X coordinate of the box in world space.
 * @param min_y Minimum Y coordinate of the box in world space.
 * @param min_z Minimum Z coordinate of the box in world space.
 * @param max_x Maximum X coordinate of the box in world space.
 * @param max_y Maximum Y coordinate of the box in world space.
 * @param max_z Maximum Z coordinate of the box in world space.
 * @return true when the box is not completely outside any frustum plane; otherwise false.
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

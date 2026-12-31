#include "chank.h"

#include <stdlib.h>
#include <math.h>
#include <string.h>

#include "structures.h"


/* -------------------- Hash -------------------- */


/**
 * @brief Produces a deterministic pseudo-random value in the range [0, 1] from two integer coordinates and a seed.
 * @param x First integer coordinate. @param y Second integer coordinate. @param seed Deterministic noise seed. @return A pseudo-random float in [0, 1].
 */
static float hash2D(int x, int y, int seed)
{
    int n = x * 374761393
          + y * 668265263
          + seed * 1442695041;

    n = (n ^ (n >> 13)) * 1274126177;

    return (float)((n ^ (n >> 16)) & 0x7fffffff)
        / (float)0x7fffffff;
}


/**
 * @brief Produces a deterministic integer hash for a world-space X/Z position and seed.
 * @param x World-space X coordinate. @param z World-space Z coordinate. @param seed Deterministic generation seed. @return A deterministic unsigned hash value.
 */
static unsigned int structure_hash(int x, int z, int seed)
{
    unsigned int h = (unsigned int)seed;

    h ^= (unsigned int)x * 374761393u;
    h ^= (unsigned int)z * 668265263u;

    h = (h ^ (h >> 13)) * 1274126177u;

    return h ^ (h >> 16);
}

/**
 * @brief Generates a 3D coordinate hash from a seed.
 * @param seed Initial seed.
 * @param x X coordinate.
 * @param y Y coordinate.
 * @param z Z coordinate.
 * @return Hash value for the given seed and coordinates.
 */
unsigned int hash_3d(unsigned int seed, int x, int y, int z)
{
    unsigned int h = seed;

    h ^= (unsigned int)x * 73856093u;
    h ^= (unsigned int)y * 19349663u;
    h ^= (unsigned int)z * 83492791u;

    h ^= h >> 16;
    h *= 2246822519u;
    h ^= h >> 13;
    h *= 3266489917u;
    h ^= h >> 16;

    return h;
}

/**
 * @brief Generates a pseudo-random number from a seed.
 * @param seed The current seed.
 * @return The next pseudo-random number.
 */
uint64_t hash_seed(uint64_t seed)
{
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;

    return seed;
}

/* -------------------- Noise Utilities -------------------- */


/**
 * @brief Applies cubic smooth interpolation to a normalized interpolation value.
 * @param t Interpolation factor, normally in [0, 1]. @return The smoothed interpolation factor.
 */
static float smoothstep(float t)
{
    return t * t * (3.0f - 2.0f * t);
}



/**
 * @brief Linearly interpolates between two values using the supplied interpolation factor.
 * @param a Start value. @param b End value. @param t Interpolation factor. @return The interpolated value.
 */
static float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}


/* -------------------- Value Noise -------------------- */


/**
 * @brief Samples smooth two-dimensional value noise at floating-point coordinates using the supplied seed.
 * @param x X coordinate in noise space. @param y Y coordinate in noise space. @param seed Deterministic noise seed. @return The interpolated noise value.
 */
static float value_noise_2d(
    float x,
    float y,
    int seed
)
{
    int x0 = (int)floorf(x);
    int y0 = (int)floorf(y);

    int x1 = x0 + 1;
    int y1 = y0 + 1;


    float sx = smoothstep(x - (float)x0);
    float sy = smoothstep(y - (float)y0);


    float n00 = hash2D(x0, y0, seed);
    float n10 = hash2D(x1, y0, seed);

    float n01 = hash2D(x0, y1, seed);
    float n11 = hash2D(x1, y1, seed);


    float ix0 = lerp(n00, n10, sx);
    float ix1 = lerp(n01, n11, sx);

    return lerp(ix0, ix1, sy);
}


/* -------------------- Chunk Generation -------------------- */

/**
 * @brief Generates an iron vein around a starting position.
 * @param c Chunk to modify.
 * @param x Starting local X coordinate.
 * @param y Starting Y coordinate.
 * @param z Starting local Z coordinate.
 * @param seed Random seed for the vein.
 */
static void generate_iron_vein(
    Chank *c,
    int x,
    int y,
    int z,
    unsigned int seed
)
{
    unsigned int random = seed;

    int length = 4 + (random % 5);

    for (int i = 0; i < length; i++) {

        random = (unsigned int)hash_seed(random);

        int dx = (int)(random % 3) - 1;

        random = (unsigned int)hash_seed(random);

        int dy = (int)(random % 3) - 1;

        random = (unsigned int)hash_seed(random);

        int dz = (int)(random % 3) - 1;

        x += dx;
        y += dy;
        z += dz;

        if (x < 0 || x >= CHANK_SIZE ||
            z < 0 || z >= CHANK_SIZE ||
            y < 0 || y >= CHANK_HIGHT)
            continue;

        c->blocks[x][z][y] = block_create_typed(
            c->startX + x,
            y,
            c->startZ + z,
            1.0f,
            BLOCK_IRON_ORE
        );
    }
}


/**
 * @brief Generates seeded terrain into a caller-provided chunk, clearing its blocks first.
 * @param world Unused.
 * @param c Destination chunk; nothing happens if NULL.
 * @param startX World-space X coordinate of the chunk origin.
 * @param startY World-space Y coordinate added to the terrain height.
 * @param startZ World-space Z coordinate of the chunk origin.
 * @param seed Seed controlling deterministic generation.
 * @param scale Scale used to sample the noise field.
 * @param amplitude Maximum height contribution from the noise value.
 * @return void.
 */
void chank_gen(
    List *world,
    Chank *c,
    int startX,
    int startY,
    int startZ,
    const int seed,
    const int scale,
    const float amplitude
)
{
    (void)world;

    if (!c)
        return;

    const float block_size = 1.0f;

    /* Cleared in place: a compound literal could create a chunk-sized stack temporary. */
    c->startX = startX;
    c->startY = startY;
    c->startZ = startZ;
    memset(c->blocks, 0, sizeof(c->blocks));


    /* -------------------- Generate Terrain -------------------- */

    for (int x = 0; x < CHANK_SIZE; x++) {

        for (int z = 0; z < CHANK_SIZE; z++) {

            int wx = startX + x;
            int wz = startZ + z;


            /* -------------------- Height -------------------- */

            float noise = value_noise_2d(
                (float)wx / scale,
                (float)wz / scale,
                seed
            );


            int wy = startY + (int)roundf(
                noise * amplitude
            );


            int surface_y = wy;

            if (surface_y >= CHANK_HIGHT)
                surface_y = CHANK_HIGHT - 1;


            if (surface_y < 0)
                continue;


            /* -------------------- Generate Blocks -------------------- */

            for (int y = 0; y <= surface_y; y++) {

                BlockType type;

                if (y == surface_y) {
                    type = BLOCK_GRASS;
                }
                else if (y >= surface_y - 1) {
                    type = BLOCK_DIRT;
                }
                else {
                    unsigned int hash = hash_3d(seed, wx, y, wz);

                    if (hash % 60 == 0 &&
                        y <= 40 &&
                        y < surface_y - 5) {
                        generate_iron_vein(
                            c,
                            x,
                            y,
                            z,
                            hash
                        );
                    }

                    type = BLOCK_STONE;
                }

                c->blocks[x][z][y] = block_create_typed(
                    wx,
                    y,
                    wz,
                    block_size,
                    type
                );

                unsigned int hash = structure_hash(wx, wz, seed);

                if (hash % 40 == 0 &&
                    x >= 2 && x < CHANK_SIZE - 2 &&
                    z >= 2 && z < CHANK_SIZE - 2 &&
                    surface_y + 10 < CHANK_HIGHT) {

                    structure_generate(
                        c,
                        STRUCTURE_TREE,
                        x,
                        surface_y + 1,
                        z,
                        hash
                    );
                }
            }
        }
    }
}

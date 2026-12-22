/* The passes that draw the interiors of the buildings of a block sector: the opaque parts, the
 * parts with windows and the shadow volumes. */
#include "render/sectors.h"

#include <stdlib.h>
#include <string.h>

#include "client.h"
#include "render/lists.h"
#include "setup/ab_switch.h"
#include "setup/timers.h"
#include "sr_runtime.h"
#include "textures/opengl.h"
#include "vectors.h"

#define g_timerlist sr_data_timerlist
#define g_texturelist sr_data_texturelist
#define g_textures cl_data_texture
#define g_materials sr_data_materials.records
#define g_interiors ((const InteriorMesh *)&sr_data_interior)
#define g_light_ambient cl_data_light_ambient
#define g_block_sectors sr_data_area_sector.records


enum {
    SLOTS_PER_SECTOR = 4,
    VERTEX_SIZE = 0x40,
    NORMAL_OFFSET = 0x0c,
    TEXCOORD_OFFSET = 0x24,
    COLOR_OFFSET = 0x2c,
    TRIANGLE_INDEX_SIZE = 12
};

/* The number of the interior in a slot of a sector, or a negative number when the slot has no
 * interior to draw. */
static int sector_interior(int sector, int slot)
{
    const BlockSector *block = &g_block_sectors[sector];

    return block->interior_used[slot] != 0 && -1 < block->interior_models[slot] ? block->interior_models[slot] : -1;
}

/* Point the vertex arrays at the vertices of an interior. The mode 0 also needs the normals and
 * the texture coordinates. */
static void set_arrays(const InteriorMesh *mesh, int mode, int with_colors)
{
    glVertexPointer(3, GL_FLOAT, VERTEX_SIZE, mesh->vertices);
    if (mode != 0)
        return;
    glNormalPointer(GL_FLOAT, VERTEX_SIZE, (const char *)mesh->vertices + NORMAL_OFFSET);
    glTexCoordPointer(2, GL_FLOAT, VERTEX_SIZE, (const char *)mesh->vertices + TEXCOORD_OFFSET);
    if (with_colors)
        glColorPointer(3, GL_FLOAT, VERTEX_SIZE, (const char *)mesh->vertices + COLOR_OFFSET);
}

/* Draw the parts of an interior whose material has the flag set or clear. */
static void draw_parts(const InteriorMesh *mesh, int windows)
{
    int part;

    for (part = 0; part < mesh->num_parts; ++part) {
        int material = mesh->parts[part].material;

        if ((g_materials[material].flags != 0) != windows)
            continue;
        glBindTexture(GL_TEXTURE_2D, g_textures[g_texturelist.material[material]].gl_name);
        glDrawElements(GL_TRIANGLES, mesh->parts[part].num_triangles * 3, GL_UNSIGNED_INT,
                       (const char *)mesh->indices + mesh->parts[part].first_triangle * TRIANGLE_INDEX_SIZE);
    }
}

/* Draw the parts of the interiors of a sector that have no window. The mode 0 sets the normals,
 * the texture coordinates and the colors. */
void __cdecl render_sector_interior(int sector, int mode)
{
    int slot;

    starttimer(g_timerlist.renderinterior);
    for (slot = 0; slot < SLOTS_PER_SECTOR; ++slot) {
        int interior = sector_interior(sector, slot);

        if (interior < 0)
            continue;
        set_arrays(&g_interiors[interior], mode, 1);
        draw_parts(&g_interiors[interior], 0);
    }
    stoptimer(g_timerlist.renderinterior);
}

/* Draw the parts of the interiors of a sector that have windows, in the ambient color of the light. */
void __cdecl render_sector_alpha(int sector, int mode)
{
    int slot;

    if (ab_skip(AB_WINDOWS))
        return;
    starttimer(g_timerlist.renderinteriorwindows);
    glColor3f(1.0f, 1.0f, 1.0f);
    for (slot = 0; slot < SLOTS_PER_SECTOR; ++slot) {
        int interior = sector_interior(sector, slot);

        if (interior < 0)
            continue;
        glColor3fv(g_light_ambient);
        set_arrays(&g_interiors[interior], mode, 0);
        draw_parts(&g_interiors[interior], 1);
    }
    stoptimer(g_timerlist.renderinteriorwindows);
}

/* The dot product of two vectors, returned as a double. */

#define SHADOW_PUSH_LENGTH (-16.0f)

/* Add a point to the list of the shadow volume. */
static void push_point(const vec3 *point)
{
    cl_data_shadow_list[cl_data_shadow_count] = *point;
    ++cl_data_shadow_count;
}

/* Add a triangle to the list of the shadow volume. */
static void push_triangle(const vec3 *a, const vec3 *b, const vec3 *c)
{
    push_point(a);
    push_point(b);
    push_point(c);
}

/* Build the shadow volume of the triangle of an interior that faces away from the light: the
 * triangle, the same triangle pushed away from the light and a side wall for each edge that
 * the light faces. */
static void add_shadow_triangle(const InteriorMesh *mesh, int triangle, const float *light)
{
    vec3 *corner = cl_data_interior_corners;
    const int *index = (const int *)mesh->indices + triangle * 3;
    const vec3 *vertices = (const vec3 *)mesh->vertices;
    int k;

    for (k = 0; k < 3; ++k)
        corner[k] = *(const vec3 *)((const char *)vertices + index[k] * VERTEX_SIZE);
    for (k = 0; k < 3; ++k)
        scaleaddvectors(&corner[k + 3], &corner[k], (const vec3 *)light, SHADOW_PUSH_LENGTH);
    if (0.0 <= dotproduct(&mesh->edge_normals[triangle * 3], (const vec3 *)light)) {
        push_triangle(&corner[1], &corner[0], &corner[3]);
        push_triangle(&corner[1], &corner[3], &corner[4]);
    }
    if (0.0 <= dotproduct(&mesh->edge_normals[triangle * 3 + 1], (const vec3 *)light)) {
        push_triangle(&corner[2], &corner[1], &corner[4]);
        push_triangle(&corner[2], &corner[4], &corner[5]);
    }
    if (0.0 <= dotproduct(&mesh->edge_normals[triangle * 3 + 2], (const vec3 *)light)) {
        push_triangle(&corner[0], &corner[2], &corner[5]);
        push_triangle(&corner[0], &corner[5], &corner[3]);
    }
    push_triangle(&corner[0], &corner[1], &corner[2]);
    push_triangle(&corner[5], &corner[4], &corner[3]);
}

/* The volumes of a sector depend only on its interiors and on the light, and both stay the same for many frames, so each sector keeps its list.
 * An entry is good while the light has the same bits, the four interior numbers are the same and the generation of the sector is the same
 * (interior_shadow_invalidate is called when the sector or its interiors are built again). The cache has a budget, and a sector that does not
 * fit is built in each frame, as before. */
enum { CACHE_SECTORS = 0x2000, CACHE_BUDGET = 64 * 1024 * 1024 };

typedef struct ShadowCache {
    unsigned epoch;
    unsigned generation;
    float light[3];
    int interior[SLOTS_PER_SECTOR];
    int count;
    int capacity; /* in vertices */
    vec3 *vertices;
    int valid;
} ShadowCache;

static ShadowCache g_cache[CACHE_SECTORS];
static unsigned g_sector_generation[CACHE_SECTORS];
static unsigned g_epoch = 1;
static int g_cache_bytes;
static int g_hits, g_misses;

void interior_shadow_invalidate(int sector)
{
    if (sector >= 0 && sector < CACHE_SECTORS)
        g_sector_generation[sector]++;
}

void interior_shadow_invalidate_all(void)
{
    g_epoch++;
}

int interior_shadow_hits(void)
{
    return g_hits;
}

int interior_shadow_misses(void)
{
    return g_misses;
}

/* Draw the shadow volumes of the interiors of a sector as triangles. */
void __cdecl render_sector_interior_shadow2(int sector)
{
    const float *light = cl_data_light_position;
    ShadowCache *cache = sector >= 0 && sector < CACHE_SECTORS ? &g_cache[sector] : NULL;
    const vec3 *draw_from = cl_data_shadow_list;
    int slot;
    int triangle;
    int hit = 0;

    starttimer(g_timerlist.renderinteriorshadow);
    if (cache != NULL && cache->valid && cache->epoch == g_epoch && cache->generation == g_sector_generation[sector] && shadow_light_same(cache->light, light) &&
        !ab_skip(AB_NOCACHEIS) && !ab_skip(AB_ISBUILD)) {
        hit = 1;
        for (slot = 0; slot < SLOTS_PER_SECTOR; ++slot)
            if (cache->interior[slot] != sector_interior(sector, slot))
                hit = 0;
    }
    if (hit) {
        g_hits++;
        draw_from = cache->vertices;
        cl_data_shadow_count = cache->count;
    } else {
        g_misses++;
    }
    if (!ab_skip(AB_ISBUILD) && !hit)
        cl_data_shadow_count = 0;
    for (slot = 0; slot < SLOTS_PER_SECTOR && !ab_skip(AB_ISBUILD) && !hit; ++slot) {
        int interior = sector_interior(sector, slot);
        const InteriorMesh *mesh;

        if (interior < 0)
            continue;
        mesh = &g_interiors[interior];
        for (triangle = 0; triangle < mesh->num_triangles; ++triangle) {
            if (g_materials[mesh->triangle_material[triangle]].flags != 0)
                continue;
            if (!(dotproduct(&mesh->triangle_plane[triangle], (const vec3 *)light) < 0.0))
                continue;
            add_shadow_triangle(mesh, triangle, light);
        }
    }
    if (!hit && cache != NULL && !ab_skip(AB_ISBUILD)) {
        const int bytes = cl_data_shadow_count * (int)sizeof(vec3);

        /* Keep the list for the next frame, if the budget has room. A list that does not fit makes the entry invalid. */
        cache->valid = 0;
        if (cl_data_shadow_count > cache->capacity && g_cache_bytes + bytes - cache->capacity * (int)sizeof(vec3) <= CACHE_BUDGET) {
            vec3 *grown = (vec3 *)realloc(cache->vertices, (size_t)bytes);

            if (grown != NULL) {
                g_cache_bytes += bytes - cache->capacity * (int)sizeof(vec3);
                cache->vertices = grown;
                cache->capacity = cl_data_shadow_count;
            }
        }
        if (cl_data_shadow_count <= cache->capacity) {
            memcpy(cache->vertices, cl_data_shadow_list, (size_t)bytes);
            cache->count = cl_data_shadow_count;
            cache->epoch = g_epoch;
            cache->generation = g_sector_generation[sector];
            memcpy(cache->light, light, sizeof cache->light);
            for (slot = 0; slot < SLOTS_PER_SECTOR; ++slot)
                cache->interior[slot] = sector_interior(sector, slot);
            cache->valid = 1;
        }
    }
    glVertexPointer(3, GL_FLOAT, sizeof(vec3), draw_from);
    if (!ab_skip(AB_ISDRAW))
        glDrawArrays(GL_TRIANGLES, 0, cl_data_shadow_count);
    stoptimer(g_timerlist.renderinteriorshadow);
}

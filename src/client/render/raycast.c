/* The rays that find the sectors near the camera: 80 rows of 128 rays leave the camera in a cone,
 * and each ray marks the sectors that it crosses.
 */
#include "render/raycast.h"

#include <stdlib.h>

#include "area.h"
#include "client.h"
#include "render/raycast_sector.h"
#include "setup/frame_log.h"
#include "setup/timers.h"
#include "sr_runtime.h"
#include "vectors.h"

#define RAY_ROWS 0x50
#define RAY_COLUMNS 0x80
#define RAY_STEPS 0x30
#define RAY_END 0x30
#define BLOCK_KIND_MASK 0xe0000000u
#define BLOCK_SOLID 0x40000000u
#define BLOCK_LINK 0xc0000000u

/* Game functions of other files. */
#define g_sectors sr_data_area_sector.records

/* Mark the origin of a block that is a link to a larger block. The link holds the offset to the origin. */
static void add_link_origin(uint32_t word, int x, int y, int z)
{
    if ((word & BLOCK_KIND_MASK) == BLOCK_LINK)
        raycast_addsector(0, x - (int)(word & 0xff), y - (int)((word >> 16) & 0xff), z - (int)((word >> 8) & 0xff));
}

/* Mark what one ray crosses at a block of the ray. step is the number of the step along the ray.
 * The result is the step number to go on with: a ray ends at once in a solid block with no interior. */
static int mark_block(int step, int x, int y, int z)
{
    int cell;
    int sector = area_blocksector(0, x, y, z, &cell);
    uint32_t block, interior;

    if (sector == -1)
        return step;
    g_sectors[sector].near_camera = 1;
    if (step < 0x10) {
        g_sectors[sector].interior_used[(y & 7) >> 1] = 1;
    } else {
        g_sectors[sector].interior_used[0] = 1;
        g_sectors[sector].interior_used[1] = 1;
        g_sectors[sector].interior_used[2] = 1;
        g_sectors[sector].interior_used[3] = 1;
    }
    if (step < 2) {
        raycast_addsector(0, x, y + 1, z);
        raycast_addsector(0, x, y + 2, z);
        raycast_addsector(0, x, y + 3, z);
    }
    if (step < 4) {
        raycast_addsector(0, x - 8, y, z);
        raycast_addsector(0, x + 8, y, z);
        raycast_addsector(0, x, y, z - 8);
        raycast_addsector(0, x, y, z + 8);
    }
    block = g_sectors[sector].blocks[cell];
    interior = g_sectors[sector].interior[cell];
    add_link_origin(block, x, y, z);
    if (interior == 0 && (block & BLOCK_KIND_MASK) == BLOCK_SOLID)
        step = RAY_END;
    add_link_origin(interior, x, y, z);
    return step;
}

/* The rays next to each other cross the same blocks: at 10 blocks from the camera about 13 rays share a block. The marks of a block depend only on the
 * block and on the step class of the ray (the steps before 2, before 4, before 0x10, and the rest), so a block that a ray already marked with the same
 * or a wider set of marks needs no second lookup. The table lives for one call of render_raycast2. The result is the same as with no table, with
 * SR_RAY_CACHE=0 the table is off, to compare the two. */
enum { MARK_SLOT = 1, MARK_ALL = 2, MARK_ABOVE = 4, MARK_SIDES = 8 };
#define CACHE_SIZE 8192
typedef struct {
    int x, y, z;
    unsigned stamp;
    unsigned char done, ended;
} BlockMemo;
static BlockMemo g_memo[CACHE_SIZE];
static unsigned g_memo_stamp;
static int g_memo_on = -1;

static int marks_of_step(int step)
{
    if (step < 2)
        return MARK_SLOT | MARK_ABOVE | MARK_SIDES;
    if (step < 4)
        return MARK_SLOT | MARK_SIDES;
    return step < 0x10 ? MARK_SLOT : MARK_ALL;
}

static int step_after_block(int step, int x, int y, int z)
{
    BlockMemo *m;
    int need = marks_of_step(step), have;
    int result;

    if (g_memo_on == 0)
        return mark_block(step, x, y, z);
    m = &g_memo[((unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ (unsigned)z * 83492791u) & (CACHE_SIZE - 1)];
    if (m->stamp == g_memo_stamp && m->x == x && m->y == y && m->z == z) {
        have = m->done;
        /* All four interior slots include the one slot. */
        if (have & MARK_ALL)
            need &= ~MARK_SLOT;
        if ((need & ~have) == 0)
            return m->ended ? RAY_END : step;
        result = mark_block(step, x, y, z);
        m->done = (unsigned char)(m->done | marks_of_step(step));
        return result;
    }
    result = mark_block(step, x, y, z);
    m->x = x;
    m->y = y;
    m->z = z;
    m->stamp = g_memo_stamp;
    m->done = (unsigned char)marks_of_step(step);
    m->ended = result == RAY_END;
    return result;
}

/* Cast the rays of the view and mark the sectors that they cross. Each ray starts at the camera in
 * steps of 1/256 of a block, and it goes on for 48 steps. */
static int cast_rays(void)
{
    int row, column, steps = 0;

    for (row = 0; row < RAY_ROWS; row++) {
        for (column = 0; column < RAY_COLUMNS; column++) {
            vec3 dir, step;
            int px, py, pz, i;
            float scale;
            float step_x, step_y, step_z;

            dir.x = (float)(((float)column - 64.0) * 0.0078125);
            dir.y = (float)(((float)row - 40.0) * 0.0078125);
            dir.z = -0.5f;
            /* The cone of the rays has 90 degrees, and opens more for a wider view. */
            if (cl_data_audio_camera.projection > 1.0f) {
                dir.x *= cl_data_audio_camera.projection;
                dir.y *= cl_data_audio_camera.projection;
            }
            normalizevector(&dir, &dir);
            scalevector(&dir, &dir, 0.699999988079071f);
            projectvector(&step, &dir, cl_data_audio_camera.rot);
            px = (int)(long long)((cl_data_audio_camera.rot[2].x * 0.0 + cl_data_audio_camera.pos.x) *
                                  sr_data_area[0].inv_block_size * 256.0);
            py = (int)(long long)((cl_data_audio_camera.rot[2].y * 0.0 + cl_data_audio_camera.pos.y) *
                                  sr_data_area[0].inv_block_size * 256.0);
            pz = (int)(long long)((cl_data_audio_camera.rot[2].z * 0.0 + cl_data_audio_camera.pos.z) *
                                  sr_data_area[0].inv_block_size * 256.0);
            scale = (float)((float)(column & 7) + 248.0);
            step_x = step.x * scale;
            step_y = step.y * scale;
            step_z = step.z * scale;
            for (i = 0; i < RAY_STEPS; i++) {
                i = step_after_block(i, px >> 8, py >> 8, pz >> 8);
                steps++;
                px += (int)(long long)step_x;
                py += (int)(long long)step_y;
                pz += (int)(long long)step_z;
            }
        }
    }
    return steps;
}

#define SECTOR_RECORDS 0x2000
#define SECTOR_FLAGS 5

/* The marks of all sectors (near_camera and the four interior slots), to compare two casts. */
static void read_marks(int (*marks)[SECTOR_FLAGS])
{
    int i, k;

    for (i = 0; i < SECTOR_RECORDS; i++) {
        marks[i][0] = g_sectors[i].near_camera;
        for (k = 0; k < 4; k++)
            marks[i][k + 1] = g_sectors[i].interior_used[k];
    }
}

static void write_marks(int (*marks)[SECTOR_FLAGS])
{
    int i, k;

    for (i = 0; i < SECTOR_RECORDS; i++) {
        g_sectors[i].near_camera = marks[i][0];
        for (k = 0; k < 4; k++)
            g_sectors[i].interior_used[k] = marks[i][k + 1];
    }
}

/* SR_RAY_CACHE=2: cast the rays twice from the same state, without the table and with it, and count the sectors whose marks differ. A check for
 * any camera, with no need for two runs that must be the same. The time of the timer is the time of both casts. */
static int check_rays(int *different)
{
    static int before[SECTOR_RECORDS][SECTOR_FLAGS], reference[SECTOR_RECORDS][SECTOR_FLAGS], result[SECTOR_RECORDS][SECTOR_FLAGS];
    int steps, i, k;

    *different = 0;
    read_marks(before);
    g_memo_on = 0;
    cast_rays();
    read_marks(reference);
    write_marks(before);
    g_memo_on = 1;
    g_memo_stamp++;
    steps = cast_rays();
    read_marks(result);
    for (i = 0; i < SECTOR_RECORDS; i++)
        for (k = 0; k < SECTOR_FLAGS; k++)
            if (reference[i][k] != result[i][k]) {
                (*different)++;
                break;
            }
    return steps;
}

void __cdecl render_raycast2(void)
{
    static int mode = -1;
    int steps, different = 0;

    if (mode < 0) {
        const char *text = getenv("SR_RAY_CACHE");

        mode = text == NULL ? 1 : atoi(text);
    }
    starttimer(sr_data_timerlist.raycast);
    if (mode == 2) {
        steps = check_rays(&different);
    } else {
        g_memo_on = mode != 0;
        g_memo_stamp++;
        steps = cast_rays();
    }
    stoptimer(sr_data_timerlist.raycast);
    frame_log_note_rays(steps, different);
}

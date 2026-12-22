/* An optional log of the time of each frame and of the profiler timers. See frame_log.h. */
#include "setup/frame_log.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <string.h>

#include "client.h"
#include "bonds.h"
#include "render/lists.h"
#include "setup/ab_switch.h"
#include "setup/frame_log_gpu.h"
#include "setup/frame_log_win.h"

/* The state of the screen. The headers of these variables need other types, and the log reads only the numbers. */
extern int cl_data_render_width;
extern int cl_data_render_height;
extern int cl_data_screen_fullscreen;
#include "sr_os.h"
#include "sr_runtime.h"

/* The names of the timers are set by the first frames, so the first line of the file comes after this many frames. */
#define HEADER_FRAME 30

/* The first timer to log: all of them (the lower ones are for the physics, the higher ones for the passes of the frame). */
#define FIRST_TIMER 0

static double timer_ms(const Timer *t)
{
    const uint64_t total = (uint64_t)(uint32_t)t->total_hi << 32 | (uint32_t)t->total_lo;

    return (double)total * sr_data_sysinfo.ms_per_tick;
}

/* With SR_PHYS_HASH=1 the log has a hash of the physical state (particles, humans, items, objects) after each frame. Two builds that run the same
 * script with a fixed seed and a fixed tick clock must give the same column when their physics is the same. */
static uint32_t hash_words(uint32_t h, const void *data, size_t bytes)
{
    const uint32_t *w = (const uint32_t *)data;
    size_t i;

    for (i = 0; i < bytes / 4; i++)
        h = (h ^ w[i]) * 16777619u;
    return h;
}

/* The hash of each table apart, kept for the log: when two runs of the same script differ, these columns say which table differs first. */
static uint32_t hash_part[4];

static uint32_t physics_hash(void)
{
    static int on = -1;
    uint32_t h = 2166136261u;

    if (on < 0) {
        const char *text = getenv("SR_PHYS_HASH");

        on = text != NULL && atoi(text) != 0;
    }
    if (!on)
        return 0;
    {
        /* SR_PHYS_DUMP_FRAME=n writes the human and item tables at row n, so two runs that differ can be compared byte by byte. */
        static unsigned rows;
        const char *dump = getenv("SR_PHYS_DUMP_FRAME");

        if (dump != NULL && rows++ == (unsigned)atoi(dump)) {
            FILE *f = fopen("dump_humans.bin", "wb");

            if (f) { fwrite(&sr_humans[0], sizeof(sr_humans[0]), SR_MAX_HUMAN, f); fclose(f); }
            f = fopen("dump_items.bin", "wb");
            if (f) { fwrite(&sr_items[0], sizeof(sr_items[0]), SR_MAX_ITEM, f); fclose(f); }
        }
    }
    hash_part[0] = hash_words(2166136261u, &sr_particles[0], sizeof(sr_particles[0]) * (size_t)sr_numofparticles);
    hash_part[1] = hash_words(2166136261u, &sr_humans[0], sizeof(sr_humans[0]) * SR_MAX_HUMAN);
    hash_part[2] = hash_words(2166136261u, &sr_items[0], sizeof(sr_items[0]) * SR_MAX_ITEM);
    hash_part[3] = hash_words(2166136261u, &sr_objects[0], sizeof(sr_objects[0]) * SR_MAX_OBJECT);
    h = hash_words(h, &sr_particles[0], sizeof(sr_particles[0]) * (size_t)sr_numofparticles);
    h = hash_words(h, &sr_humans[0], sizeof(sr_humans[0]) * SR_MAX_HUMAN);
    h = hash_words(h, &sr_items[0], sizeof(sr_items[0]) * SR_MAX_ITEM);
    h = hash_words(h, &sr_objects[0], sizeof(sr_objects[0]) * SR_MAX_OBJECT);
    return h;
}

/* The position and the velocity of the human of the local player, with no rounding, so a test can compare the movement of two runs in numbers (a hash
 * only says that two runs differ). All zero when the player has no human. The movement test of the Fast profile reads these columns. */
typedef struct {
    float pos[3], vel[3];
    int on_ground;
} LocalHuman;

static LocalHuman local_human(void)
{
    LocalHuman r = {{0, 0, 0}, {0, 0, 0}, 0};
    const int player = cl_data_audio_camera.player;

    if (player >= 0 && sr_players[player].human_id >= 0) {
        const Human *h = &sr_humans[sr_players[player].human_id];

        r.pos[0] = h->pos.x, r.pos[1] = h->pos.y, r.pos[2] = h->pos.z;
        r.vel[0] = h->vel.x, r.vel[1] = h->vel.y, r.vel[2] = h->vel.z;
        r.on_ground = h->on_ground;
    }
    return r;
}

/* How much of the physics could sleep(the sleep of the fast mode). A particle is at rest when it moved less than REST_MOVE in a frame, for
 * REST_FRAMES frames in a row. A spring (a bond of type 0) is at rest when both of its particles are. The count runs only with SR_REST_LOG=1, as it
 * scans all the particles of each frame. */
#define REST_MOVE 0.0001f
#define REST_FRAMES 20

static float rest_prev[16384][3];
static unsigned char rest_run[16384];
static int rest_particles, rest_springs, all_springs;
/* How many particles moved less than 1e-6, 1e-5, 1e-4, 1e-3, 1e-2 and more, in the last frame. */
static int rest_bins[6];

static void rest_count(void)
{
    static int on = -1;
    int i;

    if (on < 0) {
        const char *text = getenv("SR_REST_LOG");

        on = text != NULL && atoi(text) != 0;
    }
    if (!on)
        return;
    rest_particles = rest_springs = all_springs = 0;
    memset(rest_bins, 0, sizeof rest_bins);
    for (i = 0; i < sr_numofparticles && i < 16384; i++) {
        const vec3 *p = &sr_particles[i].pos;
        const float dx = p->x - rest_prev[i][0], dy = p->y - rest_prev[i][1], dz = p->z - rest_prev[i][2];

        {
            const float d2 = dx * dx + dy * dy + dz * dz;
            int bin = d2 < 1e-12f ? 0 : d2 < 1e-10f ? 1 : d2 < 1e-8f ? 2 : d2 < 1e-6f ? 3 : d2 < 1e-4f ? 4 : 5;

            rest_bins[bin]++;
        }
        if (dx * dx + dy * dy + dz * dz < REST_MOVE * REST_MOVE) {
            if (rest_run[i] < 255)
                rest_run[i]++;
        } else {
            rest_run[i] = 0;
        }
        rest_prev[i][0] = p->x;
        rest_prev[i][1] = p->y;
        rest_prev[i][2] = p->z;
        if (rest_run[i] >= REST_FRAMES)
            rest_particles++;
    }
    for (i = 0; i < sr_numofbonds; i++) {
        const Bond *b = &sr_bonds[i];

        if (b->type != 0 || b->particle_a < 0 || b->particle_b < 0 || b->particle_a >= 16384 || b->particle_b >= 16384)
            continue;
        all_springs++;
        if (rest_run[b->particle_a] >= REST_FRAMES && rest_run[b->particle_b] >= REST_FRAMES)
            rest_springs++;
    }
}

static int log_enabled(void);

/* With SR_PASS_LOG=path the solver tells after each of its 32 passes how much the velocities still changed (the largest change, for the particles and
 * for the bones). Each tick is one line: 32 numbers for the particles, 32 for the bones, 32 counts of particles over 1e-4, 32 over 1e-5, and the number of particles. It shows how many passes could stop early (slice S13,
 * the Fast profile). The hook runs on the thread of the ticks, and nothing else writes the file. */
static FILE *pass_file;
static float pass_particles[32], pass_bones[32];
static int pass_over_a[32], pass_over_b[32], pass_total;

static void pass_probe(int pass, float particles, float bones, int over_a, int over_b, int total)
{
    int i;

    if (pass < 0 || pass >= 32 || pass_file == NULL)
        return;
    pass_particles[pass] = particles;
    pass_bones[pass] = bones;
    pass_over_a[pass] = over_a;
    pass_over_b[pass] = over_b;
    pass_total = total;
    if (pass != 31)
        return;
    for (i = 0; i < 32; i++)
        fprintf(pass_file, "%.3e,", (double)pass_particles[i]);
    for (i = 0; i < 32; i++)
        fprintf(pass_file, "%.3e,", (double)pass_bones[i]);
    for (i = 0; i < 32; i++)
        fprintf(pass_file, "%d,", pass_over_a[i]);
    for (i = 0; i < 32; i++)
        fprintf(pass_file, "%d,", pass_over_b[i]);
    fprintf(pass_file, "%d\n", pass_total);
}

/* With SR_BOND_PROFILE=path the solver runs one sweep for each bond type and this hook times the sweeps. Each tick is one line: the microseconds of
 * each of the 17 types over the 32 passes, then the number of bond calls of each type. The order of the bonds changes, so the physics of such a run is
 * not the normal one. */
static FILE *type_file;
static int64_t type_begin;
static double type_us[17];
static long type_calls[17];
static int type_passes;

static void type_probe(int type, int phase, int count)
{
    int64_t now = 0;
    int i;

    if (type < 0 || type >= 17 || type_file == NULL)
        return;
    os_qpc(&now);
    if (phase == 0) {
        type_begin = now;
        return;
    }
    type_us[type] += (double)(now - type_begin) * sr_data_sysinfo.ms_per_tick * 1000.0;
    type_calls[type] += count;
    if (type != 16 || ++type_passes < 32)
        return;
    type_passes = 0;
    for (i = 0; i < 17; i++)
        fprintf(type_file, "%.1f,", type_us[i]);
    for (i = 0; i < 17; i++)
        fprintf(type_file, "%ld%c", type_calls[i], i == 16 ? '\n' : ',');
    memset(type_us, 0, sizeof(type_us));
    memset(type_calls, 0, sizeof(type_calls));
}

static void pass_probe_install(void)
{
    const char *path = getenv("SR_PASS_LOG");
    const char *types = getenv("SR_BOND_PROFILE");

    if (types != NULL && types[0] != 0 && (type_file = fopen(types, "w")) != NULL)
        bond_type_probe = type_probe;

    if (path != NULL && path[0] != 0 && (pass_file = fopen(path, "w")) != NULL)
        bond_pass_probe = pass_probe;
}
static uint32_t ray_hash;

static int ray_steps, ray_different;

void frame_log_note_rays(int steps, int different)
{
    ray_steps = steps;
    ray_different = different;
    uint32_t h = 2166136261u;
    int i, n = sr_data_area[0].num_sectors;

    if (!log_enabled() || getenv("SR_PHYS_HASH") == NULL)
        return;
    for (i = 0; i < n; i++) {
        h = (h ^ (uint32_t)sr_data_area_sector.records[i].near_camera) * 16777619u;
        h = hash_words(h, sr_data_area_sector.records[i].interior_used, sizeof(sr_data_area_sector.records[i].interior_used));
    }
    ray_hash = h;
}

#define MARKS 3
#define ZONES 34
static int64_t zone_start[ZONES], zone_total[ZONES];
static int enabled = -1;

int frame_log_enabled(void)
{
    return log_enabled();
}

static int log_enabled(void)
{
    if (enabled < 0) {
        const char *text = getenv("SR_FRAME_LOG");

        enabled = text != NULL && atoi(text) != 0;
        pass_probe_install();
    }
    return enabled;
}

void frame_log_zone_begin(int zone)
{
    if (log_enabled() && zone >= 0 && zone < ZONES)
        os_qpc(&zone_start[zone]);
}

void frame_log_zone_end(int zone)
{
    int64_t now = 0;

    if (log_enabled() && zone >= 0 && zone < ZONES) {
        os_qpc(&now);
        zone_total[zone] += now - zone_start[zone];
    }
}
static int64_t marks[MARKS];
volatile int frame_log_phase;
static unsigned tick_clock[MARKS];

void frame_log_mark(int point)
{
    if (point >= 0 && point < MARKS)
    {
        os_qpc(&marks[point]);
        tick_clock[point] = sr_data_game.last_tick_ms;
    }
}

/* The names of the sub types of SDL_WINDOWEVENT, in the order of SDL 2. */
static const char *const k_window_event_names[] = {"none", "shown", "hidden", "exposed", "moved", "resized", "size_changed", "minimized", "maximized",
                                                    "restored", "enter", "leave", "focus_gained", "focus_lost", "close", "take_focus", "hit_test"};
static char g_events[256];
static int64_t g_start_qpc;

static int64_t cpu_total[CPU_STAGES];
static int64_t cpu_started;
static int cpu_current = -1;

void frame_log_cpu_stage(int stage)
{
    int64_t now = 0;

    if (!log_enabled() || stage < 0 || stage >= CPU_STAGES)
        return;
    os_qpc(&now);
    if (cpu_current >= 0)
        cpu_total[cpu_current] += now - cpu_started;
    cpu_current = stage;
    cpu_started = now;
}

void frame_log_window_event(int kind, int data1, int data2)
{
    char piece[64];
    int64_t now = 0;
    size_t used = strlen(g_events);

    if (!log_enabled())
        return;
    os_qpc(&now);
    if (g_start_qpc == 0)
        g_start_qpc = now;
    if (kind < 0 || kind >= (int)(sizeof k_window_event_names / sizeof k_window_event_names[0]))
        sprintf(piece, "event%d", kind);
    else if (kind == 4 || kind == 5 || kind == 6)
        sprintf(piece, "%s_%dx%d", k_window_event_names[kind], data1, data2);
    else
        strcpy(piece, k_window_event_names[kind]);
    /* An event of the same frame that does not fit is dropped: the log is for a person who reads the big steps. */
    if (used + strlen(piece) + 2 < sizeof g_events) {
        if (used != 0)
            g_events[used++] = '|';
        strcpy(g_events + used, piece);
    }
}

void frame_log_end_of_frame(void)
{
    {
        /* SR_MEM_PAGES=n writes the pages of .data that are in memory every n frames (mem_pages.bin), for tools/mem_tables.py. */
        static int every = -1;
        static unsigned count;

        if (every < 0) {
            const char *v = getenv("SR_MEM_PAGES");

            every = v != NULL ? atoi(v) : 0;
        }
        if (every > 0 && ++count % (unsigned)every == 0)
            frame_log_win_dump_pages("mem_pages.bin");
    }
    static FILE *file;
    static int64_t last;
    static int frames;
    int64_t now = 0;
    int i;

    if (!log_enabled())
        return;
    os_qpc(&now);
    if (g_start_qpc == 0)
        g_start_qpc = now;
    if (cpu_current >= 0)
        cpu_total[cpu_current] += now - cpu_started;
    cpu_current = -1;
    rest_count();
    frames++;
    if (frames == HEADER_FRAME) {
        {
            const char *name = getenv("SR_FRAME_LOG_FILE");

            file = fopen(name != NULL && name[0] != 0 ? name : "frame_log.csv", "w");
        }
        if (file == NULL) {
            enabled = 0;
            return;
        }
        fputs("period_ms,work_ms,ticks_ms,ticks_run,tick_ms,finish_ms,swap_ms,t_ms,gpu_ms,cpu_proc_ms,cpu_system_pct,ws_mb,page_faults,win_w,win_h,fullscreen,swap_interval,affinity,priority,events,z_client,z_host,z_bullets_events,z_sprites,z_effects,z_other,z_ai,z_cycle_recv,z_players,z_physics,z_logic,z_send,z_particles,z_objects,z_cityobjects,z_humans,z_items,z_bonds,z_expire,z_spare,z_bsim,z_bsetup,z_bsetupcopy,z_bsetuphuman,z_bloopcopy,z_bhuman,z_bwheel,z_btest,z_objupdate,z_objmove,z_objcontacts,z_objlevel,z_objwheels,z_objcar,n_bonds,n_dynamic_bonds,n_particles,phys_hash,ray_hash,ray_steps,ray_diff,ab_state,g_prep,g_depth,g_sectorshadow,g_interiorshadow,g_modelshadow,g_shadowmask,g_opaque,g_alpha,g_colorrest,g_display,ss_rebuilt,is_hits,is_misses,rest_particles,all_springs,rest_springs,mv6,mv5,mv4,mv3,mv2,mv1,pl_x,pl_y,pl_z,pl_vx,pl_vy,pl_vz,pl_ground,phase,h_particles,h_humans,h_items,h_objects,c_menus,c_textures,c_shadowbuild,c_camera,c_framelist,c_depth,c_color,c_sound,c_display,c_flush,c_ticks,c_finish,c_swap", file);
        for (i = FIRST_TIMER; i < sr_data_timerlist.numoftimers; i++)
            if (sr_data_timer[i].name[0] != 0)
                fprintf(file, ",%s", sr_data_timer[i].name);
        fputc('\n', file);
    }
    if (file != NULL && frames > HEADER_FRAME) {
        const double to_ms = sr_data_sysinfo.ms_per_tick;

        const double ticks_ms = (double)(marks[1] - marks[0]) * to_ms;
        /* The ticks that ran since the frame before, and the mean time of a tick. The count comes from the ticks themselves: with the ticks in a
         * thread most of them run during the draw, outside the two marks of the stage of the ticks. */
        static int last_sim_ticks;
        /* A new round writes 0 to the counter, so the difference can be below 0 once. */
        const int ticks_run = sr_data_area_sector.sim_ticks >= last_sim_ticks ? sr_data_area_sector.sim_ticks - last_sim_ticks : 0;

        last_sim_ticks = sr_data_area_sector.sim_ticks;

        fprintf(file, "%.2f,%d,%.2f,%d,%.2f,%.2f,%.2f", (double)(now - last) * to_ms,
                sr_data_debug.frame_ms[(sr_data_debug.frame_ms_index + 31) & 31], ticks_ms, ticks_run, ticks_run > 0 ? ticks_ms / ticks_run : 0.0,
                (double)(marks[2] - marks[1]) * to_ms, (double)(now - marks[2]) * to_ms);
        {
            /* The use of the CPU, the memory and the GPU, the state of the window, and the window events of this frame. */
            static FrameLogWinStats before;
            static int have_before;
            FrameLogWinStats after;
            double cpu_process_ms = 0.0, cpu_system_percent = 0.0;

            frame_log_win_sample(&after);
            if (have_before) {
                const double total = (double)(after.system_total_100ns - before.system_total_100ns);
                const double idle = (double)(after.system_idle_100ns - before.system_idle_100ns);

                cpu_process_ms = (double)(after.process_cpu_100ns - before.process_cpu_100ns) / 10000.0;
                if (total > 0.0)
                    cpu_system_percent = 100.0 * (1.0 - idle / total);
            }
            fprintf(file, ",%.1f,%.2f,%.2f,%.1f,%.1f,%d,%d,%d,%d,%d,%llx,%x,%s", (double)(now - g_start_qpc) * to_ms, frame_log_gpu_ms(), cpu_process_ms,
                    cpu_system_percent, (double)after.working_set_bytes / 1048576.0, have_before ? (int)(after.page_faults - before.page_faults) : 0,
                    cl_data_render_width, cl_data_render_height, cl_data_screen_fullscreen, sr_data_option.swap_interval, (unsigned long long)after.affinity_mask, (unsigned)after.priority_class, g_events);
            before = after;
            have_before = 1;
            g_events[0] = 0;
        }
        for (i = 0; i < ZONES; i++) {
            fprintf(file, ",%.2f", (double)zone_total[i] * to_ms);
            zone_total[i] = 0;
        }
        fprintf(file, ",%d,%d,%d,%u,%u,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", (int)sr_data_numofstaticbonds, (int)sr_data_numofdynamicbonds, (int)sr_numofparticles, (unsigned)physics_hash(),
                (unsigned)ray_hash, ray_steps, ray_different, ab_state(), frame_log_gpu_stage_ms(GPU_STAGE_PREP),
                frame_log_gpu_stage_ms(GPU_STAGE_DEPTH), frame_log_gpu_stage_ms(GPU_STAGE_SECTORSHADOW), frame_log_gpu_stage_ms(GPU_STAGE_INTERIORSHADOW),
                frame_log_gpu_stage_ms(GPU_STAGE_MODELSHADOW), frame_log_gpu_stage_ms(GPU_STAGE_SHADOWMASK), frame_log_gpu_stage_ms(GPU_STAGE_OPAQUE),
                frame_log_gpu_stage_ms(GPU_STAGE_ALPHA), frame_log_gpu_stage_ms(GPU_STAGE_COLORREST), frame_log_gpu_stage_ms(GPU_STAGE_DISPLAY), sector_shadow_rebuilt(), interior_shadow_hits(), interior_shadow_misses(), rest_particles, all_springs, rest_springs, rest_bins[0], rest_bins[1], rest_bins[2], rest_bins[3], rest_bins[4], rest_bins[5]);
        {
            const LocalHuman lh = local_human();

            fprintf(file, ",%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d", (double)lh.pos[0], (double)lh.pos[1], (double)lh.pos[2], (double)lh.vel[0], (double)lh.vel[1], (double)lh.vel[2], lh.on_ground);
            fprintf(file, ",%d", frame_log_phase);
            fprintf(file, ",%u,%u,%u,%u", hash_part[0], hash_part[1], hash_part[2], hash_part[3]);
        }
        for (i = 0; i < CPU_STAGES; i++) {
            fprintf(file, ",%.2f", (double)cpu_total[i] * to_ms);
            cpu_total[i] = 0;
        }
        for (i = FIRST_TIMER; i < sr_data_timerlist.numoftimers; i++)
            if (sr_data_timer[i].name[0] != 0)
                fprintf(file, ",%.2f", timer_ms(&sr_data_timer[i]));
        fputc('\n', file);
        if (frames % 60 == 0)
            fflush(file);
    }
    last = now;
}

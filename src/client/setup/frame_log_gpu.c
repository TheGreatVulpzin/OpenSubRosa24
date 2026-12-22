/* The time that the GPU takes for the frames, for the frame log. It uses a timer query of OpenGL (ARB_timer_query), one for each stage
 * of the frame, one after the other. The result of a frame is read two frames later, so the read never makes the CPU wait for the GPU. See
 * frame_log_gpu.h. */
#include "setup/frame_log_gpu.h"

#include <stdio.h>
#include <string.h>

#include "setup/frame_log.h"
#include "system_libs.h"

/* The calls of the timer query are loaded here by name, so this file needs no header of an extension loader. A build with no OpenGL library
 * has no timer query. */
#if defined(_WIN32) && defined(SR_CLIENT_NATIVE)
void *__stdcall wglGetProcAddress(const char *name);
#define LOAD_GL(name) wglGetProcAddress(name)
#else
#define LOAD_GL(name) ((void *)0)
#endif
typedef void(__stdcall *GenQueriesFn)(int count, unsigned *ids);
typedef void(__stdcall *BeginQueryFn)(unsigned target, unsigned id);
typedef void(__stdcall *EndQueryFn)(unsigned target);
typedef void(__stdcall *QueryResult32Fn)(unsigned id, unsigned name, unsigned *result);
typedef void(__stdcall *QueryResult64Fn)(unsigned id, unsigned name, unsigned long long *result);
static GenQueriesFn g_gen_queries;
static BeginQueryFn g_begin_query;
static EndQueryFn g_end_query;
static QueryResult32Fn g_get_result32;
static QueryResult64Fn g_get_result64;

#define QUERIES 3
#define TIME_ELAPSED 0x88BF
#define QUERY_RESULT 0x8866
#define QUERY_RESULT_AVAILABLE 0x8867
#define GL_EXTENSIONS_NAME 0x1F03
typedef unsigned GLuint;

static GLuint g_queries[QUERIES][GPU_STAGES];
static int g_used[QUERIES][GPU_STAGES];
static int g_index;
static int g_current = -1;
static int g_state; /* 0 not tried, 1 works, -1 not available */
static double g_stage_ms[GPU_STAGES];
static double g_last_ms = -1.0;

static void close_stage(void)
{
    if (g_current >= 0)
        g_end_query(TIME_ELAPSED);
    g_current = -1;
}

void frame_log_gpu_stage(int stage)
{
    if (g_state != 1 || !frame_log_enabled() || stage < 0 || stage >= GPU_STAGES)
        return;
    close_stage();
    g_begin_query(TIME_ELAPSED, g_queries[g_index][stage]);
    g_used[g_index][stage] = 1;
    g_current = stage;
}

void frame_log_gpu_begin(void)
{
    if (!frame_log_enabled())
        return;
    if (g_state == 0) {
        const char *extensions = (const char *)glGetString(GL_EXTENSIONS_NAME);
        const int has_timer = extensions != NULL && (strstr(extensions, "GL_ARB_timer_query") != NULL || strstr(extensions, "GL_EXT_timer_query") != NULL);

        if (has_timer) {
            g_get_result64 = (QueryResult64Fn)LOAD_GL("glGetQueryObjectui64v");
            if (g_get_result64 == 0)
                g_get_result64 = (QueryResult64Fn)LOAD_GL("glGetQueryObjectui64vEXT");
            g_gen_queries = (GenQueriesFn)LOAD_GL("glGenQueries");
            g_begin_query = (BeginQueryFn)LOAD_GL("glBeginQuery");
            g_end_query = (EndQueryFn)LOAD_GL("glEndQuery");
            g_get_result32 = (QueryResult32Fn)LOAD_GL("glGetQueryObjectuiv");
        }
        g_state = g_get_result64 != 0 && g_gen_queries != 0 && g_begin_query != 0 && g_end_query != 0 && g_get_result32 != 0 ? 1 : -1;
        if (g_state == 1)
            g_gen_queries(QUERIES * GPU_STAGES, &g_queries[0][0]);
        fprintf(stderr, "FRAMELOG gpu=%s version=%s timer_query=%d\n", (const char *)glGetString(0x1F01), (const char *)glGetString(0x1F02), g_state == 1);
    }
    if (g_state != 1)
        return;
    memset(g_used[g_index], 0, sizeof g_used[g_index]);
    g_current = -1;
    frame_log_gpu_stage(GPU_STAGE_PREP);
}

void frame_log_gpu_end(void)
{
    int oldest, stage, last = -1;
    GLuint available = 0;

    if (g_state != 1 || !frame_log_enabled())
        return;
    close_stage();
    g_index = (g_index + 1) % QUERIES;
    /* The slot that comes next holds the oldest frame: two frames ago. The queries end in order, so when the last stage has its result, all have. */
    oldest = g_index;
    for (stage = 0; stage < GPU_STAGES; stage++)
        if (g_used[oldest][stage])
            last = stage;
    if (last < 0)
        return;
    g_get_result32(g_queries[oldest][last], QUERY_RESULT_AVAILABLE, &available);
    if (!available)
        return;
    g_last_ms = 0.0;
    for (stage = 0; stage < GPU_STAGES; stage++) {
        unsigned long long nanoseconds = 0;

        g_stage_ms[stage] = 0.0;
        if (!g_used[oldest][stage])
            continue;
        g_get_result64(g_queries[oldest][stage], QUERY_RESULT, &nanoseconds);
        g_stage_ms[stage] = (double)nanoseconds / 1000000.0;
        g_last_ms += g_stage_ms[stage];
    }
    memset(g_used[oldest], 0, sizeof g_used[oldest]);
}

double frame_log_gpu_ms(void)
{
    return g_last_ms;
}

double frame_log_gpu_stage_ms(int stage)
{
    return stage >= 0 && stage < GPU_STAGES ? g_stage_ms[stage] : 0.0;
}

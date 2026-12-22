/* Islands of bonds, for a solver on more than one thread.
 *
 * Each pass of the solver reads velocities and only adds to the changes of the bodies that a bond holds (see bond_units in bonds.c). Two bonds that
 * share no body can run at the same time. If every body is touched by bonds of one thread only, and each thread keeps the bond order, every sum gets
 * its terms in the same order as in the normal loop, so the bits are the same.
 *
 * Each tick this file joins the bonds that share a unit (union find), and shares the islands among CHUNKS chunks by the estimated cost (the largest
 * island first, always into the lightest chunk). The chunk of a bond does not depend on the number of cores. With SR_ISLAND_LOG=path it writes one
 * line for each tick: the number of bonds, the number of islands, the total cost, the cost of the largest island, the number of workers of the tick, the
 * microseconds of the grouping, the cost of each chunk, and then the sums of the passes of that tick: their count, their microseconds, the part that the
 * thread of the tick works and the part that it waits for the others. That tells how much a split could gain, and where the time goes.
 *
 * With SR_SOLVER_THREADS=n the passes of a tick run on n worker threads and the thread of the tick. The chunks of a pass are taken one by one, in any
 * order, by whichever thread is free, and the thread of the tick waits until all are done. A worker spins for a short time after a pass, because the
 * next pass comes in a few tens of microseconds, and then sleeps on an event. The number of workers that a tick uses grows with its work, one for each
 * SR_SOLVER_MIN_US of a pass, and a worker that is not needed sleeps. A tick with little work (the total cost under SR_SOLVER_MIN_US for
 * each pass) stays on one thread, where a pass is shorter than a wake up.
 * With SR_SOLVER_REVERSE=1 the chunks run on one thread, from the last to the first. The hash must not change: that proves that no two chunks hold
 * the same body.
 */
#include "setup/bond_islands.h"
#include "setup/tick_thread.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>
#include <float.h>
#include <intrin.h>

#include "bonds.h"
#include "client.h"
#include "sr_runtime.h"

#define MAX_CHUNKS 64
#define KEYS (4u * 65536u)
#define MAX_BONDS 16384

/* The cost of one call of each bond type in nanoseconds, from the profile of the stress scene. A type that was not seen in
 * the profile gets a middle value. It decides only how the islands are shared, never the result. */
static const int type_cost[17] = {64, 500, 300, 4200, 20000, 200, 300, 300, 127, 82, 1200, 1400, 300, 500, 1000, 470, 200};

static uint32_t parent[KEYS];
static uint32_t stamp[KEYS];
static uint32_t generation;

static uint32_t find(uint32_t k)
{
    while (parent[k] != k) {
        parent[k] = parent[parent[k]];
        k = parent[k];
    }
    return k;
}

static void touch(uint32_t k)
{
    if (stamp[k] != generation) {
        stamp[k] = generation;
        parent[k] = k;
    }
}

static void join(uint32_t a, uint32_t b)
{
    a = find(a);
    b = find(b);
    if (a == b)
        return;
    /* The lower key becomes the root, so the result does not depend on the order of the calls. */
    if (a < b)
        parent[b] = a;
    else
        parent[a] = b;
}

static uint8_t chunk_of[MAX_BONDS];
static uint32_t root_of[MAX_BONDS];
static int cost_of[MAX_BONDS];

typedef struct {
    uint32_t root;
    long cost;
} Island;

static Island islands[MAX_BONDS];

static int by_cost(const void *x, const void *y)
{
    const Island *a = x, *b = y;

    if (a->cost != b->cost)
        return a->cost > b->cost ? -1 : 1;
    return a->root < b->root ? -1 : a->root > b->root;
}

static FILE *log_file;

int cl_solver_threads = -1;

#define MAX_WORKERS 15

static int worker_count;
static int chunk_count = 8; /* how many chunks a pass has: 4 for each thread, at least 8 */
static int reverse_chunks;
static long min_pass_ns = 80000;
static long spin_us = 150;
static HANDLE worker_thread[MAX_WORKERS];
static HANDLE worker_wake[MAX_WORKERS];
static volatile LONG worker_asleep[MAX_WORKERS];
static volatile LONG pass_generation, next_chunk, done_chunks, stopping;
static const uint16_t *pass_list;
static int pass_size;
static unsigned fpu_word;
static int threads_this_tick;
static volatile LONG active_workers; /* the workers that take part in this tick: the others sleep, so they take no core from the draw and the tick */
static long work_average; /* the average of the work of the last ticks, in ns of one pass, so the count of active workers does not jump from tick to tick */
static int work_average_ready;
static int chunks_ready; /* chunk_of is valid for this tick */
/* The second step of the count of workers: the time that the chunks really take. One tick in SAMPLE_EVERY is timed, and only by the thread of the tick, for
 * the chunks that it runs itself (a worker runs the same code as before, with no clock call: a timed chunk in a worker changed the physics). The ratio of
 * that time to the cost that the model gave those chunks becomes the scale of the model, so a slow PC or a busy one counts its work in its own time. The
 * count grows at once and falls one worker for each DOWN_GAP ticks that want fewer, as the thread pool of .NET does. A tick with no worker is not timed,
 * so the scale changes only when the work is big enough for the workers. */
#define SAMPLE_EVERY 8
#define DOWN_GAP 8
#define SCALE_MIN 250
#define SCALE_MAX 8000
static int sample_tick; /* this tick times the chunks of the thread of the tick */
static int64_t busy_ticks; /* the clock ticks of those chunks */
static long long own_model; /* the model cost of those chunks, in ns of one pass */
static long chunk_model[MAX_CHUNKS]; /* the model cost of each chunk for one pass, of this tick */
static long long sampled_model; /* own_model of the last tick that was timed, 0 when none waits */
static long cost_scale = 1000; /* measured time over model cost, times 1000 */
static int scale_ready;
static unsigned tick_counter;
static int down_count;
static LARGE_INTEGER qpc_freq;
/* Timers for the log (SR_ISLAND_LOG): where the time of a tick goes. The sums of the passes of a tick are written with the line of the next tick. */
static char pending_line[512];
static int pending_ready;
static int64_t acc_pass_count, acc_pass_ticks, acc_own_ticks, acc_wait_ticks;

static int64_t now_ticks(void)
{
    LARGE_INTEGER t;

    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

static void run_chunk(int chunk)
{
    const uint16_t *list = pass_list;
    const int n = pass_size;
    int k;

    for (k = 0; k < n; k++)
        if (chunk_of[list[k]] == chunk)
            bond_solve(list[k]);
}

/* Takes chunks until none is left. The chunk number is taken first and the list is read after it, so a thread that comes late reads the list of the
 * pass that its chunk belongs to. The caller sets the list, then resets the counters, so a claim of an old pass cannot run a new chunk with an old list. */
static void work_chunks(int timed)
{
    for (;;) {
        const LONG chunk = InterlockedIncrement(&next_chunk) - 1;

        if (chunk >= chunk_count)
            return;
        if (timed) {
            const int64_t t0 = now_ticks();

            run_chunk((int)chunk);
            busy_ticks += now_ticks() - t0;
            own_model += chunk_model[chunk];
        } else {
            run_chunk((int)chunk);
        }
        InterlockedIncrement(&done_chunks);
    }
}

static DWORD WINAPI worker_main(LPVOID arg)
{
    const int id = (int)(INT_PTR)arg;
    unsigned now;
    LONG seen = 0;

    _controlfp_s(&now, fpu_word, _MCW_PC | _MCW_RC | _MCW_EM);
    for (;;) {
        const int64_t limit = now_ticks() + (int64_t)spin_us * qpc_freq.QuadPart / 1000000;

        while (pass_generation == seen) {
            if (stopping)
                return 0;
            if (id < active_workers && now_ticks() < limit) {
                _mm_pause();
                continue;
            }
            InterlockedExchange(&worker_asleep[id], 1);
            if (pass_generation != seen) {
                InterlockedExchange(&worker_asleep[id], 0);
                break;
            }
            WaitForSingleObject(worker_wake[id], 20);
            InterlockedExchange(&worker_asleep[id], 0);
            if (stopping)
                return 0;
            break;
        }
        seen = pass_generation;
        if (id < active_workers)
            work_chunks(0);
    }
}

static void wake_workers(void)
{
    int i;

    for (i = 0; i < worker_count && i < active_workers; i++)
        if (worker_asleep[i])
            SetEvent(worker_wake[i]);
}

/* The most workers that "auto" starts, even on a PC with many processors. Measured on a PC with 16 threads (8 cores): 2, 4 and 8 workers gave the same
 * gain, and 14 gave less, because the workers took the cores of the draw and the tick. A fixed SR_SOLVER_THREADS=n is not limited by this. */
#define AUTO_MAX_WORKERS 8

/* The workers for "auto". A PC with up to 4 logical processors keeps 2 of them for the threads that already work (the thread of the draw and the thread
 * of the ticks; SR_SOLVER_RESERVE sets it, for a server it is 1), so a PC with 2 gets no worker and runs the solver as before. A larger PC uses half of
 * its logical processors, at most AUTO_MAX_WORKERS: a logical processor shares its core with another one, so a worker on each would not give twice the
 * work. */
static int auto_workers(void)
{
    DWORD_PTR process = 0, system = 0;
    const char *text = getenv("SR_SOLVER_RESERVE");
    const int reserve = text != NULL && text[0] != 0 ? atoi(text) : 2;
    int usable = 0, n;

    if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system))
        for (; process != 0; process >>= 1)
            usable += (int)(process & 1);
    n = usable <= 4 ? usable - reserve : usable / 2;
    return n < 0 ? 0 : n > AUTO_MAX_WORKERS ? AUTO_MAX_WORKERS : n;
}

static void start_workers(void)
{
    int i;

    QueryPerformanceFrequency(&qpc_freq);
    _controlfp_s(&fpu_word, 0, 0);
    for (i = 0; i < worker_count; i++) {
        worker_wake[i] = CreateEventA(NULL, FALSE, FALSE, NULL);
        worker_thread[i] = CreateThread(NULL, 1 << 20, worker_main, (LPVOID)(INT_PTR)i, 0, NULL);
        if (worker_thread[i] == NULL) {
            worker_count = i;
            break;
        }
    }
    fprintf(stderr, "bond_islands: the passes run on %d worker threads and the thread of the tick\n", worker_count);
}

static int pass_hook(int pass, const uint16_t *list, int count)
{
    int c, spins;
    int64_t t0 = 0, t1 = 0;

    (void)pass;
    if (!chunks_ready)
        return 0;
    if (reverse_chunks) {
        pass_list = list;
        pass_size = count;
        for (c = chunk_count - 1; c >= 0; c--)
            run_chunk(c);
        return 1;
    }
    if (!threads_this_tick)
        return 0;
    if (log_file != NULL)
        t0 = now_ticks();
    pass_list = list;
    pass_size = count;
    InterlockedExchange(&done_chunks, 0);
    InterlockedExchange(&next_chunk, 0);
    InterlockedIncrement(&pass_generation);
    wake_workers();
    work_chunks(sample_tick);
    if (log_file != NULL)
        t1 = now_ticks();
    /* A worker that holds a chunk can lose its core to another thread. Then the thread of the tick gives its core away, so the worker can finish. */
    for (spins = 0; done_chunks < chunk_count; spins++) {
        if (spins < 4000)
            _mm_pause();
        else
            SwitchToThread();
    }
    if (log_file != NULL) {
        const int64_t t2 = now_ticks();

        acc_pass_count++;
        acc_pass_ticks += t2 - t0;
        acc_own_ticks += t1 - t0;
        acc_wait_ticks += t2 - t1;
    }
    return 1;
}

static void tick_hook(void)
{
    const int count = sr_numofbonds;
    long chunk_cost[MAX_CHUNKS] = {0}, total = 0;
    int n, i, c, islands_n = 0;
    int64_t group_start = 0;

    if (log_file != NULL) {
        /* The line of the last tick gets the sums of its passes (in microseconds). */
        if (pending_ready) {
            fprintf(log_file, "%s,%lld,%lld,%lld,%lld,%ld\n", pending_line, (long long)acc_pass_count, (long long)(acc_pass_ticks * 1000000 / qpc_freq.QuadPart),
                    (long long)(acc_own_ticks * 1000000 / qpc_freq.QuadPart), (long long)(acc_wait_ticks * 1000000 / qpc_freq.QuadPart), cost_scale);
        }
        acc_pass_count = acc_pass_ticks = acc_own_ticks = acc_wait_ticks = 0;
        group_start = now_ticks();
    }
    if (sampled_model > 0 && own_model > 0) {
        /* The time of the chunks that the thread of the tick ran in the timed tick, against the cost that the model gave those chunks. */
        const long long busy_ns = (long long)busy_ticks * 1000000000LL / qpc_freq.QuadPart;
        long measured = (long)(busy_ns * 1000 / own_model);

        measured = measured < SCALE_MIN ? SCALE_MIN : measured > SCALE_MAX ? SCALE_MAX : measured;
        if (!scale_ready) {
            cost_scale = measured;
            scale_ready = 1;
        } else {
            cost_scale += (measured - cost_scale) / 4;
        }
    }
    sampled_model = 0;
    own_model = 0;
    busy_ticks = 0;
    sample_tick = (++tick_counter % SAMPLE_EVERY) == 0;
    threads_this_tick = 0;
    chunks_ready = 0;
    if (count > MAX_BONDS) {
        sample_tick = 0;
        return;
    }
    generation++;
    for (i = 0; i < count; i++) {
        unsigned keys[4];

        n = bond_units(i, keys);
        cost_of[i] = sr_bonds[i].type >= 0 && sr_bonds[i].type < 17 ? type_cost[sr_bonds[i].type] : 300;
        root_of[i] = 0xffffffffu;
        if (n == 0)
            continue;
        for (c = 0; c < n; c++)
            touch(keys[c]);
        for (c = 1; c < n; c++)
            join(keys[0], keys[c]);
    }
    /* One island for each root, with its cost. A key of a root is found again with find, so the list is sorted by cost below. */
    for (i = 0; i < count; i++) {
        unsigned keys[4];

        if (bond_units(i, keys) == 0)
            continue;
        root_of[i] = find(keys[0]);
    }
    {
        static uint32_t seen_stamp[KEYS];
        static int seen_index[KEYS];
        static uint32_t seen_generation;

        seen_generation++;
        for (i = 0; i < count; i++) {
            const uint32_t r = root_of[i];

            if (r == 0xffffffffu)
                continue;
            if (seen_stamp[r] != seen_generation) {
                seen_stamp[r] = seen_generation;
                seen_index[r] = islands_n;
                islands[islands_n].root = r;
                islands[islands_n].cost = 0;
                islands_n++;
            }
            islands[seen_index[r]].cost += cost_of[i] * 32L;
        }
        qsort(islands, (size_t)islands_n, sizeof(islands[0]), by_cost);
        /* The largest island first, always into the lightest chunk (the lowest number on a tie). */
        for (i = 0; i < islands_n; i++) {
            int best = 0;

            for (c = 1; c < chunk_count; c++)
                if (chunk_cost[c] < chunk_cost[best])
                    best = c;
            chunk_cost[best] += islands[i].cost;
            seen_index[islands[i].root] = best;
            total += islands[i].cost;
        }
        for (i = 0; i < count; i++)
            chunk_of[i] = root_of[i] == 0xffffffffu ? 0 : (uint8_t)seen_index[root_of[i]];
    }
    for (c = 0; c < chunk_count; c++)
        chunk_model[c] = chunk_cost[c] / 32;
    chunks_ready = 1;
    {
        /* The workers for this tick come from its work: one worker for each min_pass_ns of work in a pass, and none under one (the thread of the tick works too). The
         * work is averaged over a few ticks, and it counts at once when it grows, so a big tick does not wait for the average. */
        const long work = (long)((long long)(total / 32) * cost_scale / 1000);
        long target, wanted;

        if (!work_average_ready) {
            work_average = work;
            work_average_ready = 1;
        } else {
            work_average += (work - work_average) / 4;
        }
        target = work > work_average ? work : work_average;
        wanted = target / (min_pass_ns > 0 ? min_pass_ns : 1);
        if (wanted > worker_count)
            wanted = worker_count;
        if (wanted < 0)
            wanted = 0;
        if (wanted >= active_workers) {
            down_count = 0;
        } else if (++down_count >= DOWN_GAP) {
            down_count = 0;
            wanted = active_workers - 1;
        } else {
            wanted = active_workers;
        }
        InterlockedExchange(&active_workers, (LONG)wanted);
        threads_this_tick = wanted > 0;
        if (sample_tick)
            sampled_model = 1; /* own_model fills in while the passes run */
    }
    if (threads_this_tick)
        wake_workers();
    if (log_file != NULL) {
        int len = snprintf(pending_line, sizeof pending_line, "%d,%d,%ld,%ld,%d", count, islands_n, total, islands_n > 0 ? islands[0].cost : 0L,
                           (int)active_workers);

        /* Columns: bonds, islands, total cost, largest island, the workers that the tick uses, the microseconds that the grouping took, then the cost of each
         * chunk. The line gets the count of the passes, their microseconds, the part of it that the thread of the tick works and the part that it waits. */
        len += snprintf(pending_line + len, sizeof pending_line - (size_t)len, ",%lld",
                        (long long)((now_ticks() - group_start) * 1000000 / qpc_freq.QuadPart));
        for (c = 0; c < chunk_count && len < (int)sizeof pending_line - 16; c++)
            len += snprintf(pending_line + len, sizeof pending_line - (size_t)len, ",%ld", chunk_cost[c]);
        pending_ready = 1;
    }
}

void bond_islands_install(void)
{
    static int done;
    const char *path;

    if (done)
        return;
    done = 1;
    path = getenv("SR_ISLAND_LOG");
    QueryPerformanceFrequency(&qpc_freq);
    if (path != NULL && path[0] != 0)
        log_file = fopen(path, "w");
    path = getenv("SR_SOLVER_THREADS");
    if (path != NULL && strcmp(path, "auto") == 0)
        worker_count = auto_workers();
    else if (path != NULL && atoi(path) > 0)
        worker_count = atoi(path) > MAX_WORKERS ? MAX_WORKERS : atoi(path);
#ifdef SR_CLIENT_NATIVE
    /* No variable: the button Multithreading of the options decides. The key solverthreads of config.txt is for a player who knows what it does: 0 takes the
     * workers away, n sets n workers (at most MAX_WORKERS), and -1 (the default) lets "auto" choose. */
    else if ((path == NULL || path[0] == 0) && cl_multithreading != 0 && cl_solver_threads != 0)
        worker_count = cl_solver_threads > 0 ? (cl_solver_threads > MAX_WORKERS ? MAX_WORKERS : cl_solver_threads) : auto_workers();
#endif
    chunk_count = 4 * (worker_count + 1);
    if (chunk_count < 8)
        chunk_count = 8;
    if (chunk_count > MAX_CHUNKS)
        chunk_count = MAX_CHUNKS;
    path = getenv("SR_SOLVER_REVERSE");
    reverse_chunks = path != NULL && atoi(path) != 0;
    path = getenv("SR_SOLVER_MIN_US");
    if (path != NULL && path[0] != 0)
        min_pass_ns = atol(path) * 1000L;
    path = getenv("SR_SOLVER_SPIN_US");
    if (path != NULL && path[0] != 0)
        spin_us = atol(path);
    if (log_file == NULL && worker_count == 0 && !reverse_chunks)
        return;
    bond_tick_hook = tick_hook;
    bond_pass_hook = pass_hook;
    if (worker_count > 0)
        start_workers();
}

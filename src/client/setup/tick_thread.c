/* The thread of the ticks.
 *
 * The ticks of a frame run on a thread of their own. A tick needs nothing of the main thread: no SDL call (the input of the frame is polled
 * before, see input_frame.c) and no OpenGL call. The main thread waits for the ticks, or draws the copy of the world while they run
 * (tick_thread_async, see world_view.c).
 *
 * The x87 control word is per thread. The main thread sets the precision to 53 bits at start, so the new thread takes the same word.
 * Without it the float math of the physics would differ. */
#include "setup/tick_thread.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>

#include <windows.h>

#include "input/input_frame.h"
#include "render/world_view.h"
#include "setup/world_lock.h"

#define STACK_BYTES (16u * 1024u * 1024u)
#define CONTROL_MASK (_MCW_PC | _MCW_RC | _MCW_EM)

static int enabled = -1;
static HANDLE thread;
static HANDLE start_event;
static HANDLE done_event;
static HANDLE stop_event; /* set by the main thread when the draw ends */
static void (*job)(void);
static unsigned control_word;
static volatile DWORD thread_id;

int cl_multithreading = 1;

int threading_switch(const char *name)
{
    const char *value = getenv(name);

    if (value != NULL && value[0] != '\0')
        return value[0] >= '0' && value[0] <= '9' ? value[0] - '0' : 0;
#ifdef SR_CLIENT_NATIVE
    return cl_multithreading != 0;
#else
    return 0;
#endif
}

int tick_thread_enabled(void)
{
    if (enabled < 0) {
        enabled = threading_switch("SR_TICK_THREAD") == 1 && input_frame_enabled();
    }
    return enabled;
}

int tick_thread_async(void)
{
    static int async = -1;

    if (async < 0) {
        /* Mode 2 of the copy fills the live arrays with zeros, so the ticks cannot run in it. */
        async = threading_switch("SR_TICK_ASYNC") == 1 && tick_thread_enabled() && world_view_mode() == 1;
        if (async)
            world_lock_enable();
    }
    return async;
}

int tick_thread_active(void)
{
    return thread_id != 0 && GetCurrentThreadId() == thread_id;
}

static DWORD WINAPI tick_main(void *unused)
{
    unsigned now;

    (void)unused;
    _controlfp_s(&now, control_word, CONTROL_MASK);
    thread_id = GetCurrentThreadId();
    for (;;) {
        WaitForSingleObject(start_event, INFINITE);
        job();
        SetEvent(done_event);
    }
    return 0;
}

static int thread_start(void)
{
    start_event = CreateEventA(NULL, FALSE, FALSE, NULL);
    done_event = CreateEventA(NULL, FALSE, FALSE, NULL);
    stop_event = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (start_event == NULL || done_event == NULL || stop_event == NULL)
        return 0;
    _controlfp_s(&control_word, 0, 0);
    thread = CreateThread(NULL, STACK_BYTES, tick_main, NULL, 0, NULL);
    if (thread != NULL)
        fprintf(stderr, "tick_thread: the ticks run on their own thread\n");
    return thread != NULL;
}

static int running; /* the thread has a job that nobody waited for */

void tick_thread_start(void (*fn)(void))
{
    if (!tick_thread_enabled() || (thread == NULL && !thread_start())) {
        fn();
        return;
    }
    job = fn;
    running = 1;
    ResetEvent(stop_event);
    SetEvent(start_event);
}

void tick_thread_wait(void)
{
    if (!running)
        return;
    WaitForSingleObject(done_event, INFINITE);
    running = 0;
}

void tick_thread_finish(void)
{
    if (stop_event != NULL)
        SetEvent(stop_event);
    tick_thread_wait();
}

int tick_thread_should_stop(void)
{
    return stop_event == NULL || WaitForSingleObject(stop_event, 0) == WAIT_OBJECT_0;
}

void tick_thread_sleep(unsigned ms)
{
    if (stop_event != NULL)
        WaitForSingleObject(stop_event, ms);
    else
        Sleep(ms);
}

void tick_thread_run(void (*fn)(void))
{
    tick_thread_start(fn);
    tick_thread_wait();
}

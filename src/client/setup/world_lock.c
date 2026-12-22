/* The two locks that let the draw and the ticks run together.
 *
 * The main thread holds the sectors lock during the whole draw, because the draw reads the blocks, the lists of the sectors and the models
 * of the interiors in all its passes. A tick that edits a block (area.c) waits until the draw ends. This is rare, and a tick that does
 * not edit a block does not wait. The main thread holds the fx lock only during a pass that reads a pool of sprites. The ticks take it in
 * the functions that change a pool. A tick never takes the sectors lock while it holds the fx lock, and the main thread takes them in the
 * same order, so the two cannot wait for each other. */
#include "setup/world_lock.h"

#include <windows.h>

#include "sr_area_lock.h"

static CRITICAL_SECTION locks[2];
static int ready;
static volatile int on;

static void area_hook(int enter)
{
    if (enter)
        world_lock_enter(WORLD_LOCK_SECTORS);
    else
        world_lock_leave(WORLD_LOCK_SECTORS);
}

void world_lock_enable(void)
{
    if (!ready) {
        InitializeCriticalSection(&locks[0]);
        InitializeCriticalSection(&locks[1]);
        ready = 1;
    }
    sr_area_lock_hook = area_hook;
    on = 1;
}

int world_lock_enabled(void)
{
    return on;
}

void world_lock_enter(int which)
{
    if (on)
        EnterCriticalSection(&locks[which]);
}

void world_lock_leave(int which)
{
    if (on)
        LeaveCriticalSection(&locks[which]);
}

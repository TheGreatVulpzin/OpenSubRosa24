/* The input of the ticks. A frame runs its ticks one after the other in a burst, so the second tick polls the devices a few ms after the
 * first and finds nothing new: the key list is empty and the mouse did not move. This file keeps that behavior but polls the devices
 * once for each frame, on the main thread, and gives the ticks after the first a poll that calls no SDL. A tick then needs no SDL
 * call, which lets the ticks run on another thread. SR_INPUT_FRAME=1 turns it on. */
#include "input/input_frame.h"

#include <stdlib.h>
#include <string.h>

#include "client.h"
#include "input/key_events.h"
#include "input/keyboard.h"
#include "input/mouse.h"
#include "native/window_modes.h"
#include "setup/tick_thread.h"
#include "sr_runtime.h"

static int enabled = -1;
static int fresh;             /* the sample of this frame was not taken by a tick yet */
static int sampled_relative;  /* the mouse mode of the sample */
static int tracked_cursor;    /* the cursor flag that the mouse code saw last */
static double cursor_x;       /* the free cursor, in units of the 1024 by 640 canvas */
static double cursor_y;

int input_frame_enabled(void)
{
    if (enabled < 0) {
        enabled = threading_switch("SR_INPUT_FRAME") == 1;
    }
    return enabled;
}

/* The mouse polls of the game before this file. They are used when the switch is off. */
static void poll_mouse_original(int relative)
{
    if (relative)
        checkmouserelative();
    else
        checkmouse();
}

/* The game stays in the relative mode of SDL, so SDL keeps a position of its own that moves with every motion, also while the view turns, and
 * stops at the edge of the window. The position that checkmouse gives is then an old one: the cursor of a menu came at a fixed place, or
 * jumped between two places. The free cursor is kept here instead: it starts at the centre when it appears, and it moves with the motion. */
static void place_cursor(void)
{
    double dx = cl_data_input_mouse.dx;
    double dy = cl_data_input_mouse.dy;

#ifdef SR_CLIENT_NATIVE
    cl_window_motion(&dx, &dy);
#endif
    cursor_x += dx * INPUT_WIDTH / cl_data_render_width;
    cursor_y += dy * INPUT_HEIGHT / cl_data_render_height;
    if (cursor_x < 0.0)
        cursor_x = 0.0;
    if (cursor_y < 0.0)
        cursor_y = 0.0;
    if (cursor_x > INPUT_WIDTH - 1)
        cursor_x = INPUT_WIDTH - 1;
    if (cursor_y > INPUT_HEIGHT - 1)
        cursor_y = INPUT_HEIGHT - 1;
    cl_data_input_mouse.x = (int)cursor_x;
    cl_data_input_mouse.y = (int)cursor_y;
    cl_data_input_mouse.dx = 0;
    cl_data_input_mouse.dy = 0;
}

static void poll_mouse(int relative)
{
    checkmouserelative();
    if (!relative)
        place_cursor();
}

/* Drop the motion that SDL kept while the cursor was free, and keep the state of the mouse that the game has: a poll sets the buttons and the
 * releases, and a release that no tick saw would be lost. */
static void flush_motion(void)
{
    InputMouse keep = cl_data_input_mouse;
    InputMouse keep_previous = cl_data_input_mouse_previous;

    checkmouserelative();
    checkmouserelative();
    cl_data_input_mouse = keep;
    cl_data_input_mouse_previous = keep_previous;
}

/* The cursor flag changes in a tick (Tab, a click in a menu). When it does, drop the motion that SDL kept, and a cursor that appears starts at the
 * centre. The main thread calls this at the start of a frame and after the ticks. */
static void follow_cursor(void)
{
    int now = cl_data_input_cursor != 0;

    if (now == tracked_cursor)
        return;
    tracked_cursor = now;
    flush_motion();
    if (now) {
        cursor_x = INPUT_WIDTH / 2.0;
        cursor_y = INPUT_HEIGHT / 2.0;
        cl_data_input_mouse.x = (int)cursor_x;
        cl_data_input_mouse.y = (int)cursor_y;
    }
}

/* The game finds a key press as a change of the state of the key between two polls. A frame lasts 50 ms or more, and a tap can start and end
 * between two polls, so the press is lost (Tab and C seem not to work). The events of the frame tell which keys went down. A key that went
 * down and is up again is shown as down for this frame, and as up in the next one. */
static void latch_taps(void)
{
    int i;

    for (i = 0; i < cl_data_key_event_count; i++) {
        int scancode = cl_data_key_events[i].scancode;

        if (scancode > 3 && scancode < 323 && cl_data_keyboard[scancode] == 0)
            cl_data_keyboard[scancode] = 1;
    }
}

/* A frame whose ticks all came before the sample, or with no tick due, leaves its sample unused, and the next sample would write over it: a key
 * press (Tab, C), a click, a typed letter or a motion of the mouse in it would be lost. The next sample keeps them. */
enum { KEY_STATES = 323, MAX_EVENTS = 1024 };

typedef struct UnusedSample {
    unsigned char keys[KEY_STATES];
    unsigned char keys_before[KEY_STATES];
    KeyEvent events[MAX_EVENTS];
    int event_count;
    InputMouse mouse;
    InputMouse mouse_before;
} UnusedSample;

static UnusedSample unused;

static void keep_unused_sample(void)
{
    memcpy(unused.keys, cl_data_keyboard, KEY_STATES);
    memcpy(unused.keys_before, cl_data_prevkeyboard, KEY_STATES);
    unused.event_count = cl_data_key_event_count;
    if (unused.event_count > MAX_EVENTS)
        unused.event_count = MAX_EVENTS;
    memcpy(unused.events, cl_data_key_events, sizeof(KeyEvent) * (size_t)unused.event_count);
    unused.mouse = cl_data_input_mouse;
    unused.mouse_before = cl_data_input_mouse_previous;
}

/* After the poll of the keys and the events: the keys that went down in the unused sample stay down, the state before the poll is the one that a
 * tick saw last, and the typed letters of the unused sample come first. */
static void restore_unused_keys(void)
{
    int i, count;

    for (i = 0; i < KEY_STATES; i++) {
        if (unused.keys[i] != 0 && unused.keys_before[i] == 0)
            cl_data_keyboard[i] = 1;
    }
    memcpy(cl_data_prevkeyboard, unused.keys_before, KEY_STATES);
    count = cl_data_key_event_count;
    if (unused.event_count + count > MAX_EVENTS)
        count = MAX_EVENTS - unused.event_count;
    memmove(&cl_data_key_events[unused.event_count], &cl_data_key_events[0], sizeof(KeyEvent) * (size_t)count);
    memcpy(cl_data_key_events, unused.events, sizeof(KeyEvent) * (size_t)unused.event_count);
    cl_data_key_event_count = unused.event_count + count;
    cl_data_key_event_next = 0;
}

void input_frame_sample(void)
{
    int carry;
    unsigned extra;

    if (!input_frame_enabled())
        return;
    carry = fresh;
    if (carry)
        keep_unused_sample();
    checksystemmessages();
    checkkeyboard();
    latch_taps();
    if (carry)
        restore_unused_keys();
    follow_cursor();
    sampled_relative = cl_data_input_cursor == 0;
    /* A click that ended before this poll still counts as a press for this frame. */
    extra = input_frame_mouse_downs();
    if (carry)
        extra |= unused.mouse.buttons & ~unused.mouse_before.buttons;
    mouse_set_extra_buttons(extra);
    poll_mouse(sampled_relative);
    mouse_set_extra_buttons(0);
    if (carry) {
        InputMouse *mouse = &cl_data_input_mouse;

        /* The release of a button is a change from the state that a tick saw last. The motion of the unused sample is added. */
        cl_data_input_mouse_previous = unused.mouse_before;
        mouse->left_released = !mouse->left && unused.mouse_before.left == 1;
        mouse->right_released = !mouse->right && unused.mouse_before.right == 1;
        if (sampled_relative) {
            mouse->dx += unused.mouse.dx;
            mouse->dy += unused.mouse.dy;
        }
    }
    fresh = 1;
}

void input_frame_after_ticks(void)
{
    if (!input_frame_enabled())
        return;
    follow_cursor();
}

/* The code of a tick before the poll (the keys Tab and C, the menus) reads the keys and the mouse of the sample, and the poll comes later in the
 * tick. The first tick of a frame must see the press that the sample found. A later tick must not see it again: its code before the poll would
 * run the same press a second time (Tab opened and closed the menu in a frame of two ticks, and C turned the map on and off). So a tick after
 * the first starts with the keys and the mouse as they were at the end of the tick before. */
void input_frame_tick_begin(void)
{
    if (!input_frame_enabled() || fresh)
        return;
    checkkeyboard_held();
    checkmouse_held(cl_data_input_cursor == 0);
}

void input_frame_poll(void)
{
    int relative = cl_data_input_cursor == 0;

    if (!input_frame_enabled()) {
        checksystemmessages();
        checkkeyboard();
        poll_mouse_original(relative);
        return;
    }
    if (fresh) {
        fresh = 0;
        /* The first tick changed the mouse mode after the sample. Only the mouse needs a new poll. */
        if (relative != sampled_relative) {
            /* The thread of the ticks must not call SDL: it keeps the sample until the next frame. */
            if (tick_thread_active())
                checkmouse_held(relative);
            else
                poll_mouse(relative);
        }
        return;
    }
    checksystemmessages_held();
    checkkeyboard_held();
    checkmouse_held(relative);
}

void input_frame_flush_mouse(void)
{
    if (!input_frame_enabled()) {
        checkmouserelative();
        checkmouserelative();
        return;
    }
    /* The motion that SDL kept goes in follow_cursor, on the main thread. */
    checkmouse_held(1);
}

/* The system events of a frame and the letters of the text input.
 *
 * checksystemmessages reads the SDL events: the wheel, the key presses (up to 1024 for each
 * frame) and the request to quit. getinputletter turns the key presses into letters and the
 * keys that edit the text into codes.
 */
#include "input/key_events.h"

#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include "system_libs.h"
#include "client.h"
#include "setup/frame_log.h"
#include "setup/game.h"
#include "sr_runtime.h"

#define EVENT_QUIT 0x100
#define EVENT_WINDOW 0x200
#define EVENT_KEY_DOWN 0x300
#define EVENT_MOUSE_DOWN 0x401
#define EVENT_WHEEL 0x403
#define MAX_KEY_EVENTS 0x400
#define SHIFT_MODS 3       /* the left and the right shift */
#define MESSAGE_DELAY_MS 10
#define FIRST_LETTER 0x20  /* the space */
#ifdef SR_CLIENT_NATIVE
#define LAST_LETTER 0x7e   /* ~: the letters of the layout that come after z ({, |, }, ~) */
#else
#define LAST_LETTER 0x7a   /* z */
#endif
#define LETTER_DELETE 10
#define LETTER_DONE 11
#define LETTER_NEXT 12
#define LETTER_PREVIOUS 13
#define NO_LETTER (-1)

/* The part of an SDL event that the client reads. A key event has the scancode, the key code
 * and the modifiers. A wheel event has its y steps at the place of the key code. */
typedef struct SdlEvent {
    uint32_t type;
    uint8_t pad_04[12];
    int scancode;
    int key;
    uint16_t mod;
    uint8_t pad_1a[30];
} SdlEvent;

enum {
    SCAN_RETURN = 0x28, SCAN_ESCAPE = 0x29, SCAN_BACKSPACE = 0x2a, SCAN_TAB = 0x2b,
    SCAN_INSERT = 0x49, SCAN_HOME = 0x4a, SCAN_DELETE = 0x4c, SCAN_END = 0x4d,
    SCAN_RIGHT = 0x4f, SCAN_LEFT = 0x50, SCAN_LEFT_SHIFT = 0xe1,
};

#ifdef SR_CLIENT_NATIVE
/* The text of the keyboard layout and the clipboard.
 *
 * The letter of a key press comes from the key code, and the shifted letter from a table of a US
 * keyboard. A key that the layout writes with AltGr or on a key that a US keyboard has not (the "/"
 * of a Brazilian ABNT2 keyboard) gives a code that the game ignores. The system also sends a text
 * event with the letters that the layout writes. This code gives those letters to the game as key
 * presses, drops the key press of the same key, and adds Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A.
 * The key list and the text field are the same as before: getinputletter does not know it. */
#define EVENT_TEXT_INPUT 0x303
#define TEXT_OFFSET 12     /* the text of a text event, 32 bytes */
#define CTRL_MODS 0xc0     /* the left and the right control */
#define ALT_MODS 0x300     /* the left and the right alt (AltGr is control with the right alt) */
#define FIRST_PRINTABLE 0x20
#define LAST_PRINTABLE 0x7e
#define QUEUE_SIZE 2048

char * __cdecl SDL_GetClipboardText(void);
int __cdecl SDL_SetClipboardText(const char *);
void __cdecl SDL_free(void *);

static struct { int scancode, key; } text_queue[QUEUE_SIZE];
static int text_head, text_tail;
static SdlEvent held_event;
static int has_held_event;

static void queue_key(int scancode, int key)
{
    if ((text_tail + 1) % QUEUE_SIZE == text_head)
        return;
    text_queue[text_tail].scancode = scancode;
    text_queue[text_tail].key = key;
    text_tail = (text_tail + 1) % QUEUE_SIZE;
}

static void queue_text(const char *text, size_t size)
{
    size_t i;

    for (i = 0; i < size && text[i] != '\0'; i++)
        if ((unsigned char)text[i] >= FIRST_PRINTABLE && (unsigned char)text[i] <= LAST_PRINTABLE)
            queue_key(0, (unsigned char)text[i]);
}

/* A Ctrl shortcut of a text field. The result is 1 when the key was one of them. */
static int text_shortcut(int key)
{
    int start = cl_data_textinput_start, end = cl_data_textinput_end;
    size_t length = strlen(cl_data_textinput_text);

    if (start > end) {
        int swap = start;
        start = end;
        end = swap;
    }
    if (start < 0)
        start = 0;
    if ((size_t)end > length)
        end = (int)length;
    switch (key) {
    case 'v': {
        char *clip = SDL_GetClipboardText();

        if (clip != NULL) {
            queue_text(clip, strlen(clip));
            SDL_free(clip);
        }
        return 1;
    }
    case 'c':
    case 'x':
        if (end > start) {
            char copy[sizeof cl_data_textinput_text];

            memcpy(copy, cl_data_textinput_text + start, (size_t)(end - start));
            copy[end - start] = '\0';
            SDL_SetClipboardText(copy);
            if (key == 'x')
                queue_key(SCAN_BACKSPACE, 0);
        }
        return 1;
    case 'a':
        cl_data_textinput_start = 0;
        cl_data_textinput_end = (int)length;
        return 1;
    }
    return 0;
}

/* The next event of the system, with the text of the layout in place of the key press. */
static int poll_event(SdlEvent *event)
{
    for (;;) {
        if (text_head != text_tail) {
            memset(event, 0, sizeof *event);
            event->type = EVENT_KEY_DOWN;
            event->scancode = text_queue[text_head].scancode;
            event->key = text_queue[text_head].key;
            text_head = (text_head + 1) % QUEUE_SIZE;
            return 1;
        }
        if (has_held_event) {
            *event = held_event;
            has_held_event = 0;
        } else if (SDL_PollEvent(event) == 0) {
            return 0;
        }
        if (event->type == EVENT_TEXT_INPUT) {
            queue_text((const char *)event + TEXT_OFFSET, 32);
            continue;
        }
        if (event->type == EVENT_KEY_DOWN) {
            if ((event->mod & CTRL_MODS) != 0 && (event->mod & ALT_MODS) == 0) {
                if (text_shortcut(event->key))
                    continue;
                return 1;
            }
            if (event->key >= FIRST_PRINTABLE && event->key <= LAST_PRINTABLE) {
                /* The text event of this key comes next. It has the letter of the layout. */
                if (SDL_PollEvent(&held_event) != 0)
                    has_held_event = 1;
                if (has_held_event && held_event.type == EVENT_TEXT_INPUT)
                    continue;
            }
        }
        return 1;
    }
}
#else
#define poll_event SDL_PollEvent
#endif

/* The buttons of the mouse that went down in the events of the frame, as an SDL button mask (left 1, middle 2, right 4). */
static unsigned frame_mouse_downs;

unsigned input_frame_mouse_downs(void)
{
    return frame_mouse_downs;
}

/* Read the events of this frame. The wheel steps add to the mouse, the key presses go into
 * the key list and a quit request sets the back flag of the menus. */
void __cdecl checksystemmessages(void)
{
    SdlEvent event;

    if (cl_data_message_delay != 0)
        SDL_Delay(MESSAGE_DELAY_MS);
    cl_data_key_event_count = 0;
    cl_data_key_event_next = 0;
    frame_mouse_downs = 0;
    while (poll_event(&event) != 0) {
        if (event.type == EVENT_WHEEL) {
            if (event.key < 0)
                cl_data_input_mouse.wheel_down -= event.key;
            if (event.key > 0)
                cl_data_input_mouse.wheel_up += event.key;
        }
        if (event.type == EVENT_KEY_DOWN && cl_data_key_event_count < MAX_KEY_EVENTS) {
            KeyEvent *key = &cl_data_key_events[cl_data_key_event_count++];

            key->scancode = event.scancode;
            key->key = event.key;
            key->mod = event.mod;
        }
        if (event.type == EVENT_WINDOW)
            frame_log_window_event(event.pad_04[8], event.scancode, event.key);
        if (event.type == EVENT_MOUSE_DOWN && (event.scancode & 0xff) >= 1 && (event.scancode & 0xff) <= 3)
            frame_mouse_downs |= 1u << ((event.scancode & 0xff) - 1);
        if (event.type == EVENT_QUIT)
            cl_data_audio_menu_back = 1;
    }
    updateplayticket();
}

/* A poll with no new event: the key list is empty. A tick after the first of a frame uses this, so it calls no SDL. */
void __cdecl checksystemmessages_held(void)
{
    cl_data_key_event_count = 0;
    cl_data_key_event_next = 0;
    updateplayticket();
}

/* The letter of a key with shift on a US keyboard. */
static int shifted(int letter)
{
    static const char from[] = "0123456789-=/,.;'";
    static const char to[] = ")!@#$%^&*(_+?<>:\"";
    const char *at;

    if (letter >= 'a' && letter <= 'z')
        return toupper(letter);
    at = strchr(from, letter);
    return at != NULL && *at != '\0' ? to[at - from] : letter;
}

/* Keep the start and the end of the selection in the text. */
static void clamp_selection(void)
{
    if (cl_data_textinput_start < 0)
        cl_data_textinput_start = 0;
    if (strlen(cl_data_textinput_text) < (size_t)cl_data_textinput_start)
        cl_data_textinput_start = (int)strlen(cl_data_textinput_text);
    if (cl_data_textinput_end < 0)
        cl_data_textinput_end = 0;
    if (strlen(cl_data_textinput_text) < (size_t)cl_data_textinput_end)
        cl_data_textinput_end = (int)strlen(cl_data_textinput_text);
}

/* The next letter of the key presses of this frame, or NO_LETTER when there is none. Backspace
 * and Delete give LETTER_DELETE, Return and Escape give LETTER_DONE, Tab gives LETTER_NEXT
 * (LETTER_PREVIOUS with shift). Insert switches the overwrite mode. Home, End and the arrows
 * move the cursor: without shift the selection ends at the cursor. Keys with a code out of
 * FIRST_LETTER to LAST_LETTER give nothing. The argument is not used. */
int __cdecl getinputletter(int wait)
{
    (void)wait;
    for (;;) {
        const KeyEvent *key;
        int shift;

        clamp_selection();
        if (cl_data_key_event_next >= cl_data_key_event_count)
            return NO_LETTER;
        key = &cl_data_key_events[cl_data_key_event_next++];
        shift = (key->mod & SHIFT_MODS) != 0;
        switch (key->scancode) {
        case SCAN_DELETE:
        case SCAN_BACKSPACE:
            return LETTER_DELETE;
        case SCAN_LEFT_SHIFT:
            continue;
        case SCAN_RETURN:
        case SCAN_ESCAPE:
            return LETTER_DONE;
        case SCAN_TAB:
            return shift ? LETTER_PREVIOUS : LETTER_NEXT;
        case SCAN_INSERT:
            cl_data_textinput_overwrite ^= 1;
            continue;
        case SCAN_HOME:
            cl_data_textinput_end = 0;
            break;
        case SCAN_END:
            cl_data_textinput_end = (int)strlen(cl_data_textinput_text);
            break;
        case SCAN_LEFT:
            if (cl_data_textinput_end > 0)
                cl_data_textinput_end--;
            break;
        case SCAN_RIGHT:
            if ((size_t)cl_data_textinput_end < strlen(cl_data_textinput_text))
                cl_data_textinput_end++;
            break;
        default:
            if (key->key >= FIRST_LETTER && key->key <= LAST_LETTER)
                return shift ? shifted(key->key) : key->key;
            continue;
        }
        if (!shift)
            cl_data_textinput_start = cl_data_textinput_end;
    }
}

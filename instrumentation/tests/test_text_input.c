/* The text input of the native client (src/client/input/key_events.c): the letters of the keyboard
 * layout, the Ctrl shortcuts and the old key press path. SDL is a script of events, so the test needs
 * no window and no game file. Build and run: tools\test_text_input.bat */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/client/input/key_events.c"

#define KMOD_SHIFT 0x1
#define KMOD_LCTRL 0x40
#define KMOD_RALT 0x200

static int failures;
#define CHECK(cond, what)                                              \
    do {                                                               \
        if (cond) printf("PASS: %s\n", what);                          \
        else { printf("FAIL: %s\n", what); failures++; }               \
    } while (0)

/* Scripted SDL. */
static SdlEvent script[64];
static int script_count, script_next;
static char clipboard_in[256];
static char clipboard_out[256];

void __cdecl SDL_Delay(uint32_t ms) { (void)ms; }
void __cdecl updateplayticket(void) {}
void frame_log_window_event(int event, int data1, int data2) { (void)event; (void)data1; (void)data2; }
int __cdecl SDL_PollEvent(void *event)
{
    if (script_next >= script_count)
        return 0;
    memcpy(event, &script[script_next++], sizeof(SdlEvent));
    return 1;
}
char * __cdecl SDL_GetClipboardText(void)
{
    char *copy = malloc(strlen(clipboard_in) + 1);
    strcpy(copy, clipboard_in);
    return copy;
}
int __cdecl SDL_SetClipboardText(const char *text)
{
    strncpy(clipboard_out, text, sizeof clipboard_out - 1);
    return 0;
}
void __cdecl SDL_free(void *p) { free(p); }

static void reset(void)
{
    memset(script, 0, sizeof script);
    script_count = script_next = 0;
    text_head = text_tail = has_held_event = 0;
    clipboard_in[0] = clipboard_out[0] = '\0';
    cl_data_textinput_text[0] = '\0';
    cl_data_textinput_start = cl_data_textinput_end = 0;
}
static void key(int scancode, int code, int mod)
{
    SdlEvent *e = &script[script_count++];
    e->type = EVENT_KEY_DOWN;
    e->scancode = scancode;
    e->key = code;
    e->mod = (uint16_t)mod;
}
static void text(const char *s)
{
    SdlEvent *e = &script[script_count++];
    e->type = EVENT_TEXT_INPUT;
    strncpy((char *)e + TEXT_OFFSET, s, 31);
}
/* The letters that getinputletter gives for the events of the script, as a string. */
static const char *letters(void)
{
    static char out[128];
    int n = 0, c;

    checksystemmessages();
    while ((c = getinputletter(0)) != NO_LETTER && n < 120)
        out[n++] = c == LETTER_DELETE ? '<' : c == LETTER_DONE ? '!' : (char)c;
    out[n] = '\0';
    return out;
}

int main(void)
{
    /* The "/" key of an ABNT2 keyboard: a key code that the game ignored, and the text of the layout. */
    reset(); key(0x87, 0x40000087, 0); text("/");
    CHECK(strcmp(letters(), "/") == 0, "the ABNT2 slash key writes /");

    /* A letter: the key press and the text event are one letter. */
    reset(); key(0x04, 'a', 0); text("a");
    CHECK(strcmp(letters(), "a") == 0, "a letter is typed once");

    /* AltGr+Q (control and right alt): the key is q, the layout writes /. */
    reset(); key(0xe0, 0x400000e0, KMOD_LCTRL); key(0xe6, 0x400000e6, KMOD_LCTRL | KMOD_RALT);
    key(0x14, 'q', KMOD_LCTRL | KMOD_RALT); text("/");
    CHECK(strcmp(letters(), "/") == 0, "AltGr+Q writes / and not q");

    /* Shift and a key of the layout: the text is already shifted. */
    reset(); key(0xe1, 0x400000e1, KMOD_SHIFT); key(0x33, ';', KMOD_SHIFT); text(":");
    CHECK(strcmp(letters(), ":") == 0, "Shift+; writes the text of the layout");

    /* The braces and the tilde, after z. */
    reset(); text("{|}~");
    CHECK(strcmp(letters(), "{|}~") == 0, "the letters after z are accepted");

    /* Letters that the font cannot show are dropped. */
    reset(); text("a\xc3\xa7z");
    CHECK(strcmp(letters(), "az") == 0, "a letter outside ASCII is dropped");

    /* A key press with no text event after it (a key made by a program): the old path. */
    reset(); key(0x05, 'b', 0);
    {
        SdlEvent *wheel = &script[script_count++];
        wheel->type = EVENT_WHEEL;
        wheel->key = 2;
    }
    cl_data_input_mouse.wheel_up = 0;
    CHECK(strcmp(letters(), "b") == 0 && cl_data_input_mouse.wheel_up == 2, "a key with no text event keeps its letter and the next event");

    /* Return and Backspace are not text. */
    reset(); key(0x2a, 0x8, 0); key(0x28, 0xd, 0);
    CHECK(strcmp(letters(), "<!") == 0, "backspace and return still edit");

    /* Ctrl+V: only the letters that the font shows. */
    reset(); strcpy(clipboard_in, "ab/{~\r\nz\xc3\xa7"); key(0x19, 'v', KMOD_LCTRL);
    CHECK(strcmp(letters(), "ab/{~z") == 0, "Ctrl+V pastes the clipboard");

    /* Ctrl+C copies the selection and writes nothing. */
    reset(); strcpy(cl_data_textinput_text, "hello world"); cl_data_textinput_start = 0; cl_data_textinput_end = 5;
    key(0x06, 'c', KMOD_LCTRL);
    CHECK(strcmp(letters(), "") == 0 && strcmp(clipboard_out, "hello") == 0, "Ctrl+C copies the selection");

    /* Ctrl+X copies and deletes. */
    reset(); strcpy(cl_data_textinput_text, "hello world"); cl_data_textinput_start = 6; cl_data_textinput_end = 11;
    key(0x1b, 'x', KMOD_LCTRL);
    CHECK(strcmp(letters(), "<") == 0 && strcmp(clipboard_out, "world") == 0, "Ctrl+X copies and deletes");

    /* A selection from right to left. */
    reset(); strcpy(cl_data_textinput_text, "hello world"); cl_data_textinput_start = 5; cl_data_textinput_end = 0;
    key(0x06, 'c', KMOD_LCTRL); letters();
    CHECK(strcmp(clipboard_out, "hello") == 0, "Ctrl+C works with the selection reversed");

    /* Ctrl+A selects the whole text. */
    reset(); strcpy(cl_data_textinput_text, "hello world"); key(0x04, 'a', KMOD_LCTRL); letters();
    CHECK(cl_data_textinput_start == 0 && cl_data_textinput_end == 11, "Ctrl+A selects all");

    /* Nothing selected: Ctrl+C leaves the clipboard. */
    reset(); strcpy(cl_data_textinput_text, "hello"); strcpy(clipboard_out, "keep"); key(0x06, 'c', KMOD_LCTRL); letters();
    CHECK(strcmp(clipboard_out, "keep") == 0, "Ctrl+C with no selection keeps the clipboard");

    printf(failures ? "%d CHECK(S) FAILED\n" : "ALL TEXT INPUT CHECKS PASSED\n", failures);
    return failures != 0;
}

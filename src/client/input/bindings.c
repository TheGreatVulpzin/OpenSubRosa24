/* The keys that the player chooses.
 *
 * The game asks for an action, and the table gives the key or the mouse button of it. A key is an SDL scancode: the place of the key on the
 * keyboard, not its letter, so the start values keep their places on every keyboard layout. The menu shows the letter of the layout.
 *
 * Two actions can have the same key. The menu shows them in red and does not stop the player. Escape, the function keys, the digits
 * of the phone and the keypad of the helicopter do not change, and the menus and the editors always read the fixed keys.
 */
#ifdef SR_CLIENT_NATIVE
#include "input/bindings.h"

#include <stdio.h>
#include <string.h>

#include "audio/sound.h"
#include "audio/sound_create.h"
#include "client.h"
#include "input/key_events.h"
#include "input/mouse.h"
#include "menu/draw.h"
#include "menu/items.h"
#include "options.h"
#include "render/draw2d.h"
#include "render/text.h"
#include "render/view.h"
#include "setup/simulation.h"
#include "system_libs.h"
#include "textures/opengl.h"

enum { KEY_LIMIT = 323, NAME_SIZE = 24, ROWS = 14, MOUSE_MASK_BITS = 16, FIRST_ACTION_ITEM = 2, NO_ACTION = -1, ITEM_KEY = 1, CLEAR_BITS = 0x4100 };

typedef struct Binding {
    const char *key;   /* the key of config.txt, or NULL when the voice options hold the code */
    const char *label; /* the text of the menu */
    int start;
    int code;
} Binding;

static Binding bindings[ACTION_COUNT] = {
    {"bind_forward=", "Walk Forwards", KEY_W, KEY_W},
    {"bind_back=", "Walk Backwards", KEY_S, KEY_S},
    {"bind_left=", "Strafe Left", KEY_A, KEY_A},
    {"bind_right=", "Strafe Right", KEY_D, KEY_D},
    {"bind_jump=", "Jump/Brake", KEY_SPACE, KEY_SPACE},
    {"bind_crouch=", "Crouch", KEY_CONTROL, KEY_CONTROL},
    {"bind_fire=", "Fire/Use Item", BIND_MOUSE, BIND_MOUSE},
    {"bind_look=", "Freelook (Hold)", BIND_MOUSE + 2, BIND_MOUSE + 2},
    {"bind_gear=", "Shift Gears (Hold)", BIND_MOUSE + 2, BIND_MOUSE + 2},
    {"bind_use=", "Interact", KEY_E, KEY_E},
    {"bind_reload=", "Load/Unload", KEY_R, KEY_R},
    {"bind_swap=", "Swap Hands", KEY_F, KEY_F},
    {"bind_drop=", "Drop Held Item", KEY_GRAVE, KEY_GRAVE},
    {"bind_other_hand=", "Use Left Hand (Hold)", KEY_SHIFT, KEY_SHIFT},
    {"bind_leave=", "Leave Team (Hold)", KEY_DELETE, KEY_DELETE},
    {"bind_slot1=", "Inventory Slot 1", KEY_1, KEY_1},
    {"bind_slot2=", "Inventory Slot 2", KEY_2, KEY_2},
    {"bind_slot3=", "Inventory Slot 3", KEY_3, KEY_3},
    {"bind_slot4=", "Inventory Slot 4", KEY_4, KEY_4},
    {"bind_slot5=", "Inventory Slot 5", KEY_5, KEY_5},
    {"bind_menu=", "Open Shop/Base Menu", KEY_TAB, KEY_TAB},
    {"bind_info=", "Show Map/Info", KEY_C, KEY_C},
    {"bind_chat=", "Open Chat", KEY_RETURN, KEY_RETURN},
    {NULL, "Push to Talk", KEY_V, KEY_V},
    {"bind_talk=", "Normal Voice Modifier", KEY_T, KEY_T},
    {"bind_yell=", "Yell Voice Modifier", KEY_Y, KEY_Y},
    {"bind_whisper=", "Whisper Voice Modifier", KEY_U, KEY_U},
};

/* Escape and the keys F1 to F12 have a fixed use. */
static int code_is_valid(int code)
{
    if (code >= BIND_MOUSE)
        return code < BIND_MOUSE + BIND_MOUSE_BUTTONS;
    return code >= KEY_A && code < KEY_LIMIT && code != KEY_ESCAPE && !(code >= 58 && code <= 69);
}

static int code_down(const uint8_t *keys, const InputMouse *mouse, int code)
{
    if (code >= BIND_MOUSE)
        return (mouse->buttons >> (code - BIND_MOUSE)) & 1;
    return keys[code] != 0;
}

/* The voice options have a key and a mask of mouse buttons. The menu shows the lowest button when the mask has one. */
static int voice_code(void)
{
    int bit;

    for (bit = 0; bit < MOUSE_MASK_BITS; bit++)
        if ((sr_data_option.voicemb >> bit) & 1)
            return BIND_MOUSE + bit;
    return sr_data_option.voicekey;
}

static int action_code(int action)
{
    return action == ACTION_VOICE ? voice_code() : bindings[action].code;
}

/* A new key or button for the voice replaces the two old ones. */
void binding_set(int action, int code)
{
    if (action == ACTION_VOICE) {
        sr_data_option.voicekey = code < BIND_MOUSE ? code : 0;
        sr_data_option.voicemb = code < BIND_MOUSE ? 0 : 1 << (code - BIND_MOUSE);
    } else {
        bindings[action].code = code;
    }
}

int binding_held(int action)
{
    return code_down(cl_data_keyboard, &cl_data_input_mouse, action_code(action));
}

int binding_pressed(int action)
{
    return binding_held(action) && !code_down(cl_data_prevkeyboard, &cl_data_input_mouse_previous, action_code(action));
}

/* The key that opens the chat. A letter in the text field of a menu does not open it. */
int chat_key_pressed(void)
{
    return binding_pressed(ACTION_CHAT) && (cl_data_audio_input_blocked == 0 || bindings[ACTION_CHAT].code == KEY_RETURN);
}

void bindings_reset(void)
{
    int i;

    for (i = 0; i < ACTION_COUNT; i++)
        binding_set(i, bindings[i].start);
}

/* config.txt can hold any number: a code that is not a key gives the start value. The voice options read and write their own key. */
void bindings_load_save(int save, void *file)
{
    int i;

    if (!save)
        bindings_reset();
    for (i = 0; i < ACTION_COUNT; i++) {
        if (bindings[i].key == NULL)
            continue;
        option_int(&bindings[i].code, bindings[i].key, save, file);
        if (!code_is_valid(bindings[i].code))
            bindings[i].code = bindings[i].start;
    }
}

/* The name of a key or a button. A key with a sign in ASCII shows the sign of the layout of the player. */
static void code_name(int code, char *name)
{
    static const char *const buttons[BIND_MOUSE_BUTTONS] = {"Left-click", "Middle-click", "Right-click", "Mouse 4", "Mouse 5"};
    static const struct {
        int code;
        const char *name;
    } keys[] = {
        {40, "Enter"}, {42, "Backspace"}, {43, "Tab"}, {44, "Space"}, {53, "Tilde"}, {56, "Slash"}, {57, "Caps Lock"}, {70, "Print Screen"},
        {71, "Scroll Lock"}, {72, "Pause"}, {73, "Insert"}, {74, "Home"}, {75, "Page Up"}, {76, "Delete"}, {77, "End"},
        {78, "Page Down"}, {79, "Right"}, {80, "Left"}, {81, "Down"}, {82, "Up"}, {83, "Num Lock"}, {84, "Pad Slash"},
        {85, "Pad *"}, {86, "Pad -"}, {87, "Pad +"}, {88, "Pad Enter"}, {99, "Pad ."}, {224, "Ctrl"}, {225, "Shift"},
        {226, "Alt"}, {227, "Win"}, {228, "Right Ctrl"}, {229, "Right Shift"}, {230, "Right Alt"}, {231, "Right Win"},
    };
    int sign, i;

    if (code >= BIND_MOUSE + BIND_MOUSE_BUTTONS) {
        sprintf(name, "Mouse %d", code - BIND_MOUSE + 1);
        return;
    }
    if (code >= BIND_MOUSE) {
        strcpy(name, buttons[code - BIND_MOUSE]);
        return;
    }
    for (i = 0; i < (int)(sizeof keys / sizeof keys[0]); i++) {
        if (keys[i].code == code) {
            strcpy(name, keys[i].name);
            return;
        }
    }
    if (code >= KEY_PAD_1 && code <= KEY_PAD_0) {
        sprintf(name, "Pad %d", (code - KEY_PAD_1 + 1) % 10);
        return;
    }
    sign = SDL_GetKeyFromScancode(code);
    if (sign >= 'a' && sign <= 'z')
        sign -= 'a' - 'A';
    /* The slash starts a format code in a text of the game. */
    if (sign > ' ' && sign < 127 && sign != '/')
        sprintf(name, "%c", sign);
    else
        sprintf(name, "Key %d", code);
}

/* A help line has at most three names, so the last names stay valid for a while. */
const char *binding_name(int action)
{
    static char names[8][NAME_SIZE];
    static unsigned next;
    char *name = names[next++ & 7];

    code_name(action_code(action), name);
    return name;
}

/* The key or button that went down in this poll, 0 for none, or -1 for Escape. */
static int captured_code(void)
{
    unsigned down = cl_data_input_mouse.buttons & ~cl_data_input_mouse_previous.buttons;
    int code;

    if (input_pressed(KEY_ESCAPE))
        return -1;
    for (code = KEY_A; code < KEY_LIMIT; code++)
        if (code_is_valid(code) && input_pressed(code))
            return code;
    for (code = 0; code < BIND_MOUSE_BUTTONS; code++)
        if ((down >> code) & 1)
            return BIND_MOUSE + code;
    return 0;
}

/* The free look works on foot and in a helicopter, and the gears in a car. The two never work at the same time, so they can share a key. */
static int never_together(int a, int b)
{
    return (a == ACTION_LOOK && b == ACTION_GEAR) || (a == ACTION_GEAR && b == ACTION_LOOK);
}

static int code_is_shared(int action)
{
    int i;

    for (i = 0; i < ACTION_COUNT; i++)
        if (i != action && action_code(i) == action_code(action) && !never_together(i, action))
            return 1;
    return 0;
}

static float row_x(int action)
{
    return action < ROWS ? 64.0f : 544.0f;
}

static float row_y(int action)
{
    return (float)(96 + action % ROWS * 32);
}

/* Item 0 is Back, item 1 is Reset to Defaults, and each action has one item with the name of its key. */
static void menu_items(int waiting)
{
    int i;

    cl_data_menu_item_count = 0;
    createmenubutton("Back", 4.0f, 4.0f, 160.0f, 20.0f, 16.0f, 0, 1.0f, 1.0f, 1.0f, 1.0f);
    setmenuitem(ITEM_KEY, KEY_ESCAPE);
    createmenubutton("Reset to Defaults", 640.0f, 4.0f, 160.0f, 20.0f, 16.0f, 2, 1.0f, 1.0f, 1.0f, 1.0f);
    for (i = 0; i < ACTION_COUNT; i++) {
        float other = i != waiting && code_is_shared(i) ? 0.25f : 1.0f;

        char text[NAME_SIZE + 8];

        sprintf(text, i == waiting ? "> %s <" : "%s", binding_name(i));
        createmenubutton(text, (float)(row_x(i) + 232.0), row_y(i), 160.0f, 24.0f, 16.0f, 0, 1.0f,
                         other, other, 1.0f);
    }
}

/* A label can have a slash, so it is never the format of the text. */
static void menu_texts(void)
{
    int i;

    drawtext("Key Bindings", 512.0f, 48.0f, 24.0f, 1, 1.0f, 1.0f, 1.0f, 1.0f);
    for (i = 0; i < ACTION_COUNT; i++)
        drawtext("/s", row_x(i), (float)(row_y(i) + 4.0), 16.0f, 0, 1.0f, 1.0f, 1.0f, 1.0f, bindings[i].label);
}

/* While an action waits for its key the items do not read the input. After it, the items wait until the button is up, so the click that became
 * a binding does not press an item too. */
void bindingsmenu(void)
{
    int waiting = NO_ACTION, settle = 0, i;

    resetmenuitems();
    while (!cl_data_menu_items[0].pressed && !cl_data_audio_menu_back) {
        menu_items(waiting);
        checksystemmessages();
        checkkeyboard();
        checkmouse();
        if (waiting != NO_ACTION) {
            int code = captured_code();

            if (code > 0)
                binding_set(waiting, code);
            if (code != 0) {
                waiting = NO_ACTION;
                settle = 1;
            }
        } else if (settle) {
            settle = cl_data_input_mouse.buttons != 0;
        } else {
            checkmenuitems();
            if (cl_data_menu_items[1].pressed)
                bindings_reset();
            for (i = 0; i < ACTION_COUNT; i++)
                if (cl_data_menu_items[FIRST_ACTION_ITEM + i].pressed)
                    waiting = i;
            for (i = 1; i < FIRST_ACTION_ITEM + ACTION_COUNT; i++)
                cl_data_menu_items[i].pressed = 0;
        }
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(CLEAR_BITS);
        setuptextdisplay();
        drawmenuitems();
        menu_texts();
        drawmousecursor(cl_data_input_mouse.x, cl_data_input_mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);
        SDL_GL_SwapWindow(cl_data_audio_window);
        if (sr_data_game.running != 0)
            checksimulation(0);
    }
    resetmenuitems();
    /* A crash does not lose the keys. */
    loadsaveoptions(1);
}
#endif

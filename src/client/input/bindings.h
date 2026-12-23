/* The actions of the player and the key or mouse button of each one. See bindings.c. */
#ifndef CL_INPUT_BINDINGS_H
#define CL_INPUT_BINDINGS_H

#include "input/keyboard.h"
#include "sr_runtime.h"

/* A binding below this number is an SDL scancode. From it on, the binding is a mouse button: the number is the bit of the SDL button mask. */
enum { BIND_MOUSE = 1000, BIND_MOUSE_BUTTONS = 5 };

/* The slots 1 to 5 stay together and in order. The key of ACTION_VOICE is in the voice options, so the voice menu and the key menu change the same one. */
typedef enum GameAction {
    ACTION_FORWARD, ACTION_BACK, ACTION_LEFT, ACTION_RIGHT, ACTION_JUMP, ACTION_CROUCH, ACTION_FIRE, ACTION_LOOK,
    ACTION_GEAR,
    ACTION_USE, ACTION_RELOAD, ACTION_SWAP, ACTION_DROP, ACTION_OTHER_HAND, ACTION_LEAVE,
    ACTION_SLOT_1, ACTION_SLOT_2, ACTION_SLOT_3, ACTION_SLOT_4, ACTION_SLOT_5,
    ACTION_MENU, ACTION_INFO, ACTION_CHAT, ACTION_VOICE, ACTION_TALK, ACTION_YELL, ACTION_WHISPER,
    ACTION_COUNT
} GameAction;

/* The start value of each action. */
enum {
    DEFAULT_ACTION_FORWARD = KEY_W, DEFAULT_ACTION_BACK = KEY_S, DEFAULT_ACTION_LEFT = KEY_A, DEFAULT_ACTION_RIGHT = KEY_D,
    DEFAULT_ACTION_JUMP = KEY_SPACE, DEFAULT_ACTION_CROUCH = KEY_CONTROL, DEFAULT_ACTION_USE = KEY_E, DEFAULT_ACTION_RELOAD = KEY_R,
    DEFAULT_ACTION_SWAP = KEY_F, DEFAULT_ACTION_DROP = KEY_GRAVE, DEFAULT_ACTION_OTHER_HAND = KEY_SHIFT, DEFAULT_ACTION_LEAVE = KEY_DELETE,
    DEFAULT_ACTION_SLOT_1 = KEY_1, DEFAULT_ACTION_MENU = KEY_TAB, DEFAULT_ACTION_INFO = KEY_C, DEFAULT_ACTION_TALK = KEY_T,
    DEFAULT_ACTION_YELL = KEY_Y, DEFAULT_ACTION_WHISPER = KEY_U
};

#ifdef SR_CLIENT_NATIVE
/* Tell if the key of the action is down now, and if it went down in this poll. */
int binding_held(int action);
int binding_pressed(int action);
int chat_key_pressed(void);
/* The text of the key of an action, in letters that the fonts have. */
const char *binding_name(int action);
/* Give an action a key or a mouse button. */
void binding_set(int action, int code);
/* Set all actions to their start values, and read or write them in config.txt. */
void bindings_reset(void);
void bindings_load_save(int save, void *file);
/* The menu that changes the keys. It returns when the player leaves it. */
void bindingsmenu(void);

#define action_held(action) binding_held(action)
#define action_pressed(action) binding_pressed(action)
#define slot_held(slot) binding_held(ACTION_SLOT_1 + (slot))
#define fire_held() binding_held(ACTION_FIRE)
#define look_held() binding_held(ACTION_LOOK)
#define gear_held() binding_held(ACTION_GEAR)
#else
#define action_held(action) cl_data_keyboard[DEFAULT_##action]
#define action_pressed(action) input_pressed(DEFAULT_##action)
#define slot_held(slot) cl_data_keyboard[KEY_1 + (slot)]
#define fire_held() cl_data_input_mouse.left
#define look_held() cl_data_input_mouse.right
#define gear_held() cl_data_input_mouse.right
#define chat_key_pressed() input_pressed(KEY_RETURN)
#define binding_name(action) NAME_##action
#define NAME_ACTION_RELOAD "R"
#define NAME_ACTION_SWAP "F"
#define NAME_ACTION_DROP "Tilde"
#define NAME_ACTION_OTHER_HAND "Shift"
#define NAME_ACTION_FIRE "Left-click"
#define NAME_ACTION_SLOT_2 "2"
#define NAME_ACTION_SLOT_5 "5"
#define NAME_ACTION_MENU "Tab"
#endif

#endif /* CL_INPUT_BINDINGS_H */

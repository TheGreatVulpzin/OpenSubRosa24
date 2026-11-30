/* The window modes of the native client: Window, Fullscreen and Borderless Window. See window_modes.c. */
#ifndef CL_NATIVE_WINDOW_MODES_H
#define CL_NATIVE_WINDOW_MODES_H

#ifdef SR_CLIENT_NATIVE
#include <stdint.h>

enum { WINDOW_MODE_WINDOW, WINDOW_MODE_FULLSCREEN, WINDOW_MODE_BORDERLESS };

/* The key "borderless" of config.txt: 1 with "fullscreen" 1 is the Borderless Window mode. */
extern int cl_window_borderless;

/* The mode of the settings. Call it before the window exists. It also says which mode the window has. */
int cl_window_mode_from_settings(void);
/* The mode that the window has now. */
int cl_window_mode_actual(void);
/* The flags for SDL_CreateWindow. */
uint32_t cl_window_create_flags(void);
/* The render size is the size of the drawing area of the window. Call it after a change of the window. */
void cl_window_read_size(void);
/* Keep the mode and the size in the settings and change the window at once. */
void cl_window_apply(int mode, int width, int height);
#endif

#endif /* CL_NATIVE_WINDOW_MODES_H */

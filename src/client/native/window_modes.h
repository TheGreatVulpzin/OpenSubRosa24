/* The window modes of the native client: Window, Fullscreen and Borderless Window. See window_modes.c. */
#ifndef CL_NATIVE_WINDOW_MODES_H
#define CL_NATIVE_WINDOW_MODES_H

#ifdef SR_CLIENT_NATIVE
#include <stdint.h>

enum { WINDOW_MODE_WINDOW, WINDOW_MODE_FULLSCREEN, WINDOW_MODE_BORDERLESS };

/* The key "borderless" of config.txt: 1 with "fullscreen" 1 is the Borderless Window mode. */
extern int cl_window_borderless;
/* The key "scale" of config.txt: 1 (the default) keeps the monitor mode and stretches the frame in the two full
 * screen modes. 0 gives the old way: Fullscreen changes the monitor to the chosen resolution, and the
 * Borderless Window draws at the size of the desktop. */
extern int cl_window_scale;
/* The key "dpiaware" of config.txt: 1 (the default) asks Windows to give the game real pixels on a
 * desktop with display scaling (125 percent and more). 0 leaves it to Windows, as the old SDL did. */
extern int cl_window_dpi_aware;
/* The keys "inset" and "layered" of config.txt (tests for a window that Windows captures as a stale frame).
 * inset=1: the Borderless Window is a window with no border and no SDL full screen, one pixel lower than the
 * desktop, so the driver does not treat it as a full screen. layered=1: the window gets the layered style
 * (full opacity) before the OpenGL context exists. The key "vsync" sets the swap interval of the window. */
extern int cl_window_inset;
extern int cl_window_layered;
/* Call it between SDL_CreateWindow and SDL_GL_CreateContext, and after the context. */
void cl_window_before_context(void);
void cl_window_after_create(void);
/* Call it before SDL_Init: it sets the SDL hints that the settings ask for. */
void cl_window_before_init(void);

/* The mode of the settings. Call it before the window exists. It also says which mode the window has. */
int cl_window_mode_from_settings(void);
/* The mode that the window has now. */
int cl_window_mode_actual(void);
/* The flags for SDL_CreateWindow. */
uint32_t cl_window_create_flags(void);
/* Set the render size (the chosen resolution, or the size of the window). Call it after a change of the window. */
void cl_window_read_size(void);
/* The size for SDL_CreateWindow: the chosen size in the Window mode, else the size of the desktop. */
void cl_window_create_size(int *width, int *height);
/* Keep the mode and the size in the settings and change the window at once. */
void cl_window_apply(int mode, int width, int height);
/* The swap of the window. A frame at a smaller resolution than the window is stretched first. */
void cl_window_swap(void *window);
/* A mouse position in the window to a position in the frame of the game, and the other way. */
void cl_window_mouse(int *x, int *y);
void cl_window_to_window(int x, int y, int *window_x, int *window_y);
/* A motion in window pixels to a motion in pixels of the frame of the game. */
void cl_window_motion(double *dx, double *dy);
#endif

#endif /* CL_NATIVE_WINDOW_MODES_H */

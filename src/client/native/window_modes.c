/* The window modes of the native client.
 *
 * The original game has a window and a real full screen that changes the mode of the monitor. A change
 * between the two applies at the next start. This file adds a third mode, the Borderless Window (the
 * window of the size of the desktop, with no border and no change of the monitor), and applies every
 * change at once. The settings keep "fullscreen" as before, so the original game still starts in full
 * screen when "fullscreen" is 1. The new key "borderless" says which full screen it is.
 */
#ifdef SR_CLIENT_NATIVE
#include "native/window_modes.h"

#include "client.h"
#include "setup/game.h"
#include "sr_runtime.h"
#include "system_libs.h"

#define SDL_FLAG_FULLSCREEN 0x1u
#define SDL_FLAG_OPENGL 0x2u
#define SDL_FLAG_FULLSCREEN_DESKTOP 0x1001u
#define SDL_CENTERED 0x2fff0000

/* The part of SDL_DisplayMode that this file sets. The format and the refresh rate 0 mean "any". */
typedef struct DisplayModeRequest {
    uint32_t format;
    int width, height, refresh;
    void *driver;
} DisplayModeRequest;

void __cdecl SDL_GL_GetDrawableSize(void *window, int *width, int *height);
int __cdecl SDL_SetWindowDisplayMode(void *window, const void *mode);
void __cdecl SDL_SetWindowBordered(void *window, int bordered);
void __cdecl SDL_SetWindowPosition(void *window, int x, int y);

int cl_window_borderless;
static int actual_mode;

int cl_window_mode_from_settings(void)
{
    if (sr_data_config.fullscreen == 0)
        return WINDOW_MODE_WINDOW;
    return cl_window_borderless != 0 ? WINDOW_MODE_BORDERLESS : WINDOW_MODE_FULLSCREEN;
}

int cl_window_mode_actual(void)
{
    return actual_mode;
}

uint32_t cl_window_create_flags(void)
{
    actual_mode = cl_window_mode_from_settings();
    if (actual_mode == WINDOW_MODE_BORDERLESS)
        return SDL_FLAG_OPENGL | SDL_FLAG_FULLSCREEN_DESKTOP;
    return SDL_FLAG_OPENGL | (actual_mode == WINDOW_MODE_FULLSCREEN ? SDL_FLAG_FULLSCREEN : 0u);
}

void cl_window_read_size(void)
{
    int width = 0, height = 0;

    SDL_GL_GetDrawableSize(cl_data_audio_window, &width, &height);
    if (width <= 0 || height <= 0)
        return;
    cl_data_render_width = width;
    cl_data_render_height = height;
    cl_data_render_aspect = (float)((float)height / (float)width);
    cl_data_screen_fullscreen = actual_mode != WINDOW_MODE_WINDOW;
}

void cl_window_apply(int mode, int width, int height)
{
    void *window = cl_data_audio_window;
    DisplayModeRequest request = {0, width, height, 0, 0};

    sr_data_config.fullscreen = mode != WINDOW_MODE_WINDOW;
    cl_window_borderless = mode == WINDOW_MODE_BORDERLESS;
    if (mode == WINDOW_MODE_BORDERLESS) {
        SDL_SetWindowFullscreen(window, SDL_FLAG_FULLSCREEN_DESKTOP);
    } else if (mode == WINDOW_MODE_FULLSCREEN) {
        SDL_SetWindowFullscreen(window, 0);
        SDL_SetWindowDisplayMode(window, &request);
        SDL_SetWindowSize(window, width, height);
        SDL_SetWindowFullscreen(window, SDL_FLAG_FULLSCREEN);
    } else {
        SDL_SetWindowFullscreen(window, 0);
        SDL_SetWindowBordered(window, 1);
        SDL_SetWindowSize(window, width, height);
        SDL_SetWindowPosition(window, SDL_CENTERED, SDL_CENTERED);
    }
    actual_mode = mode;
    cl_window_read_size();
    reactivategame();
}
#endif

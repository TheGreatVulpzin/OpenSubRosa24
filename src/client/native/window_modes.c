/* The window modes of the native client.
 *
 * The original game has a window and a real full screen that changes the mode of the monitor. A change
 * between the two applies at the next start. This file adds a third mode, the Borderless Window, and applies
 * every change at once. The settings keep "fullscreen" as before, so the original game still starts in full
 * screen when "fullscreen" is 1. The new key "borderless" says which full screen it is.
 *
 * The monitor keeps its own mode in every mode. The window is the size of the chosen resolution only in
 * the Window mode. In the two full screen modes the window is the size of the desktop and the game draws
 * at the chosen resolution: the game draws in the lower left corner of the back buffer, and the frame
 * is stretched to the window just before the swap. The picture keeps its shape: a 4 by 3 resolution on a
 * 16 by 9 monitor has black bars at the sides.
 */
#ifdef SR_CLIENT_NATIVE
#include "native/window_modes.h"

#include "client.h"
#include "setup/game.h"
#include "sr_runtime.h"
#include "system_libs.h"

#include <string.h>

#undef SDL_GL_SwapWindow

#define SDL_FLAG_FULLSCREEN 0x1u
#define SDL_FLAG_OPENGL 0x2u
#define SDL_FLAG_FULLSCREEN_DESKTOP 0x1001u
#define SDL_CENTERED 0x2fff0000

#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_BACK 0x0405
#define GL_NEAREST_FILTER 0x2600
#define GL_LINEAR_FILTER 0x2601
#define GL_SCISSOR_TEST 0x0c11
#define GL_COLOR_WRITEMASK 0x0c23
#define GL_RGBA8 0x8058
#define GL_RENDERBUFFER 0x8d41
#define GL_RENDERBUFFER_BINDING 0x8ca7
#define GL_FRAMEBUFFER 0x8d40
#define GL_READ_FRAMEBUFFER 0x8ca8
#define GL_DRAW_FRAMEBUFFER 0x8ca9
#define GL_READ_FRAMEBUFFER_BINDING 0x8caa
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8ca6
#define GL_COLOR_ATTACHMENT0 0x8ce0
#define GL_FRAMEBUFFER_COMPLETE 0x8cd5

/* The part of SDL_DisplayMode that this file sets or reads. The format and the refresh rate 0 mean "any". */
typedef struct DisplayModeRequest {
    uint32_t format;
    int width, height, refresh;
    void *driver;
} DisplayModeRequest;

void __cdecl SDL_GL_GetDrawableSize(void *window, int *width, int *height);
int __cdecl SDL_SetWindowDisplayMode(void *window, const void *mode);
int __cdecl SDL_GetDesktopDisplayMode(int display, void *mode);
void __cdecl SDL_SetWindowBordered(void *window, int bordered);
void __cdecl SDL_SetWindowPosition(void *window, int x, int y);
void __cdecl SDL_GL_SwapWindow(void *window);
int __cdecl SDL_SetHint(const char *name, const char *value);
int __cdecl SDL_GetWindowWMInfo(void *window, void *info);

/* The window style calls of the system (the layered test). */
long __stdcall GetWindowLongA(void *window, int index);
long __stdcall SetWindowLongA(void *window, int index, long value);
int __stdcall SetLayeredWindowAttributes(void *window, unsigned key, unsigned char alpha, unsigned flags);

#define SDL_FLAG_BORDERLESS 0x10u
#define GWL_EXSTYLE_INDEX (-20)
#define WS_EX_LAYERED_STYLE 0x80000L
#define LWA_ALPHA_FLAG 2u

/* The part of SDL_SysWMinfo that holds the window handle on Windows (the version, the kind, the handle). */
typedef struct WindowInfo {
    uint8_t major, minor, patch;
    int subsystem;
    void *handle;
    uint8_t rest[248];
} WindowInfo;

/* OpenGL 1.1 calls that system_libs.h does not list, and the loader of the extension functions. */
void __stdcall glGetIntegerv(unsigned name, int *values);
void __stdcall glGetBooleanv(unsigned name, unsigned char *values);
unsigned char __stdcall glIsEnabled(unsigned name);
void *__stdcall wglGetProcAddress(const char *name);

typedef void(__stdcall *GenBuffersFn)(int, unsigned *);
typedef void(__stdcall *BindBufferFn)(unsigned, unsigned);
typedef void(__stdcall *RenderbufferStorageFn)(unsigned, unsigned, int, int);
typedef void(__stdcall *FramebufferRenderbufferFn)(unsigned, unsigned, unsigned, unsigned);
typedef unsigned(__stdcall *CheckStatusFn)(unsigned);
typedef void(__stdcall *BlitFn)(int, int, int, int, int, int, int, int, unsigned, unsigned);

static struct {
    GenBuffersFn gen_framebuffers, gen_renderbuffers;
    BindBufferFn bind_framebuffer, bind_renderbuffer;
    RenderbufferStorageFn renderbuffer_storage;
    FramebufferRenderbufferFn framebuffer_renderbuffer;
    CheckStatusFn check_status;
    BlitFn blit;
    int loaded, usable;
} gl;

int cl_window_borderless;
int cl_window_scale = 1;
int cl_window_dpi_aware = 1;
int cl_window_inset;
int cl_window_layered;
static int actual_mode;
/* The size of the window in pixels, the place of the picture in it and the size of the picture. */
static int output_width, output_height, dest_x, dest_y, dest_width, dest_height;
static int scaled;
static unsigned scale_framebuffer, scale_renderbuffer;
static int target_width, target_height;

void cl_window_before_init(void)
{
    if (cl_window_dpi_aware != 0)
        SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
}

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

/* The Borderless Window as a plain window with no border, one pixel lower than the desktop. */
static int inset_borderless(int mode)
{
    return mode == WINDOW_MODE_BORDERLESS && cl_window_inset != 0;
}

uint32_t cl_window_create_flags(void)
{
    actual_mode = cl_window_mode_from_settings();
    if (inset_borderless(actual_mode))
        return SDL_FLAG_OPENGL | SDL_FLAG_BORDERLESS;
    if (actual_mode == WINDOW_MODE_BORDERLESS)
        return SDL_FLAG_OPENGL | SDL_FLAG_FULLSCREEN_DESKTOP;
    return SDL_FLAG_OPENGL | (actual_mode == WINDOW_MODE_FULLSCREEN ? SDL_FLAG_FULLSCREEN : 0u);
}

/* The size of the desktop. A full screen window has this size, so the monitor keeps its mode. */
static void desktop_size(int *width, int *height)
{
    DisplayModeRequest mode = {0, 0, 0, 0, 0};

    if (SDL_GetDesktopDisplayMode(0, &mode) == 0 && mode.width > 0 && mode.height > 0) {
        *width = mode.width;
        *height = mode.height;
    }
}

void cl_window_create_size(int *width, int *height)
{
    int mode;

    *width = sr_data_config.screenwidth;
    *height = sr_data_config.screenheight;
    mode = cl_window_mode_from_settings();
    if (mode == WINDOW_MODE_BORDERLESS || (mode == WINDOW_MODE_FULLSCREEN && cl_window_scale != 0))
        desktop_size(width, height);
    if (inset_borderless(mode))
        *height -= 1;
}

static int usable_function(void *function)
{
    return function != NULL && (uintptr_t)function > 3u && (uintptr_t)function != (uintptr_t)-1;
}

/* Find the functions of the stretch. Without them the game draws at the size of the window. */
static void load_functions(void)
{
    if (gl.loaded)
        return;
    gl.loaded = 1;
    gl.gen_framebuffers = (GenBuffersFn)wglGetProcAddress("glGenFramebuffers");
    gl.gen_renderbuffers = (GenBuffersFn)wglGetProcAddress("glGenRenderbuffers");
    gl.bind_framebuffer = (BindBufferFn)wglGetProcAddress("glBindFramebuffer");
    gl.bind_renderbuffer = (BindBufferFn)wglGetProcAddress("glBindRenderbuffer");
    gl.renderbuffer_storage = (RenderbufferStorageFn)wglGetProcAddress("glRenderbufferStorage");
    gl.framebuffer_renderbuffer = (FramebufferRenderbufferFn)wglGetProcAddress("glFramebufferRenderbuffer");
    gl.check_status = (CheckStatusFn)wglGetProcAddress("glCheckFramebufferStatus");
    gl.blit = (BlitFn)wglGetProcAddress("glBlitFramebuffer");
    gl.usable = usable_function((void *)gl.gen_framebuffers) && usable_function((void *)gl.gen_renderbuffers) &&
                usable_function((void *)gl.bind_framebuffer) && usable_function((void *)gl.bind_renderbuffer) &&
                usable_function((void *)gl.renderbuffer_storage) &&
                usable_function((void *)gl.framebuffer_renderbuffer) && usable_function((void *)gl.check_status) &&
                usable_function((void *)gl.blit);
}

/* A buffer of the render size that holds the finished frame. Return 1 when it is ready. */
static int make_target(int width, int height)
{
    int draw = 0, renderbuffer = 0;

    if (scale_framebuffer != 0 && target_width == width && target_height == height)
        return 1;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &renderbuffer);
    if (scale_framebuffer == 0) {
        gl.gen_framebuffers(1, &scale_framebuffer);
        gl.gen_renderbuffers(1, &scale_renderbuffer);
    }
    gl.bind_renderbuffer(GL_RENDERBUFFER, scale_renderbuffer);
    gl.renderbuffer_storage(GL_RENDERBUFFER, GL_RGBA8, width, height);
    gl.bind_framebuffer(GL_DRAW_FRAMEBUFFER, scale_framebuffer);
    gl.framebuffer_renderbuffer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, scale_renderbuffer);
    target_width = width;
    target_height = height;
    {
        int complete = gl.check_status(GL_DRAW_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

        gl.bind_framebuffer(GL_DRAW_FRAMEBUFFER, (unsigned)draw);
        gl.bind_renderbuffer(GL_RENDERBUFFER, (unsigned)renderbuffer);
        if (!complete)
            target_width = target_height = 0;
        return complete;
    }
}

void cl_window_read_size(void)
{
    int width = 0, height = 0, render_width, render_height;

    SDL_GL_GetDrawableSize(cl_data_audio_window, &width, &height);
    if (width <= 0 || height <= 0)
        return;
    output_width = width;
    output_height = height;
    render_width = width;
    render_height = height;
    if (actual_mode != WINDOW_MODE_WINDOW && cl_window_scale != 0) {
        load_functions();
        render_width = sr_data_config.screenwidth;
        render_height = sr_data_config.screenheight;
        /* The game cannot draw outside the window: a larger choice is the largest size that fits and keeps its shape. */
        if (render_width > width || render_height > height) {
            if ((long long)width * render_height <= (long long)height * render_width) {
                render_height = (int)((long long)render_height * width / render_width);
                render_width = width;
            } else {
                render_width = (int)((long long)render_width * height / render_height);
                render_height = height;
            }
        }
        if (render_width < 1 || render_height < 1) {
            render_width = width;
            render_height = height;
        }
        /* Without the stretch the game draws at the size of the window. */
        if ((render_width != width || render_height != height) && (!gl.usable || !make_target(render_width, render_height))) {
            render_width = width;
            render_height = height;
        }
    }
    scaled = render_width != width || render_height != height;
    dest_width = width;
    dest_height = height;
    if ((long long)width * render_height > (long long)height * render_width) {
        dest_width = (int)((long long)render_width * height / render_height);
    } else {
        dest_height = (int)((long long)render_height * width / render_width);
    }
    dest_x = (width - dest_width) / 2;
    dest_y = (height - dest_height) / 2;
    cl_data_render_width = render_width;
    cl_data_render_height = render_height;
    cl_data_render_aspect = (float)((float)render_height / (float)render_width);
    cl_data_screen_fullscreen = actual_mode != WINDOW_MODE_WINDOW;
}

void cl_window_apply(int mode, int width, int height)
{
    void *window = cl_data_audio_window;
    DisplayModeRequest request = {0, width, height, 0, 0};

    sr_data_config.fullscreen = mode != WINDOW_MODE_WINDOW;
    cl_window_borderless = mode == WINDOW_MODE_BORDERLESS;
    if (inset_borderless(mode)) {
        desktop_size(&request.width, &request.height);
        SDL_SetWindowFullscreen(window, 0);
        SDL_SetWindowBordered(window, 0);
        SDL_SetWindowSize(window, request.width, request.height - 1);
        SDL_SetWindowPosition(window, 0, 0);
    } else if (mode == WINDOW_MODE_BORDERLESS) {
        SDL_SetWindowFullscreen(window, SDL_FLAG_FULLSCREEN_DESKTOP);
    } else if (mode == WINDOW_MODE_FULLSCREEN) {
        if (cl_window_scale != 0)
            desktop_size(&request.width, &request.height);
        SDL_SetWindowFullscreen(window, 0);
        SDL_SetWindowDisplayMode(window, &request);
        SDL_SetWindowSize(window, request.width, request.height);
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

/* The layered style, full opacity, before the context: a test for a driver that presents the window by itself. */
void cl_window_before_context(void)
{
    WindowInfo info;

    if (cl_window_layered == 0)
        return;
    memset(&info, 0, sizeof info);
    info.major = 2;
    if (!SDL_GetWindowWMInfo(cl_data_audio_window, &info) || info.handle == NULL)
        return;
    SetWindowLongA(info.handle, GWL_EXSTYLE_INDEX, GetWindowLongA(info.handle, GWL_EXSTYLE_INDEX) | WS_EX_LAYERED_STYLE);
    SetLayeredWindowAttributes(info.handle, 0, 255, LWA_ALPHA_FLAG);
}

/* The Borderless Window of the inset test starts in the corner of the desktop. */
void cl_window_after_create(void)
{
    if (inset_borderless(actual_mode))
        SDL_SetWindowPosition(cl_data_audio_window, 0, 0);
}

/* Stretch the frame in the lower left corner of the back buffer to the window. The frame goes to a
 * buffer first, because a copy from a buffer to itself has no defined result. */
void cl_window_swap(void *window)
{
    if (scaled && scale_framebuffer != 0) {
        int read = 0, draw = 0;
        unsigned char mask[4] = {1, 1, 1, 1}, scissor = glIsEnabled(GL_SCISSOR_TEST);

        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
        glGetBooleanv(GL_COLOR_WRITEMASK, mask);
        glDisable(GL_SCISSOR_TEST);
        glColorMask(1, 1, 1, 1);
        gl.bind_framebuffer(GL_READ_FRAMEBUFFER, 0);
        glReadBuffer(GL_BACK);
        gl.bind_framebuffer(GL_DRAW_FRAMEBUFFER, scale_framebuffer);
        gl.blit(0, 0, cl_data_render_width, cl_data_render_height, 0, 0, cl_data_render_width,
                cl_data_render_height, GL_COLOR_BUFFER_BIT, GL_NEAREST_FILTER);
        gl.bind_framebuffer(GL_READ_FRAMEBUFFER, scale_framebuffer);
        gl.bind_framebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        gl.blit(0, 0, cl_data_render_width, cl_data_render_height, dest_x, dest_y, dest_x + dest_width,
                dest_y + dest_height, GL_COLOR_BUFFER_BIT, GL_LINEAR_FILTER);
        gl.bind_framebuffer(GL_READ_FRAMEBUFFER, (unsigned)read);
        gl.bind_framebuffer(GL_DRAW_FRAMEBUFFER, (unsigned)draw);
        glColorMask(mask[0], mask[1], mask[2], mask[3]);
        if (scissor)
            glEnable(GL_SCISSOR_TEST);
    }
    SDL_GL_SwapWindow(window);
}

/* A position in the window to a position in the frame of the game. */
void cl_window_mouse(int *x, int *y)
{
    if (!scaled)
        return;
    *x = (int)(((long long)(*x - dest_x) * cl_data_render_width) / dest_width);
    *y = (int)(((long long)(*y - dest_y) * cl_data_render_height) / dest_height);
    if (*x < 0)
        *x = 0;
    if (*y < 0)
        *y = 0;
    if (*x >= cl_data_render_width)
        *x = cl_data_render_width - 1;
    if (*y >= cl_data_render_height)
        *y = cl_data_render_height - 1;
}

/* A motion in window pixels to a motion in pixels of the frame of the game. */
void cl_window_motion(double *dx, double *dy)
{
    if (!scaled)
        return;
    *dx = *dx * cl_data_render_width / dest_width;
    *dy = *dy * cl_data_render_height / dest_height;
}

/* A position in the frame of the game to a position in the window (the test uses it to click). */
void cl_window_to_window(int x, int y, int *window_x, int *window_y)
{
    *window_x = x;
    *window_y = y;
    if (!scaled)
        return;
    *window_x = dest_x + (int)((long long)x * dest_width / cl_data_render_width);
    *window_y = dest_y + (int)((long long)y * dest_height / cl_data_render_height);
}
#endif

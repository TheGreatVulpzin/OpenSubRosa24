/* The windowmodes scenario: change the window mode in the options menu and read what SDL and the
 * system report. It runs a Window, a Borderless Window and a Fullscreen in turn. Fullscreen uses the
 * size of the desktop, so the monitor keeps its mode.
 *
 * The scenario can also capture the whole primary monitor (desktop_shot). That capture shows every
 * window on the screen, so it is off unless SR_SMOKE_DESKTOP=1 is in the environment. No other scenario
 * calls it. The files go to the "desktop" folder of the output folder and are not versioned. */
enum {
    SDL_FLAG_FULLSCREEN = 0x1, SDL_FLAG_FULLSCREEN_DESKTOP = 0x1001, SDL_FLAG_BORDERLESS = 0x10,
    WINDOW_SETTLE_MS = 1500
};

/* width and height 0 choose the size of the desktop. The window is the size of the desktop in the
 * full screen modes, and the game draws at the chosen size. */
typedef struct WindowCase {
    const char *name, *mode_button;
    int width, height, window_is_desktop;
    unsigned flag_mask, flag_value;
} WindowCase;

/* Capture the primary monitor, with the game window as it is now, as a BMP file. */
static int desktop_shot(const char *name)
{
    const char *allowed = getenv("SR_SMOKE_DESKTOP");
    int width = GetSystemMetrics(SM_CXSCREEN), height = GetSystemMetrics(SM_CYSCREEN);
    HDC screen, memory;
    HBITMAP bitmap, old;
    BITMAPINFO info;
    unsigned char *bgra, *rgb;
    char path[MAX_PATH];
    size_t pixels, i, black = 0;
    int ok;

    if (!allowed || !atoi(allowed))
        return 1;
    pixels = (size_t)width * height;
    snprintf(path, sizeof path, "%s/desktop", output_dir);
    CreateDirectoryA(path, NULL);
    screen = GetDC(NULL);
    memory = CreateCompatibleDC(screen);
    bitmap = CreateCompatibleBitmap(screen, width, height);
    old = (HBITMAP)SelectObject(memory, bitmap);
    ok = BitBlt(memory, 0, 0, width, height, screen, 0, 0, SRCCOPY | CAPTUREBLT) != 0;
    memset(&info, 0, sizeof info);
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    bgra = (unsigned char *)malloc(pixels * 4);
    rgb = (unsigned char *)malloc(pixels * 3);
    if (ok && bgra && rgb && GetDIBits(memory, bitmap, 0, height, bgra, &info, DIB_RGB_COLORS) == height) {
        for (i = 0; i < pixels; i++) {
            rgb[i * 3] = bgra[i * 4 + 2];
            rgb[i * 3 + 1] = bgra[i * 4 + 1];
            rgb[i * 3 + 2] = bgra[i * 4];
            if (!(rgb[i * 3] | rgb[i * 3 + 1] | rgb[i * 3 + 2]))
                black++;
        }
        snprintf(path, sizeof path, "%s/desktop/%s.bmp", output_dir, name);
        ok = write_bitmap(path, rgb, width, height);
    } else {
        ok = 0;
    }
    SelectObject(memory, old);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(NULL, screen);
    free(bgra);
    free(rgb);
    fprintf(stderr, "SMOKE DESKTOP %s %dx%d black=%.4f %s\n", name, width, height,
            pixels ? (double)black / pixels : 0.0, ok ? "saved" : "FAILED");
    return ok || fail("desktop capture");
}

static void window_state(const char *stage)
{
    SmokeFrame v = snapshot();
    fprintf(stderr, "SMOKE WINDOW %s flags=0x%x pos=%d,%d size=%dx%d drawable=%dx%d render=%dx%d desktop=%dx%d clip=%ld,%ld,%ld,%ld%s\n",
            stage, v.window_flags, v.window_x, v.window_y, v.window_width, v.window_height,
            v.drawable_width, v.drawable_height, v.width, v.height, v.desktop_width, v.desktop_height,
            v.clip.left, v.clip.top, v.clip.right, v.clip.bottom, v.clip_valid ? "" : " (no clip data)");
}

/* One round: open the options, choose a mode and a size, apply, wait, then check the window. The clicks
 * of the next round also check that the mouse position maps back to the frame when the frame is stretched. */
static int window_case(const WindowCase *test)
{
    SmokeFrame v = snapshot();
    char size_text[32], stage[96];
    int want_width = test->width ? test->width : v.desktop_width;
    int want_height = test->height ? test->height : v.desktop_height;
    int window_width = test->window_is_desktop ? v.desktop_width : want_width;
    int window_height = test->window_is_desktop ? v.desktop_height : want_height;
    int pass;

    if (!click("Options") || !wait_screen(options_screen, 10, 300, STEP_MS, "options")) return 0;
    if (!click(test->mode_button)) return 0;
    snprintf(size_text, sizeof size_text, "%dx%d", want_width, want_height);
    if (!click(size_text)) return 0;
    if (!click("Apply") || !wait_screen(main_screen, 10, WINDOW_SETTLE_MS, STEP_MS, "back to main")) return 0;
    snprintf(stage, sizeof stage, "after %s", test->name);
    window_state(stage);
    v = snapshot();
    pass = (v.window_flags & test->flag_mask) == test->flag_value &&
           v.window_width == window_width && v.window_height == window_height &&
           v.drawable_width == window_width && v.drawable_height == window_height &&
           v.width == want_width && v.height == want_height;
    fprintf(stderr, "SMOKE ASSERT window-%s %s (frame %dx%d in window %dx%d)\n", test->name, pass ? "PASS" : "FAIL",
            want_width, want_height, window_width, window_height);
    if (!desktop_shot(test->name) || !shot(test->name)) return 0;
    return pass || fail(test->name);
}

static int windowmodes(void)
{
    enum { MASK_WINDOW = SDL_FLAG_FULLSCREEN_DESKTOP | SDL_FLAG_BORDERLESS };
    static const WindowCase cases[] = {
        {"window-800x600", "Window", 800, 600, 0, MASK_WINDOW, 0},
        {"borderless-800x600", "Borderless Window", 800, 600, 1, SDL_FLAG_FULLSCREEN_DESKTOP, SDL_FLAG_FULLSCREEN_DESKTOP},
        {"fullscreen-1024x768", "Fullscreen", 1024, 768, 1, SDL_FLAG_FULLSCREEN_DESKTOP, SDL_FLAG_FULLSCREEN},
        {"fullscreen-desktop-size", "Fullscreen", 0, 0, 1, SDL_FLAG_FULLSCREEN_DESKTOP, SDL_FLAG_FULLSCREEN},
        {"window-after-fullscreen", "Window", 800, 600, 0, MASK_WINDOW, 0},
        {"borderless-desktop-size", "Borderless Window", 0, 0, 1, SDL_FLAG_FULLSCREEN_DESKTOP, SDL_FLAG_FULLSCREEN_DESKTOP},
        {"window-1280x720", "Window", 1280, 720, 0, MASK_WINDOW, 0}
    };
    unsigned i;

    window_state("start");
    if (!desktop_shot("start")) return 0;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++)
        if (!window_case(&cases[i])) return 0;
    return 1;
}

/* The masterip scenario: type an address in the Master Server IP field, apply, and read the master server of
 * the game. smoke.py then checks that config.txt holds the address. */
static int masterip(void)
{
    if (!click("Options") || !wait_screen(options_screen, 10, 300, STEP_MS, "options")) return 0;
    if (!click("Master Server IP") || !type_address("127.0.0.1:27599") || !key_press(KEY_RETURN)) return 0;
    if (!shot("options-master-ip") || !click("Apply") || !wait_screen(main_screen, 10, 300, STEP_MS, "back to main")) return 0;
    fprintf(stderr, "SMOKE MASTER ip=0x%08x port=%d\n", (unsigned)sr_data_masterserver.ip, (int)sr_data_masterserver.port);
    if (sr_data_masterserver.ip != 0x7f000001u || sr_data_masterserver.port != 27599)
        return fail("the master server is not the typed address");
    fprintf(stderr, "SMOKE ASSERT masterip-use PASS\n");
    return 1;
}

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

/* Replace the text of the pressed field: Ctrl+A, then the text of the system. */
static int retype(const char *text)
{
    enum { MOD_CTRL = 0x40 };
    SmokeEvent event = {0};

    event.key.type = EVENT_KEY_DOWN;
    event.key.window = window_id(snapshot().window);
    event.key.state = 1;
    event.key.scan = KEY_A;
    event.key.key = 'a';
    event.key.mod = MOD_CTRL;
    return push(&event) && push_text(text) && wait_screen(NULL, INPUT_FRAMES, 0, FRAME_MS, "typed text");
}

/* Say if a line of config.txt in the settings folder is the text. */
static int config_has_line(const char *wanted)
{
    char path[1024], line[1024];
    int found = 0;
    FILE *file;

    snprintf(path, sizeof path, "%s/config.txt", (const char *)sr_data_sysinfo.config_dir);
    file = fopen(path, "rb");
    if (file == NULL) return 0;
    while (!found && fgets(line, sizeof line, file) != NULL) {
        line[strcspn(line, "\r\n")] = 0;
        found = !strcmp(line, wanted);
    }
    fclose(file);
    return found;
}

/* The playername scenario: type a name with a slash and a letter that the game does not take in the options menu. A name with no letter keeps
 * the old one. smoke.py then checks that config.txt holds the name. */
static int playername(void)
{
    static const char wanted[] = "Jo Fox 7";

    if (!click("Options") || !wait_screen(options_screen, 10, 300, STEP_MS, "options") || !click("Player Name") || !retype("/Jo Fox") ||
        !push_text("\xc3\xa9 7/") || !shot("options-name-typed") || !key_press(KEY_RETURN) || !shot("options-name") || !click("Back") ||
        !wait_screen(main_screen, 10, 300, STEP_MS, "back to main")) return 0;
    if (strcmp(sr_data_option.name, wanted) != 0) return fail("the name is not the typed name");
    fprintf(stderr, "SMOKE ASSERT playername-use PASS\n");
    /* The file has the name before the game ends. */
    if (!config_has_line("name=Jo Fox 7")) return fail("the new name is not in config.txt");
    fprintf(stderr, "SMOKE ASSERT playername-file PASS\n");
    if (!click("Options") || !wait_screen(options_screen, 10, 300, STEP_MS, "options again") || !click("Player Name") || !retype(" / ") ||
        !key_press(KEY_RETURN) || !click("Back") || !wait_screen(main_screen, 10, 300, STEP_MS, "main again")) return 0;
    if (strcmp(sr_data_option.name, wanted) != 0) return fail("an empty name did not keep the old name");
    fprintf(stderr, "SMOKE ASSERT playername-empty PASS\n");
    return 1;
}

static int keys_screen(const SmokeFrame *view) { return item_index(view, "Reset to Defaults") >= 0; }

/* The distance on the ground that the player moves while the key is down for two seconds, or -1. */
static double walk_with(int scan)
{
    SmokeFrame before = snapshot(), after;
    double x, z;

    if (!key_hold(scan, 2000)) return -1.0;
    after = snapshot();
    x = (double)after.position.x - before.position.x;
    z = (double)after.position.z - before.position.z;
    return sqrt(x * x + z * z);
}

/* Captures of one place with a view of 90, 120 and 60 degrees. */
static int view_angles(const char *place)
{
    static const int angles[] = {90, 120, 60};
    char name[64];
    int i;

    for (i = 0; i < 3; i++) {
        cl_fov = angles[i];
        snprintf(name, sizeof name, "%s-%d", place, angles[i]);
        if (!wait_screen(NULL, 4, 0, FRAME_MS, name) || !shot(name)) return 0;
    }
    cl_fov = 90;
    return 1;
}

#ifdef SR_CLIENT_NATIVE
/* The voice menu and the key menu change the same key. A mouse button replaces the key, and a key replaces the button. The item with no text
 * is the key of the voice menu. */
static int voice_key_in_both_menus(void)
{
    SmokeFrame view;

    sr_data_option.voicechat = 1;
    sr_data_option.voiceholdtotalk = 1;
    if (!click("Voice Options") || !wait_screen(voice_screen, 3, 0, STEP_MS, "voice menu") || !shot("voice-key") || !click("")) return 0;
    InterlockedExchange(&buttons, 8);
    if (!wait_screen(NULL, INPUT_FRAMES, 0, FRAME_MS, "voice button")) return 0;
    InterlockedExchange(&buttons, 0);
    if (!wait_screen(NULL, INPUT_FRAMES, 0, FRAME_MS, "voice button up") || !shot("voice-button")) return 0;
    if (sr_data_option.voicemb != 8 || sr_data_option.voicekey != 0) return fail("the mouse button did not replace the voice key");
    if (!click("") || !key_press(KEY_P)) return 0;
    if (sr_data_option.voicemb != 0 || sr_data_option.voicekey != KEY_P) return fail("the voice key did not replace the mouse button");
    sr_data_option.voicechat = 0;
    if (!click("Back") || !wait_screen(main_screen, 10, 300, STEP_MS, "main after voice") || !click("Options") ||
        !wait_screen(options_screen, 10, 300, STEP_MS, "options after voice") || !click("Key Bindings") ||
        !wait_screen(keys_screen, 3, 0, STEP_MS, "key menu after voice")) return 0;
    view = snapshot();
    if (item_index(&view, "P") < 0 || !shot("keys-voice")) return fail("the key menu does not show the key of the voice menu");
    if (!click("Back") || !wait_screen(options_screen, 3, 0, STEP_MS, "options after keys") || !click("Back")) return 0;
    fprintf(stderr, "SMOKE ASSERT keys-voice PASS\n");
    return wait_screen(main_screen, 10, 300, STEP_MS, "main after keys");
}
#endif

/* The keys scenario: change keys in the menu, with a shared key, a mouse button, Escape and the reset. Then walk with the new key, and take a
 * captures with three angles of the view, in the building of the team and in the street of the demo. */
static int bound_keys(void)
{
#ifdef SR_CLIENT_NATIVE
    SmokeFrame view;
    double old_key, new_key;

    if (!click("Options") || !wait_screen(options_screen, 10, 300, STEP_MS, "options") || !click("Key Bindings") ||
        !wait_screen(keys_screen, 3, 0, STEP_MS, "key menu") || !shot("keys-start")) return 0;
    if (!click("W") || !shot("keys-waiting") || !key_press(KEY_I) || !click("Reset to Defaults")) return 0;
    view = snapshot();
    if (item_index(&view, "W") < 0 || item_index(&view, "I") >= 0) return fail("the reset did not bring the start keys back");
    /* Forward and the map get the same key, then forward gets another one. */
    if (!click("W") || !key_press(KEY_I) || !click("C") || !key_press(KEY_I) || !shot("keys-shared") || !click("I") || !key_press(KEY_K)) return 0;
    if (!click("D") || !key_press(KEY_ESCAPE) || !click("Enter") || !key_press(KEY_J) || !click("Space")) return 0;
    InterlockedExchange(&buttons, 8);
    if (!wait_screen(NULL, INPUT_FRAMES, 0, FRAME_MS, "mouse button")) return 0;
    InterlockedExchange(&buttons, 0);
    if (!wait_screen(NULL, INPUT_FRAMES, 0, FRAME_MS, "mouse button up") || !click("V") || !key_press(KEY_B) || !shot("keys-changed") || !click("Back") ||
        !wait_screen(options_screen, 3, 0, STEP_MS, "options again")) return 0;
    if (!config_has_line("bind_forward=14") || !config_has_line("bind_info=12") || !config_has_line("bind_right=7") ||
        !config_has_line("bind_jump=1003") || !config_has_line("bind_chat=13") ||
        !config_has_line("voicekey=5") || !config_has_line("voicemb=0")) return fail("the keys are not in config.txt");
    fprintf(stderr, "SMOKE ASSERT keys-file PASS\n");
    if (!click("Back") || !wait_screen(main_screen, 10, 300, STEP_MS, "back to main") || !voice_key_in_both_menus() || !click("Start") ||
        !wait_screen(host_screen, 3, 100, STEP_MS, "host menu")) return 0;
    view = snapshot();
    if (view.net_on && !click("Host")) return 0;
    if (!click("Start") || !wait_screen(game_screen, 3, 0, START_MS, "world load")) return 0;
    if (!key_press(KEY_1) || !key_press(KEY_R) || !wait_screen(live_player, 3, 0, START_MS, "player spawn")) return 0;
    old_key = walk_with(KEY_W);
    new_key = walk_with(KEY_K);
    fprintf(stderr, "SMOKE ASSERT keys-walk %s old=%.2f new=%.2f\n", old_key >= 0.0 && new_key > old_key + 0.5 ? "PASS" : "FAIL", old_key, new_key);
    if (old_key < 0.0 || new_key <= old_key + 0.5) return fail("the player does not walk with the new key");
    /* The key opens an empty chat, and Return sends the text. */
    if (!key_press(KEY_J)) return 0;
    if (!cl_data_input_chat || cl_data_input_chat_text[0] != 0) return fail("the new key did not open an empty chat");
    if (!push_text("hello") || !wait_screen(NULL, INPUT_FRAMES, 0, FRAME_MS, "chat text") || !shot("chat")) return 0;
    if (strcmp(cl_data_input_chat_text, "hello") != 0) return fail("the chat does not have the typed text");
    if (!key_press(KEY_RETURN) || cl_data_input_chat) return fail("Return did not send the chat");
    fprintf(stderr, "SMOKE ASSERT keys-chat PASS\n");
    if (!view_angles("room") || !leave_game(main_screen) || !click("Demo") || !wait_screen(live_player, 10, 0, START_MS, "demo")) return 0;
    return view_angles("street") && leave_game(main_screen);
#else
    return fail("only the native client has the key menu");
#endif
}

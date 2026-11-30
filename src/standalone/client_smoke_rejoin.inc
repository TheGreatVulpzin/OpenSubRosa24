/* The rejoin scenario: join a server, leave it, and start the demo. A client that keeps something of the
 * joined game cannot start the demo or shows the money of the old game. SR_SMOKE_JOIN is "address" of
 * a running server (the client uses the port of its options) and SR_SMOKE_SERVER_NAME is its name. instrumentation/client/smoke.py starts that server. */
static const char *wanted_text;

static int has_wanted_text(const SmokeFrame *view) { return wanted_text && item_index(view, wanted_text) >= 0; }

/* Type an address with the keys of the digits, the point and the colon (shift and the semicolon). */
static int type_address(const char *text)
{
    for (; *text; text++) {
        int scan, shifted = 0;
        if (*text >= '1' && *text <= '9') scan = KEY_1 + *text - '1';
        else if (*text == '0') scan = KEY_0;
        else if (*text == '.') scan = KEY_PERIOD;
        else if (*text == ':') { scan = KEY_SEMICOLON; shifted = 1; }
        else return fail("address character");
        if (shifted) InterlockedExchange(&extra_key, KEY_SHIFT);
        if (!key_press(scan)) { InterlockedExchange(&extra_key, 0); return 0; }
        InterlockedExchange(&extra_key, 0);
    }
    return 1;
}

static void rejoin_state(const char *stage)
{
    SmokeFrame view = snapshot();
    fprintf(stderr, "SMOKE REJOIN %s loop=%d items=%d human=%d money=%d game_state=%d\n",
            stage, view.loop, view.count, view.human, view.money, view.game_state);
}

/* In the joined game: choose a team, wait for the player, get debug money and buy a gun and a magazine. */
static int buy_something(void)
{
    SmokeFrame before = snapshot();
    if (before.human < 0) {
        if (item_index(&before, "Enter City") >= 0) { if (!click("Enter City")) return 0; }
        else if (!key_press(KEY_1) || !shot("joined-after-team") || !key_press(KEY_R)) return 0;
    }
    if (!wait_screen(live_player, 3, 0, START_MS, "player spawn in the joined game") || !shot("joined-standing")) return 0;
    rejoin_state("spawned");
    if (!key_press(KEY_INSERT)) return 0;
    rejoin_state("debug money");
    /* The world game has no shop menu: a player buys in the stores of the city. */
    if (!strcmp(scenario, "rejoinworld")) return shot("joined-world");
    if (!key_press(KEY_TAB)) return 0;
    before = snapshot();
    if (item_index(&before, "Weapons") < 0) return fail("weapon shop unavailable after Tab");
    if (!shot("joined-shop") || !click("Weapons") || !click("9mm") || !click("Back") || !click("Ammo") ||
        !click("9mm Magazine") || !click("Back") || !click("Done")) return 0;
    rejoin_state("bought");
    return shot("joined-bought");
}

static int rejoin(void)
{
    const char *target = getenv("SR_SMOKE_JOIN"), *name = getenv("SR_SMOKE_SERVER_NAME");
    if (!target || !name) return fail("rejoin needs SR_SMOKE_JOIN and SR_SMOKE_SERVER_NAME");
    wanted_text = name;
    rejoin_state("start");
    if (!shot("main-before")) return 0;
    if (!click("Join") || !wait_screen(join_screen, 30, MENU_MS, STEP_MS, "join menu")) return 0;
    if (!click("Direct IP") || !type_address(target) || !key_press(KEY_RETURN)) return 0;
    if (!wait_screen(has_wanted_text, 3, 0, 60000, "server in the list")) return 0;
    if (!shot("server-list")) return 0;
    if (!click(name) || !wait_screen(game_screen, 10, 0, START_MS, "joined game")) return 0;
    rejoin_state("joined");
    if (!shot("joined")) return 0;
    if ((!strcmp(scenario, "rejoinbuy") || !strcmp(scenario, "rejoinworld")) && !buy_something()) return 0;
    if (getenv("SR_SMOKE_STRESS")) {
        /* Walk for two seconds, then jump and leave while the player is in the air. */
        SmokeFrame start = snapshot(), end;
        if (!key_hold(KEY_W, 2000)) return 0;
        end = snapshot();
        fprintf(stderr, "SMOKE REJOIN walked moved=%d\n", memcmp(&start.position, &end.position, sizeof start.position) != 0);
        if (!key_press(KEY_SPACE)) return 0;
    }
    if (!leave_game(main_screen)) return 0;
    rejoin_state("after leave");
    if (!shot("after-leave")) return 0;
    if (!click("Demo") || !wait_screen(game_screen, 10, 0, 60000, "demo after leaving a server")) return 0;
    rejoin_state("demo");
    if (!shot("demo")) return 0;
    /* The demo player is a new player with 50000. A view that still names the player of the joined game
     * shows that player: no body and the money of that game. */
    if (!wait_screen(live_player, 3, 0, 30000, "the demo shows its own player")) return 0;
    {
        SmokeFrame demo = snapshot();
        fprintf(stderr, "SMOKE ASSERT demo-own-player %s money=%d\n", demo.money == 50000 ? "PASS" : "FAIL", demo.money);
        if (demo.money != 50000) return fail("the demo shows the money of the joined game");
    }
    return leave_game(main_screen) && shot("main-after");
}

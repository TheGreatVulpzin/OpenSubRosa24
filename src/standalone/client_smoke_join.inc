/* The joinflood scenario: open the server list and send more pongs than the list can hold, each from
 * another sender port. The list must stop at its size, and the guard build must report no write past it. */
#include "client_smoke_net.h"
#include "data/menu.h"
#include "native/lan.h"

enum { FLOOD_PONGS = 1600, FLOOD_SETTLE_MS = 1500, FLOOD_MIN_SEEN = 900, SCAN_WAIT_MS = 20000, SCAN_STEP_MS = 250 };

static int joinflood(void)
{
    const int capacity = (int)(sizeof cl_data_join_servers / sizeof cl_data_join_servers[0]);
    int port, sent, seen;

    if (!wait_screen(main_screen, 3, 300, STEP_MS, "main menu") || !click("Join") ||
        !wait_screen(join_screen, 30, MENU_MS, STEP_MS, "Join")) return 0;
    Sleep(500);
    port = smoke_local_port((unsigned)sr_bsdsocket.handle[0]);
    if (port == 0) return fail("the client socket has no port");
    sent = smoke_send_pongs(port, FLOOD_PONGS, sr_data_currentversion);
    Sleep(FLOOD_SETTLE_MS);
    seen = cl_data_join_server_count;
    fprintf(stderr, "SMOKE FLOOD port=%d sent=%d servers=%d capacity=%d\n", port, sent, seen, capacity);
    if (sent < FLOOD_PONGS) return fail("the pongs were not sent");
    if (seen < FLOOD_MIN_SEEN) return fail("the client read too few pongs to test the limit");
    fprintf(stderr, "SMOKE ASSERT join-list-limit %s\n", seen <= capacity ? "PASS" : "FAIL");
    if (seen > capacity) return fail("the server list grew past its size");
    return shot("joinflood");
}

/* Check each network of this computer: the server must have answered from the address of that adapter, which
 * means that the ping reached it through the real broadcast address of the network. A network that gives no
 * answer is printed. It fails the scenario only when SR_SMOKE_LAN_ALL=1 (a virtual adapter of a build
 * machine may not deliver broadcast packets). */
static int lanscan_adapters(void)
{
    LanAdapter adapters[16];
    LanTarget targets[16];
    const char *strict = getenv("SR_SMOKE_LAN_ALL");
    int count = cl_lan_targets(adapters, cl_lan_find_adapters(adapters, 16), targets, 16);
    int missing = 0, t, i;

    for (t = 0; t < count; t++) {
        for (i = 0; i < cl_data_join_server_count; i++)
            if (cl_data_join_servers[i].address == targets[t].local) break;
        fprintf(stderr, "SMOKE LAN network %u.%u.%u.%u broadcast %u.%u.%u.%u %s\n",
                targets[t].local >> 24, targets[t].local >> 16 & 0xff, targets[t].local >> 8 & 0xff, targets[t].local & 0xff,
                targets[t].broadcast >> 24, targets[t].broadcast >> 16 & 0xff, targets[t].broadcast >> 8 & 0xff,
                targets[t].broadcast & 0xff, i < cl_data_join_server_count ? "answered" : "no answer");
        if (i >= cl_data_join_server_count) missing++;
    }
    fprintf(stderr, "SMOKE ASSERT lan-scan-each-network %s\n", missing == 0 ? "PASS" : "FAIL");
    if (missing && strict && atoi(strict)) return fail("a network of this computer got no answer");
    return 1;
}

/* The lanscan scenario: a dedicated server runs on this computer (smoke.py starts it). The server list
 * must find it through the broadcast addresses of the adapters, with no address typed. Each server that the
 * list finds is printed with its sender address, so the log shows on which adapter the answer came. */
static int lanscan(void)
{
    int waited = 0, i;

    if (!wait_screen(main_screen, 3, 300, STEP_MS, "main menu") || !click("Join") ||
        !wait_screen(join_screen, 30, MENU_MS, STEP_MS, "Join")) return 0;
    while (waited < SCAN_WAIT_MS) {
        for (i = 0; i < cl_data_join_server_count; i++)
            if (!strcmp(cl_data_join_servers[i].name, "SmokeServer")) break;
        if (i < cl_data_join_server_count) break;
        Sleep(SCAN_STEP_MS);
        waited += SCAN_STEP_MS;
    }
    for (i = 0; i < cl_data_join_server_count; i++) {
        uint32_t a = cl_data_join_servers[i].address;
        fprintf(stderr, "SMOKE LAN server \"%s\" from %u.%u.%u.%u:%u\n", cl_data_join_servers[i].name,
                a >> 24, a >> 16 & 0xff, a >> 8 & 0xff, a & 0xff, (unsigned)cl_data_join_servers[i].port);
    }
    for (i = 0; i < cl_data_join_server_count; i++)
        if (!strcmp(cl_data_join_servers[i].name, "SmokeServer")) break;
    fprintf(stderr, "SMOKE ASSERT lan-scan-finds-server %s\n", i < cl_data_join_server_count ? "PASS" : "FAIL");
    if (i >= cl_data_join_server_count) return fail("the server list did not find the local server");
    return lanscan_adapters() && shot("lanscan");
}

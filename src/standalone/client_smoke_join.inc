/* The joinflood scenario: open the server list and send more pongs than the list can hold, each from
 * another sender port. The list must stop at its size, and the guard build must report no write past it. */
#include "client_smoke_net.h"
#include "data/menu.h"

enum { FLOOD_PONGS = 1600, FLOOD_SETTLE_MS = 1500, FLOOD_MIN_SEEN = 900 };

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

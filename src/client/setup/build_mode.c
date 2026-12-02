/* What this build of the client is allowed to do.
 *
 * The normal build has no debug switch. The debug build shows the editors and the model viewer
 * and cannot join a server, so it cannot be used to play on a server with the debug keys.
 */
#include "setup/build_mode.h"

static int join_blocked;

void client_block_join(void)
{
    join_blocked = 1;
}

int client_join_blocked(void)
{
    return join_blocked;
}

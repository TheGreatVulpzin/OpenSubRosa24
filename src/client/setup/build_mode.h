/* What this build of the client is allowed to do. See build_mode.c. */
#ifndef CL_SETUP_BUILD_MODE_H
#define CL_SETUP_BUILD_MODE_H

/* The debug build cannot join a server. The program that starts the client calls this once. */
void client_block_join(void);

/* Return 1 when this build cannot join a server. */
int client_join_blocked(void);

#endif /* CL_SETUP_BUILD_MODE_H */

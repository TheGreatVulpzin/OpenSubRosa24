/* The priority of the process of the client. */
#ifndef SR_PROCESS_PRIORITY_H
#define SR_PROCESS_PRIORITY_H

/* Put the process at the priority that SR_PRIORITY names: "above" (the default, above normal), "high", or "normal" (no change). It runs once. A
 * priority above normal lets the game keep its time when a screen share, a chat program or a sync program uses the CPU. The idle priority of the
 * other programs does not change. A system with no such call (not Windows) does nothing. */
void process_priority_apply(void);

#endif

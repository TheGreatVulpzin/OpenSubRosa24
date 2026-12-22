/* A hook that the client sets so that the ticks and the draw do not edit and read the sectors of the level at the same time.
 * The functions of area.c that change a sector call it with 1 before the change and with 0 after. A server leaves it empty. */
#ifndef SR_AREA_LOCK_H
#define SR_AREA_LOCK_H

extern void (*sr_area_lock_hook)(int enter);

#endif /* SR_AREA_LOCK_H */

/* The two locks that let the draw and the ticks run together. See world_lock.c. */
#ifndef CL_SETUP_WORLD_LOCK_H
#define CL_SETUP_WORLD_LOCK_H

enum {
    WORLD_LOCK_SECTORS = 0, /* the sectors of the level and the models of the interiors */
    WORLD_LOCK_FX = 1       /* the pools of sprites, sprite models and tire marks */
};

/* Turn the locks on. Before this call, and in a game that does not run the ticks together with the draw, they do nothing. */
void world_lock_enable(void);
int world_lock_enabled(void);
/* Always take the sectors first and the fx second. Both locks can be taken again by the thread that holds them. */
void world_lock_enter(int which);
void world_lock_leave(int which);

#endif /* CL_SETUP_WORLD_LOCK_H */

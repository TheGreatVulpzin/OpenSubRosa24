/* A switch for tests of speed: skip a pass of the drawing, or switch it off and on in turn, with no new build. */
#ifndef CL_SETUP_AB_SWITCH_H
#define CL_SETUP_AB_SWITCH_H

/* The passes that a test can skip. The names for the variables are in ab_switch.c. */
enum {
    AB_SECTORSHADOW,
    AB_INTERIORSHADOW,
    AB_MODELSHADOW,
    AB_LANDSCAPEDEPTH,
    AB_INTERIORDEPTH,
    AB_WINDOWS,
    AB_ATMOSPHERE,
    AB_WHOLEDEPTH,
    AB_SECTORS,
    AB_LANDSCAPE,
    AB_INTERIOR,
    AB_MODELS,
    AB_SPRITES,
    AB_DEPTHCOPY,
    AB_MASKQUADS,
    AB_BLUR,
    AB_SCISSOR,
    AB_SSBUILD,
    AB_SSUPLOAD,
    AB_ISBUILD,
    AB_ISDRAW,
    AB_MSBUILD,
    AB_MSDRAW,
    AB_OVERLAY,
    AB_DISPLAY,
    AB_NOCACHE,
    AB_NOCACHEIS,
    AB_PASSES
};

/* SR_AB_SKIP=name,name skips these passes in every frame.
 * SR_AB_ALT=name,name skips the first name for a block of frames, then the second, and so on. Between two skips it
 * skips nothing, so the log has a state with the full cost to compare with.
 * SR_AB_BLOCK=n sets the frames of a block (default 30).
 * Without the variables, nothing is skipped and the cost is one test of an integer. */
int ab_skip(int pass);

/* The shadow options of the player, 1 for on (the default). They change only what the screen shows, never the game.
 * Models: people and vehicles. Buildings: the outside of the buildings and the streets. Interiors: the rooms inside. */
extern int cl_shadow_models;
extern int cl_shadow_buildings;
extern int cl_shadow_interiors;

/* 1 when an option of the player turns this shadow pass off. Other passes always give 0. */
int shadow_option_off(int pass);

/* Call it once for each frame, at the end. */
void ab_frame(void);

/* The state of the frame for the log: 0 for no alternate skip, k for the k-th name of SR_AB_ALT. */
int ab_state(void);

#endif /* CL_SETUP_AB_SWITCH_H */

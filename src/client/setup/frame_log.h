/* An optional log of the time of each frame and of the profiler timers of the game. */
#ifndef CL_SETUP_FRAME_LOG_H
#define CL_SETUP_FRAME_LOG_H

/* Call it once at the end of each frame of a game. With the variable SR_FRAME_LOG=1 it writes frame_log.csv in the folder of the program: the time
 * since the frame before, the work of the frame, and every timer of the profiler that has a name, all in milliseconds. It does nothing without
 * the variable. */
/* 1 when SR_FRAME_LOG is on. */
int frame_log_enabled(void);

void frame_log_end_of_frame(void);

/* A window event of the system (SDL_WINDOWEVENT): the numbers are the sub type of SDL and its two data. The log keeps the name of the event, with the
 * time, in the column events of the next frame. It tells when the window was minimized, maximized, restored, resized, or lost the focus. */
void frame_log_window_event(int kind, int data1, int data2);

/* Mark a point of the frame (0 to 2). The log gets the time from the start of the frame to each point, so it says how long the ticks, the wait for
 * the GPU and the swap of the buffers take. Call the marks in order, each once in a frame. */
void frame_log_mark(int point);

/* The part of a script that runs now. The step "mark" of the smoke script counts it up (0 before the first mark), and the log writes it in the column
 * phase, so a report can give the numbers of each part of a long scene. */
extern volatile int frame_log_phase;

/* With SR_PHYS_HASH=1: hash the sector flags that the rays just set (near_camera and interior_used), and write the hash in the column ray_hash. Call it
 * once for each frame, after the rays. */
void frame_log_note_rays(int steps, int different);

/* The zones of a tick: the time between a begin and an end of a zone is added to the total of the zone for the frame. The log has a column for each
 * zone. The zones are 0 to 19. */
void frame_log_zone_begin(int zone);
void frame_log_zone_end(int zone);

/* The stages of the CPU of one frame, in the order of the loop. A stage runs from the call that names it to the call of the next one, so the
 * stages cover the whole period of the frame and their times add up to period_ms. The log has a column c_<name> for each of them. The first stage
 * of a period is the menus of the frame before, because the frame log ends a frame before that call. */
enum {
    CPU_STAGE_MENUS,
    CPU_STAGE_TEXTURES,
    CPU_STAGE_SHADOWBUILD,
    CPU_STAGE_CAMERA,
    CPU_STAGE_FRAMELIST, /* the view, the lists of the frame and the rays, up to the depth pass */
    CPU_STAGE_DEPTH,     /* the calls of OpenGL of the depth pass */
    CPU_STAGE_COLOR,     /* the calls of OpenGL of the color pass */
    CPU_STAGE_SOUND,     /* the voice, the sound and the input of the microphone */
    CPU_STAGE_DISPLAY,   /* the HUD, the texts and the menus */
    CPU_STAGE_FLUSH,
    CPU_STAGE_TICKS,
    CPU_STAGE_FINISH,
    CPU_STAGE_SWAP,
    CPU_STAGES
};
void frame_log_cpu_stage(int stage);

#endif /* CL_SETUP_FRAME_LOG_H */

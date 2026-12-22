/* The GPU time of the frames for the frame log. */
#ifndef SR_FRAME_LOG_GPU_H
#define SR_FRAME_LOG_GPU_H

/* The stages of a frame, in the order that the frame runs them. A stage runs from the call that names it to the call of the next stage, so the
 * stages cover the whole frame and their times add up to the GPU time of the frame. The log has a column g_<name> for each of them. */
enum {
    GPU_STAGE_PREP,         /* the start of the frame, up to the depth pass */
    GPU_STAGE_DEPTH,        /* the depth pass: sectors, interiors, landscape, models */
    GPU_STAGE_SECTORSHADOW, /* the shadow volumes of the sectors */
    GPU_STAGE_INTERIORSHADOW,
    GPU_STAGE_MODELSHADOW,
    GPU_STAGE_SHADOWMASK,   /* the end of the depth pass: the mask of the shadow, the copies of depth, the blur */
    GPU_STAGE_OPAQUE,       /* the color pass: the opaque geometry */
    GPU_STAGE_ALPHA,        /* the color pass: sun, atmosphere, reflections, sprites and windows */
    GPU_STAGE_COLORREST,    /* the color pass: the rest, up to the menus */
    GPU_STAGE_DISPLAY,      /* the menus and the HUD, and the work that is left when the CPU calls glFinish */
    GPU_STAGES
};

/* Call the begin at the start of a frame (it starts the first stage), a stage call at the start of each next stage, and the end just before the swap. */
void frame_log_gpu_begin(void);
void frame_log_gpu_stage(int stage);
void frame_log_gpu_end(void);

/* The GPU time of the last frame that has a result (the sum of its stages), in milliseconds, or -1 when the driver has no timer query. */
double frame_log_gpu_ms(void);
double frame_log_gpu_stage_ms(int stage);

#endif

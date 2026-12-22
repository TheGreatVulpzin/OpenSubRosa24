/* The input of the ticks: one poll of the devices for each frame. See input_frame.c. */
#ifndef CL_INPUT_INPUT_FRAME_H
#define CL_INPUT_INPUT_FRAME_H

/* 1 when SR_INPUT_FRAME=1. */
int input_frame_enabled(void);
/* The main thread calls this once for each frame, before the ticks. */
void input_frame_sample(void);
/* The main thread calls this after the ticks of a frame: it does what a tick could not do, because it calls SDL. */
void input_frame_after_ticks(void);
/* A tick calls this at its start. */
void input_frame_tick_begin(void);
/* A tick calls this where it polled the keys, the mouse and the system events. */
void input_frame_poll(void);
/* A tick calls this when the cursor goes away: the motion of the mouse so far is dropped. */
void input_frame_flush_mouse(void);

#endif /* CL_INPUT_INPUT_FRAME_H */

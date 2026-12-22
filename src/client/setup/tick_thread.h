/* The thread of the ticks. See tick_thread.c. */
#ifndef CL_SETUP_TICK_THREAD_H
#define CL_SETUP_TICK_THREAD_H

/* The option Multithreading of the client (1 is on, the default, and the key multithreading= of config.txt). It turns on the input of the
 * frame, the ticks on a thread, the copy of the world and the ticks during the draw. The build of the hook has no such option. */
extern int cl_multithreading;
/* The state of one switch of the threads. A variable of the environment with that name wins when it is set (a test sets it, "0" is off). Without
 * it the option decides: 1 when the option is on. */
int threading_switch(const char *name);

/* 1 when SR_TICK_THREAD=1 and SR_INPUT_FRAME=1. The ticks need the input of the frame, as they must not call SDL. */
int tick_thread_enabled(void);

/* Run fn on the thread of the ticks and wait until it returns. The first call starts the thread. Without the switch it calls fn on the
 * calling thread. */
void tick_thread_run(void (*fn)(void));

/* 1 when the caller runs on the thread of the ticks. A call that needs the main thread (SDL or OpenGL) tests this. */
int tick_thread_active(void);

/* 1 when SR_TICK_ASYNC=1, SR_TICK_THREAD=1 and SR_DRAW_SNAPSHOT=1. The ticks of a frame then run while the main thread draws. */
int tick_thread_async(void);
/* Start fn on the thread of the ticks and return at once. tick_thread_wait waits until it returns. */
void tick_thread_start(void (*fn)(void));
void tick_thread_wait(void);
/* For a job that runs until the draw ends: the main thread calls tick_thread_finish, and the job tests tick_thread_should_stop. A job waits
 * with tick_thread_sleep, which returns at once when the main thread finishes. */
void tick_thread_finish(void);
int tick_thread_should_stop(void);
void tick_thread_sleep(unsigned ms);

#endif /* CL_SETUP_TICK_THREAD_H */

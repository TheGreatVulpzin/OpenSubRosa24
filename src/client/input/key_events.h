/* The system events of a frame and the letters of the text input. See key_events.c. */
#ifndef CL_INPUT_KEY_EVENTS_H
#define CL_INPUT_KEY_EVENTS_H

void __cdecl checksystemmessages(void);
/* The mouse buttons that went down in the events of the last checksystemmessages. */
unsigned input_frame_mouse_downs(void);
void __cdecl checksystemmessages_held(void);
int __cdecl getinputletter(int wait);

#endif /* CL_INPUT_KEY_EVENTS_H */

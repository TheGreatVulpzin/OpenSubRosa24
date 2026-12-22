/* See process_priority.h. This file includes the headers of Windows, so it has no header of the game. */
#include "setup/process_priority.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void process_priority_apply(void)
{
    static int done;
    const char *text = getenv("SR_PRIORITY");
    DWORD wanted = ABOVE_NORMAL_PRIORITY_CLASS;

    if (done)
        return;
    done = 1;
    if (text != NULL && text[0] != 0) {
        if (!strcmp(text, "normal"))
            return;
        if (!strcmp(text, "high"))
            wanted = HIGH_PRIORITY_CLASS;
    }
    if (GetPriorityClass(GetCurrentProcess()) != wanted && !SetPriorityClass(GetCurrentProcess(), wanted))
        fprintf(stderr, "PRIORITY could not be set, error %lu\n", (unsigned long)GetLastError());
}
#else
void process_priority_apply(void)
{
}
#endif

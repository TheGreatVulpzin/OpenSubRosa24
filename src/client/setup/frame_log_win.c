/* See frame_log_win.h. This file is the only one of the frame log that includes the headers of Windows, because they clash with the names of the game. */
#include "setup/frame_log_win.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define PSAPI_VERSION 2
#include <windows.h>
#include <psapi.h>

static uint64_t file_time(const FILETIME *t)
{
    return ((uint64_t)t->dwHighDateTime << 32) | t->dwLowDateTime;
}

void frame_log_win_sample(FrameLogWinStats *stats)
{
    FILETIME created, exited, kernel, user, idle, system_kernel, system_user;
    PROCESS_MEMORY_COUNTERS counters;

    memset(stats, 0, sizeof *stats);
    if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
        stats->process_cpu_100ns = file_time(&kernel) + file_time(&user);
    if (GetSystemTimes(&idle, &system_kernel, &system_user)) {
        stats->system_idle_100ns = file_time(&idle);
        /* The kernel time of the system includes the idle time. */
        stats->system_total_100ns = file_time(&system_kernel) + file_time(&system_user);
    }
    {
        DWORD_PTR process_mask = 0, system_mask = 0;

        if (GetProcessAffinityMask(GetCurrentProcess(), &process_mask, &system_mask))
            stats->affinity_mask = (uint64_t)process_mask;
        stats->priority_class = (uint32_t)GetPriorityClass(GetCurrentProcess());
    }
    memset(&counters, 0, sizeof counters);
    counters.cb = sizeof counters;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof counters)) {
        stats->working_set_bytes = counters.WorkingSetSize;
        stats->page_faults = counters.PageFaultCount;
    }
}

void frame_log_win_dump_pages(const char *path)
{
    const unsigned char *base = (const unsigned char *)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    unsigned i;

    for (i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (memcmp(sec[i].Name, ".data", 6) == 0) {
            uint32_t rva = sec[i].VirtualAddress, size = sec[i].Misc.VirtualSize, pages = (size + 4095u) / 4096u, p;
            PSAPI_WORKING_SET_EX_INFORMATION *info = (PSAPI_WORKING_SET_EX_INFORMATION *)malloc((size_t)pages * sizeof *info);
            unsigned char *bits = (unsigned char *)malloc(pages);
            FILE *f = fopen(path, "wb");

            if (info != NULL && bits != NULL && f != NULL) {
                for (p = 0; p < pages; p++)
                    info[p].VirtualAddress = (PVOID)(base + rva + (size_t)p * 4096u);
                if (QueryWorkingSetEx(GetCurrentProcess(), info, (DWORD)((size_t)pages * sizeof *info))) {
                    for (p = 0; p < pages; p++)
                        bits[p] = (unsigned char)((info[p].VirtualAttributes.Valid ? 1 : 0) | (info[p].VirtualAttributes.Shared ? 2 : 0));
                    fwrite(&rva, 4, 1, f);
                    fwrite(&size, 4, 1, f);
                    fwrite(bits, 1, pages, f);
                }
            }
            if (f != NULL)
                fclose(f);
            free(info);
            free(bits);
            return;
        }
    }
}
#else
void frame_log_win_sample(FrameLogWinStats *stats)
{
    memset(stats, 0, sizeof *stats);
}

void frame_log_win_dump_pages(const char *path)
{
    (void)path;
}
#endif

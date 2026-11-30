/* Offline differential test of the lifted functions.
 *
 * Usage: harness <subrosadedicated024d.exe> <sv_snapshot.bin> <sv_args.txt> [filter]
 *   filter: a part of a function name, or exact names separated by commas ("a,b,c"),
 *   or @file with one exact name per line (instrumentation/lift/gate.py --changed).
 *   HARNESS_ENV_DIR: the sandbox folder of the test environment (default build/harness_env),
 *   so that several harnesses can run at the same time.
 *   HARNESS_RESET=1: put the snapshot back before each function (results do not depend on
 *   the order of the functions).
 *   HARNESS_RETRY=0: do not run a call again from the snapshot when its original crashed
 *   or the two runs differ.
 *
 * 1. Load the 024d as a library (its code runs, its entry point does not).
 * 2. Fill its .data section from a snapshot of a running server (instrumentation/hook/record.c).
 * 3. For each recorded call (sv_args.txt): run the lifted version, undo its writes, run the
 *    original, and compare the .data writes (instrumentation/hook/verify.c), the return value and the
 *    memory that pointer arguments point to.
 *
 * No server, no players, no hooks: the lifted code calls the original game functions.
 * A recorded call where the original itself crashes (for example a pointer into the heap
 * of the server process) is skipped.
 *
 * Both versions run in the test environment of instrumentation/platform/plat_test.c: a fixed clock, a
 * heap pool, file writes in a sandbox and no network. The harness also compares what each
 * version does with the environment (packets sent, files written, heap blocks).
 * HARNESS_GAME_DIR is the server folder for file reads (default original/blackhouser).
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <ctype.h>
#include <intrin.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness_ui.h"
#include "hook.h"
#include "lifted_table.h"
#include "plat_test.h"
#include "platform.h"
#include "sr_runtime.h"
#include "sr_math.h"
#include "sr_server.h"
#include "verify.h"

#ifdef CL_HARNESS
int check_image_files(const char *input);
#endif


#define MAX_ARGS 64
#define BLOB 256
#define BUF 4096

typedef struct Snapshot {
    uint32_t base, data_rva, size;
    unsigned short cw;
    uint32_t npages;
    uint32_t *index;
    uint8_t *pages;
} Snapshot;

typedef struct Call {
    uint32_t rva;
    int n;
    char kind[MAX_ARGS];          /* 'V', 'M' or 'P' */
    uint32_t value[MAX_ARGS];
    uint8_t *blob[MAX_ARGS];      /* 'P': BLOB bytes */
    char has_value[MAX_ARGS];     /* 'P': the value is known (recordings after the fix) */
    int npackets;                 /* packets that the call received (E recvfrom lines) */
    PlatPacket *packets;
    int nreference;
    PlatPacket *reference;       /* S lines: packets after the input policy */
} Call;

static HMODULE g_mod;
static Snapshot g_snap;
static uint32_t g_image_size;
static uint8_t *g_buf[MAX_ARGS];      /* memory for the 'P' arguments */
static uint8_t g_after_new[MAX_ARGS][BUF];

/* ------------------------------------------------------------------ snapshot */

static int load_snapshot(const char *path)
{
    FILE *f = fopen(path, "rb");
    uint32_t magic, idx;
    uint32_t cap = 1024;
    if (!f)
        return 0;
    if (fread(&magic, 4, 1, f) != 1 || magic != 0x50414e53 || fread(&g_snap.base, 4, 1, f) != 1 ||
        fread(&g_snap.data_rva, 4, 1, f) != 1 || fread(&g_snap.size, 4, 1, f) != 1 ||
        fread(&g_snap.cw, 2, 1, f) != 1) {
        fclose(f);
        return 0;
    }
    g_snap.index = malloc(cap * 4);
    g_snap.pages = malloc((size_t)cap * 4096);
    while (fread(&idx, 4, 1, f) == 1 && idx != 0xffffffffu) {
        if (g_snap.npages == cap) {
            cap *= 2;
            g_snap.index = realloc(g_snap.index, cap * 4);
            g_snap.pages = realloc(g_snap.pages, (size_t)cap * 4096);
            if (!g_snap.index || !g_snap.pages)
                return 0;
        }
        g_snap.index[g_snap.npages] = idx;
        if (fread(g_snap.pages + (size_t)g_snap.npages * 4096, 4096, 1, f) != 1)
            break;
        g_snap.npages++;
    }
    fclose(f);
    return 1;
}

/* Heap regions of the server (after the .data pages in the snapshot). They must go to the
 * same addresses, before the harness itself uses the memory: map_regions runs first. */
typedef struct Region {
    uint32_t base, size;
    long offset;  /* content in the snapshot file */
    int mapped;
    uint8_t *shadow;  /* the content before the current call (both runs start from it) */
} Region;

static Region *g_regions;
static int g_nregions, g_mapped;
static char g_snap_path[MAX_PATH];

/* The system reserves memory in blocks of 64 KB. Two regions in one block need one reservation
 * for the block and one commit for each region. The table tells which blocks this program
 * reserved, so a region never commits memory that belongs to another owner. */
#define BLOCK 0x10000u
static uint8_t g_own_block[65536];

static int map_region(uint32_t base, uint32_t size)
{
    uint64_t end = (uint64_t)base + size;
    uint64_t block;

    for (block = base & ~(BLOCK - 1); block < end; block += BLOCK) {
        if (VirtualAlloc((void *)(uintptr_t)block, BLOCK, MEM_RESERVE | MEM_WRITE_WATCH, PAGE_READWRITE))
            g_own_block[block / BLOCK] = 1;
        else if (!g_own_block[block / BLOCK])
            return 0;
    }
    for (block = base & ~(BLOCK - 1); block < end; block += BLOCK) {
        uint64_t from = block > base ? block : base;
        uint64_t to = block + BLOCK < end ? block + BLOCK : end;
        if (!VirtualAlloc((void *)(uintptr_t)from, (SIZE_T)(to - from), MEM_COMMIT, PAGE_READWRITE))
            return 0;
    }
    return 1;
}

static void map_regions(const char *path)
{
    FILE *f = fopen(path, "rb");
    uint32_t idx, hdr[2];
    int cap = 256;
    if (!f)
        return;
    strncpy(g_snap_path, path, MAX_PATH - 1);
    fseek(f, 18, SEEK_SET);
    while (fread(&idx, 4, 1, f) == 1 && idx != 0xffffffffu)
        fseek(f, 4096, SEEK_CUR);
    g_regions = malloc(cap * sizeof(Region));
    while (fread(hdr, 4, 2, f) == 2) {
        Region *r;
        if (g_nregions == cap) {
            cap *= 2;
            g_regions = realloc(g_regions, cap * sizeof(Region));
        }
        r = &g_regions[g_nregions++];
        r->base = hdr[0];
        r->size = hdr[1];
        r->offset = ftell(f);
        /* malloc leaves the field with old heap bytes. apply_regions then skipped its malloc
         * and copied the region to that address: a crash or a silent overwrite, depending on
         * the heap content (gate.py --changed, 2026-10-15). */
        r->shadow = NULL;
        r->mapped = map_region(r->base, r->size);
        g_mapped += r->mapped;
        if (!r->mapped && getenv("HARNESS_REGIONS")) {
            MEMORY_BASIC_INFORMATION mbi;
            char module[MAX_PATH] = "";
            if (VirtualQuery((void *)(uintptr_t)r->base, &mbi, sizeof mbi)) {
                if (mbi.Type == MEM_IMAGE)
                    GetModuleFileNameA((HMODULE)mbi.AllocationBase, module, MAX_PATH);
                fprintf(stderr, "region not mapped: %08x size %x: owner base %p size %lx type %lx %s\n", r->base,
                        r->size, mbi.AllocationBase, (unsigned long)mbi.RegionSize, (unsigned long)mbi.Type, module);
            }
        }
        fseek(f, (long)r->size, SEEK_CUR);
    }
    fclose(f);
}

static void apply_regions(void)
{
    FILE *f = fopen(g_snap_path, "rb");
    int i;
    if (!f)
        return;
    for (i = 0; i < g_nregions; i++) {
        if (!g_regions[i].mapped)
            continue;
        fseek(f, g_regions[i].offset, SEEK_SET);
        if (fread((void *)(uintptr_t)g_regions[i].base, g_regions[i].size, 1, f) != 1) {
            g_regions[i].mapped = 0;
            continue;
        }
        if (!g_regions[i].shadow)
            g_regions[i].shadow = malloc(g_regions[i].size);
        if (g_regions[i].shadow)
            memcpy(g_regions[i].shadow, (void *)(uintptr_t)g_regions[i].base, g_regions[i].size);
        else
            g_regions[i].mapped = 0;
    }
    fclose(f);
}

/* Heap writes. The verifier undoes the .data writes of the lifted run, but the heap regions
 * of the snapshot are outside .data. Write watch finds the pages that each run writes:
 * after the lifted run they go back to the shadow copy, so the original starts from the
 * same heap, and the harness compares the pages of both runs. */
typedef struct HeapPage {
    uint8_t *addr;
    uint8_t data[4096];  /* the page after the lifted run */
} HeapPage;

static HeapPage *g_heap_pages;
static int g_nheap, g_heap_cap;
static void **g_watch_buf;
static ULONG_PTR g_watch_cap;

static void heap_reset_watch(void)
{
    int i;
    for (i = 0; i < g_nregions; i++)
        if (g_regions[i].mapped)
            ResetWriteWatch((void *)(uintptr_t)g_regions[i].base, g_regions[i].size);
}

/* Pages written in region i since the last reset. Returns the count (g_watch_buf). */
static ULONG_PTR heap_written(int i)
{
    ULONG_PTR count, pages = g_regions[i].size / 4096 + 1;
    ULONG gran;
    if (pages > g_watch_cap) {
        g_watch_buf = realloc(g_watch_buf, pages * sizeof(void *));
        g_watch_cap = pages;
    }
    count = g_watch_cap;
    if (GetWriteWatch(0, (void *)(uintptr_t)g_regions[i].base, g_regions[i].size, g_watch_buf, &count, &gran) != 0)
        return 0;
    return count;
}

/* After the lifted run: keep its pages and put the shadow content back. */
static void heap_after_lifted(void)
{
    int i;
    g_nheap = 0;
    for (i = 0; i < g_nregions; i++) {
        ULONG_PTR k, n;
        if (!g_regions[i].mapped)
            continue;
        n = heap_written(i);
        for (k = 0; k < n; k++) {
            uint8_t *page = g_watch_buf[k];
            if (g_nheap == g_heap_cap) {
                g_heap_cap = g_heap_cap ? g_heap_cap * 2 : 256;
                g_heap_pages = realloc(g_heap_pages, g_heap_cap * sizeof(HeapPage));
            }
            g_heap_pages[g_nheap].addr = page;
            memcpy(g_heap_pages[g_nheap].data, page, 4096);
            memcpy(page, g_regions[i].shadow + (page - (uint8_t *)(uintptr_t)g_regions[i].base), 4096);
            g_nheap++;
        }
    }
    heap_reset_watch();
}

static int same_page(const uint8_t *a, const uint8_t *b, int *at)
{
    int i;
    for (i = 0; i < 4096; i += 4) {
        float x, y;
        if (memcmp(a + i, b + i, 4) == 0)
            continue;
        memcpy(&x, a + i, 4);
        memcpy(&y, b + i, 4);
        if (!sv_same_float(x, y)) {
            *at = i;
            return 0;
        }
    }
    return 1;
}

static int cmp_heap_page(const void *a, const void *b)
{
    uintptr_t x = (uintptr_t)((const HeapPage *)a)->addr, y = (uintptr_t)((const HeapPage *)b)->addr;
    return x < y ? -1 : x > y;
}

/* After the original run: compare the pages that either run wrote, then make the state
 * after the original the new shadow. Returns 1 when the heap writes are the same. */
static int heap_after_original(char *why, size_t n)
{
    int i, k, same = 1, at;
    /* Sorted by address: the lookup of each page that the original wrote is a binary search
     * (a linear search made the area functions take minutes). */
    qsort(g_heap_pages, (size_t)g_nheap, sizeof(HeapPage), cmp_heap_page);
    for (k = 0; k < g_nheap && same; k++)
        if (!same_page(g_heap_pages[k].data, g_heap_pages[k].addr, &at)) {
            snprintf(why, n, "heap: memory at %08x differs", (unsigned)(uintptr_t)(g_heap_pages[k].addr + at));
            same = 0;
        }
    for (i = 0; i < g_nregions; i++) {
        ULONG_PTR j, cnt;
        uint8_t *base = (uint8_t *)(uintptr_t)g_regions[i].base;
        if (!g_regions[i].mapped)
            continue;
        cnt = heap_written(i);
        for (j = 0; j < cnt; j++) {
            uint8_t *page = g_watch_buf[j];
            uint8_t *old = g_regions[i].shadow + (page - base);
            /* A page that only the original wrote: the lifted run left the shadow content. */
            if (same) {
                int lifted_wrote = bsearch(&page, g_heap_pages, (size_t)g_nheap, sizeof(HeapPage), cmp_heap_page) != NULL;
                if (!lifted_wrote && !same_page(old, page, &at)) {
                    snprintf(why, n, "heap: lifted did not write %08x", (unsigned)(uintptr_t)(page + at));
                    same = 0;
                }
            }
            memcpy(old, page, 4096);
        }
    }
    for (k = 0; k < g_nheap; k++) {
        for (i = 0; i < g_nregions; i++) {
            uint8_t *base = (uint8_t *)(uintptr_t)g_regions[i].base;
            if (g_regions[i].mapped && g_heap_pages[k].addr >= base && g_heap_pages[k].addr < base + g_regions[i].size)
                memcpy(g_regions[i].shadow + (g_heap_pages[k].addr - base), g_heap_pages[k].addr, 4096);
        }
    }
    heap_reset_watch();
    return same;
}

/* Put the snapshot into .data. Pointers into the image move with the load address: each
 * dword in the old image range gets the relocation delta (a small risk for an int that
 * looks like an address). */
static double now_ms(void)
{
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return (double)t.QuadPart * 1000.0 / (double)f.QuadPart;
}

static void apply_snapshot(void)
{
    uint8_t *data = (uint8_t *)(sr_base + g_snap.data_rva);
    uint32_t delta = (uint32_t)sr_base - g_snap.base;
    uint32_t i;
    DWORD old;
    double t0 = now_ms(), t1, t2;
    VirtualProtect(data, g_snap.size, PAGE_READWRITE, &old);
    t1 = now_ms();
    memset(data, 0, g_snap.size);
    t2 = now_ms();
    if (getenv("HARNESS_TIMING"))
        fprintf(stderr, "apply_snapshot: protect %.0f ms, memset %.0f ms\n", t1 - t0, t2 - t1);
    for (i = 0; i < g_snap.npages; i++) {
        uint32_t *w = (uint32_t *)(data + (size_t)g_snap.index[i] * 4096);
        int k;
        memcpy(w, g_snap.pages + (size_t)i * 4096, 4096);
        if (delta)
            for (k = 0; k < 1024; k++)
                if (w[k] >= g_snap.base && w[k] < g_snap.base + g_image_size)
                    w[k] += delta;
    }
    t1 = now_ms();
    apply_regions();
    t2 = now_ms();
    plat_test_patch_globals();
    if (getenv("HARNESS_TIMING"))
        fprintf(stderr, "apply_snapshot: copy %.0f ms, regions %.0f ms, patch %.0f ms, %u pages\n", t1 - t0,
                t2 - t1, now_ms() - t2, (unsigned)g_snap.npages);
}

/* The loader does not resolve the imports of an .exe that LoadLibrary loads. Fill the
 * import address table here: by name, or by ordinal (the WinSock imports of the 024d). */
static int resolve_imports(void)
{
    IMAGE_NT_HEADERS32 *nt = (IMAGE_NT_HEADERS32 *)(sr_base + ((IMAGE_DOS_HEADER *)sr_base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(sr_base + dir.VirtualAddress);
    int count = 0;
    for (; d->Name; d++) {
        const char *dll = (const char *)(sr_base + d->Name);
        HMODULE m = LoadLibraryA(dll);
        IMAGE_THUNK_DATA32 *names = (IMAGE_THUNK_DATA32 *)(sr_base + (d->OriginalFirstThunk ? d->OriginalFirstThunk
                                                                                            : d->FirstThunk));
        IMAGE_THUNK_DATA32 *iat = (IMAGE_THUNK_DATA32 *)(sr_base + d->FirstThunk);
        DWORD old;
        if (!m) {
            fprintf(stderr, "cannot load %s\n", dll);
            return 0;
        }
        for (; names->u1.AddressOfData; names++, iat++) {
            FARPROC fn;
            void *stub;
            if (IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal)) {
                fn = GetProcAddress(m, (LPCSTR)(uintptr_t)IMAGE_ORDINAL32(names->u1.Ordinal));
                stub = plat_lookup(dll, NULL, IMAGE_ORDINAL32(names->u1.Ordinal));
            } else {
                const char *name = (const char *)((IMAGE_IMPORT_BY_NAME *)(sr_base + names->u1.AddressOfData))->Name;
                fn = GetProcAddress(m, name);
                stub = plat_lookup(dll, name, 0);
            }
            if (stub)
                fn = (FARPROC)stub;
            if (getenv("HARNESS_CRASH_STACK") && !IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal)) {
                const char *shown = (const char *)((IMAGE_IMPORT_BY_NAME *)(sr_base + names->u1.AddressOfData))->Name;
                if (!strcmp(shown, "fopen") || !strcmp(shown, "fclose") || !strcmp(shown, "_chdir"))
                    fprintf(stderr, "import %s %s -> %p (stub %p, module %p)\n", dll, shown, (void *)fn, stub, (void *)m);
            }
            VirtualProtect(&iat->u1.Function, 4, PAGE_READWRITE, &old);
            iat->u1.Function = (DWORD)(uintptr_t)fn;
            VirtualProtect(&iat->u1.Function, 4, old, &old);
            count++;
        }
    }
    return count;
}

/* ------------------------------------------------------------------ recorded calls */

static Call *g_calls;
static int g_ncalls;

static int hexval(char c)
{
    return c <= '9' ? c - '0' : (c | 32) - 'a' + 10;
}

/* Hex bytes up to the next space. Returns the count. */
static int hex_bytes(const char *hex, unsigned char *out, int max)
{
    int k;
    for (k = 0; k < max && isxdigit((unsigned char)hex[2 * k]) && isxdigit((unsigned char)hex[2 * k + 1]); k++)
        out[k] = (unsigned char)(hexval(hex[2 * k]) * 16 + hexval(hex[2 * k + 1]));
    return k;
}

/* "E recvfrom V:s V:len V:flags V:fromlen o:<data> o:<from> r:<ret>" (instrumentation/hook/record_imports.c),
 * or "E recv V:s V:len V:flags o:<data> r:<ret>": add the packet to the call. */
static void add_packet(Call *c, char *line)
{
    PlatPacket *p;
    char *tok, *data = NULL, *from = NULL;
    int outs = 0;
    c->packets = realloc(c->packets, (c->npackets + 1) * sizeof(PlatPacket));
    p = &c->packets[c->npackets];
    memset(p, 0, sizeof *p);
    p->ret = -1;
    for (tok = strtok(line, " \r\n"); tok; tok = strtok(NULL, " \r\n")) {
        if (!strncmp(tok, "o:", 2) && outs++ == 0)
            data = tok + 2;
        else if (!strncmp(tok, "o:", 2))
            from = tok + 2;
        else if (!strncmp(tok, "r:", 2))
            p->ret = (int)strtoul(tok + 2, NULL, 16);
    }
    if (data && p->ret > 0) {
        p->data = malloc((size_t)p->ret);
        p->len = hex_bytes(data, p->data, p->ret);
    }
    if (from)
        p->fromlen = hex_bytes(from, p->from, (int)sizeof p->from);
    c->npackets++;
}

/* Hand-written functions (src/server/) that the lifter does not convert. The recordings have
 * no call of a function without a record hook. A function without arguments then runs once
 * from the snapshot. */
#ifdef CL_HARNESS
/* The client has no hand-written function. */
static const LfEntry hand_table[1] = { { NULL } };
#define HAND_COUNT 0
#else
static const LfEntry hand_table[] = {
    { "loadaccountsserver", 0xe2e0, (void *)(uintptr_t)sr_loadaccountsserver, 0, LF_RET_VOID, 4, "" },
};
#define HAND_COUNT ((int)(sizeof hand_table / sizeof hand_table[0]))
#endif

#ifdef CL_HARNESS
/* A crash outside the guarded runs ends the harness without a word. Log the first ones. */
static LONG CALLBACK crash_log(EXCEPTION_POINTERS *ep)
{
    static int n;
    const EXCEPTION_RECORD *r = ep->ExceptionRecord;
    uintptr_t at = (uintptr_t)r->ExceptionAddress;
    if ((r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || r->ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION ||
         r->ExceptionCode == EXCEPTION_PRIV_INSTRUCTION || r->ExceptionCode == EXCEPTION_STACK_OVERFLOW) && n++ < 5) {
        fprintf(stderr, "exception 0x%08lx at 0x%08x (image+0x%x)", (unsigned long)r->ExceptionCode, (unsigned)at,
                (unsigned)(at - sr_base));
        if (r->NumberParameters >= 2)
            fprintf(stderr, ", %s of 0x%08x", r->ExceptionInformation[0] ? "write" : "read",
                    (unsigned)r->ExceptionInformation[1]);
        fprintf(stderr, " eax=%08x esp=%08x\n", (unsigned)ep->ContextRecord->Eax, (unsigned)ep->ContextRecord->Esp);
        if (getenv("HARNESS_CRASH_STACK")) {
            /* The words on the stack that point into the image are return addresses: they show the
             * chain of calls that led to the crash. */
            const uint32_t *stack = (const uint32_t *)(uintptr_t)ep->ContextRecord->Esp;
            MEMORY_BASIC_INFORMATION mbi;
            int k;
            if (VirtualQuery((const void *)at, &mbi, sizeof mbi)) {
                fprintf(stderr, "  page of the address: base %p, allocation %p, state 0x%lx, protect 0x%lx, type 0x%lx",
                        mbi.BaseAddress, mbi.AllocationBase, (unsigned long)mbi.State, (unsigned long)mbi.Protect,
                        (unsigned long)mbi.Type);
                if (!IsBadReadPtr((const void *)at, 8))
                    fprintf(stderr, ", bytes %02x %02x %02x %02x", ((const unsigned char *)at)[0],
                            ((const unsigned char *)at)[1], ((const unsigned char *)at)[2],
                            ((const unsigned char *)at)[3]);
                fprintf(stderr, "\n");
            }
            fprintf(stderr, "  ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x ebp=%08x\n", (unsigned)ep->ContextRecord->Ecx,
                    (unsigned)ep->ContextRecord->Edx, (unsigned)ep->ContextRecord->Ebx,
                    (unsigned)ep->ContextRecord->Esi, (unsigned)ep->ContextRecord->Edi,
                    (unsigned)ep->ContextRecord->Ebp);
            for (k = 0; k < 160 && !IsBadReadPtr(stack + k, 4); k++) {
                if (stack[k] >= sr_base && stack[k] < sr_base + 0x1400000)
                    fprintf(stderr, "  stack[%d] = image+0x%x\n", k, (unsigned)(stack[k] - sr_base));
            }
        }
        fflush(stderr);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

static const LfEntry *table_entry(int i)
{
    return i < lf_table_count ? &lf_table[i] : &hand_table[i - lf_table_count];
}

/* A function with a variable list has extra words of kind 'x' at the end of its row. A call
 * that leaves out some of them gets value words of 0, so its word count fits the row. */
static void fill_variable_words(void)
{
    int i, j, k;
    for (i = 0; i < g_ncalls; i++) {
        Call *c = &g_calls[i];
        for (j = 0; j < lf_table_count + HAND_COUNT; j++) {
            const LfEntry *e = table_entry(j);
            if (e->rva != c->rva || c->n >= e->dwords || e->args[c->n] != 'x')
                continue;
            for (k = c->n; k < e->dwords; k++) {
                c->kind[k] = 'V';
                c->value[k] = 0;
            }
            c->n = e->dwords;
            break;
        }
    }
}

static void add_hand_calls(void)
{
    int i, j;
    for (i = 0; i < HAND_COUNT; i++) {
        const LfEntry *e = &hand_table[i];
        for (j = 0; j < g_ncalls && g_calls[j].rva != e->rva; j++)
            ;
        if (j < g_ncalls || e->dwords != 0)
            continue;
        g_calls = realloc(g_calls, (g_ncalls + 1) * sizeof(Call));
        memset(&g_calls[g_ncalls], 0, sizeof(Call));
        g_calls[g_ncalls++].rva = e->rva;
    }
}

static int load_calls(const char *path)
{
    FILE *f = fopen(path, "r");
    /* An E line holds up to 64 KB of bytes as hex (instrumentation/hook/record.c). */
    static char line[(64u << 10) * 2 + 4096];
    int cap = 1024;
    int last = -1;            /* the call that the E lines belong to */
    if (!f)
        return 0;
    g_calls = calloc(cap, sizeof(Call));
    while (fgets(line, sizeof line, f)) {
        Call *c;
        char *p = line, *tok;
        if (last >= 0 && (!strncmp(line, "E recvfrom ", 11) || !strncmp(line, "E recv ", 7))) {
            add_packet(&g_calls[last], line);
            continue;
        }
        if (last >= 0 && !strncmp(line, "S recvfrom ", 11)) {
            Call ref = {0};
            ref.packets = g_calls[last].reference;
            ref.npackets = g_calls[last].nreference;
            add_packet(&ref, line);
            g_calls[last].reference = ref.packets;
            g_calls[last].nreference = ref.npackets;
            continue;
        }
        if (line[0] == 'Z')
            last = -1;
        if (line[0] != 'R')
            continue;
        last = -1;
        if (g_ncalls == cap) {
            cap *= 2;
            g_calls = realloc(g_calls, cap * sizeof(Call));
            memset(g_calls + g_ncalls, 0, (cap - g_ncalls) * sizeof(Call));
        }
        c = &g_calls[g_ncalls];
        strtok(p, " \r\n");
        tok = strtok(NULL, " \r\n");
        if (!tok)
            continue;
        c->rva = strtoul(tok, NULL, 16);
        while ((tok = strtok(NULL, " \r\n")) && c->n < MAX_ARGS) {
            c->kind[c->n] = tok[0];
            if (tok[0] == 'P') {
                int k;
                const char *hex = tok + 2, *colon = strchr(tok + 2, ':');
                c->has_value[c->n] = colon != NULL;  /* new format: P:value:blob */
                if (colon) {
                    c->value[c->n] = strtoul(tok + 2, NULL, 16);
                    hex = colon + 1;
                }
                c->blob[c->n] = malloc(BLOB);
                for (k = 0; k < BLOB && hex[2 * k] && hex[2 * k + 1]; k++)
                    c->blob[c->n][k] = (uint8_t)(hexval(hex[2 * k]) * 16 + hexval(hex[2 * k + 1]));
            } else {
                c->value[c->n] = strtoul(tok + 2, NULL, 16);
            }
            c->n++;
        }
        last = g_ncalls++;
    }
    fclose(f);
    return 1;
}

/* 0 when a value argument was recorded as a pointer without its value (old recordings). */
static int args_usable(const Call *c, const char *kinds)
{
    int i;
    for (i = 0; i < c->n; i++)
        if (c->kind[i] == 'P' && kinds[i] != 'p' && !c->has_value[i])
            return 0;
    return 1;
}

/* 1 when a value argument is an address inside the stack of this thread. A pointer to a
 * local of the server that Ghidra typed as an int (rotateorientation gets "(int)&local_38")
 * has no content here, and both versions would write over the stack of the harness. */
/* The name filter: a part of a name, or a list of exact names (commas or @file). */
static char *g_names;  /* ",a,b,c," for an exact list, NULL for a part of a name */
static const char *g_part;

static void set_filter(const char *filter)
{
    size_t n;
    if (!filter)
        return;
    if (filter[0] == '@') {
        FILE *f = fopen(filter + 1, "r");
        char line[256];
        g_names = calloc(1, 2);
        g_names[0] = ',';
        n = 1;
        while (f && fgets(line, sizeof line, f)) {
            size_t k = strcspn(line, " \r\n");
            if (!k)
                continue;
            g_names = realloc(g_names, n + k + 2);
            memcpy(g_names + n, line, k);
            n += k;
            g_names[n++] = ',';
            g_names[n] = '\0';
        }
        if (f)
            fclose(f);
        return;
    }
    if (!strchr(filter, ',')) {
        g_part = filter;
        return;
    }
    n = strlen(filter);
    g_names = malloc(n + 3);
    snprintf(g_names, n + 3, ",%s,", filter);
}

static int filter_match(const char *name)
{
    char key[96];
    if (g_part)
        return strstr(name, g_part) != NULL;
    if (!g_names)
        return 1;
    snprintf(key, sizeof key, ",%s,", name);
    return strstr(g_names, key) != NULL;
}

static int points_into_stack(const Call *c, const char *kinds)
{
    ULONG_PTR low, high;
    int i;
    GetCurrentThreadStackLimits(&low, &high);
    for (i = 0; i < c->n; i++)
        if ((c->kind[i] == 'V' || (c->kind[i] == 'P' && kinds[i] != 'p')) && c->value[i] >= low &&
            c->value[i] < high)
            return 1;
    return 0;
}

/* Arguments of a call: values, relocated image addresses, and fresh copies of the blobs
 * for pointer parameters. A value parameter that looked like an address gets its value. */
static void build_args(const Call *c, const char *kinds, uint32_t *a)
{
    int i;
    for (i = 0; i < c->n; i++) {
        if (c->kind[i] == 'M') {
            a[i] = (uint32_t)sr_base + c->value[i];
        } else if (c->kind[i] == 'P' && kinds[i] != 'p') {
            a[i] = c->value[i];
        } else if (c->kind[i] == 'P') {
            memset(g_buf[i], 0, BUF);
            memcpy(g_buf[i] + BUF / 2, c->blob[i], BLOB);
            a[i] = (uint32_t)(uintptr_t)(g_buf[i] + BUF / 2);
        } else {
            a[i] = c->value[i];
        }
    }
}

/* ------------------------------------------------------------------ calls */

/* cdecl call with n dwords of arguments. Returns EAX, EDX and ST0 (for LF_RET_FLOAT). */
static void invoke(void *fn, const uint32_t *args, int n, int kind, uint32_t *r_eax, uint32_t *r_edx, double *r_f)
{
    uint32_t ra = 0, rd = 0;
    double rf = 0;
    int n4 = n * 4;
    unsigned short cw = g_snap.cw;
    __asm {
        mov  ebx, esp
        sub  esp, n4
        and  esp, -16
        mov  esi, args
        xor  edx, edx
    copy_loop:
        cmp  edx, n4
        jae  copy_done
        mov  eax, [esi + edx]
        mov  [esp + edx], eax
        add  edx, 4
        jmp  copy_loop
    copy_done:
        fninit
        fldcw cw
        call fn
        mov  ra, eax
        mov  rd, edx
        mov  esp, ebx
        cmp  kind, 3        ; LF_RET_FLOAT
        jne  no_float
        fstp rf
    no_float:
        fninit
    }
    *r_eax = ra;
    *r_edx = rd;
    *r_f = rf;
}

static char g_crash[128];  /* the last exception: code, place and data address */

static int crash_filter(EXCEPTION_POINTERS *ep)
{
    EXCEPTION_RECORD *er = ep->ExceptionRecord;
    uintptr_t at = (uintptr_t)er->ExceptionAddress;
    uintptr_t addr = er->NumberParameters >= 2 ? er->ExceptionInformation[1] : 0;
    if (at >= sr_base && at < sr_base + g_image_size)
        snprintf(g_crash, sizeof g_crash, "exception %08lx at 024d+%x, address %08x", er->ExceptionCode,
                 (unsigned)(at - sr_base), (unsigned)addr);
    else
        snprintf(g_crash, sizeof g_crash, "exception %08lx at %p, address %08x", er->ExceptionCode, (void *)at,
                 (unsigned)addr);
    return EXCEPTION_EXECUTE_HANDLER;
}

/* Probes: HARNESS_PROBE=rva[:espoff],... puts an INT3 on each instruction of the original
 * and prints ST0, ST1 and the float at [esp+espoff] when it runs ("rva:espoff*": the 3
 * floats that [esp+espoff] points to). Compare the intermediate
 * values of the original with printf()s put in the lifted C. */
#define MAX_PROBES 16
static struct {
    uint32_t rva, espoff;
    int has_off;
    uint8_t byte;
} g_probe[MAX_PROBES];
static int g_nprobe, g_rearm = -1;

static double x87_to_double(const BYTE *r)
{
    uint64_t m;
    int e = (r[8] | (r[9] << 8)) & 0x7fff;
    memcpy(&m, r, 8);
    if (e == 0 && m == 0)
        return (r[9] & 0x80) ? -0.0 : 0.0;
    return ((r[9] & 0x80) ? -1 : 1) * ldexp((double)m, e - 16383 - 63);
}

static LONG CALLBACK probe_handler(EXCEPTION_POINTERS *ep)
{
    CONTEXT *c = ep->ContextRecord;
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    int k;
    if (code == EXCEPTION_SINGLE_STEP && g_rearm >= 0) {
        *(uint8_t *)(sr_base + g_probe[g_rearm].rva) = 0xcc;
        g_rearm = -1;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code != EXCEPTION_BREAKPOINT)
        return EXCEPTION_CONTINUE_SEARCH;
    for (k = 0; k < g_nprobe; k++) {
        if ((uintptr_t)ep->ExceptionRecord->ExceptionAddress != sr_base + g_probe[k].rva)
            continue;
        printf("  probe %05x: st0 %.17g st1 %.17g", g_probe[k].rva, x87_to_double(c->FloatSave.RegisterArea),
               x87_to_double(c->FloatSave.RegisterArea + 10));
        if (g_probe[k].has_off == 2) {
            const float *v = *(const float **)(uintptr_t)(c->Esp + g_probe[k].espoff);
            printf(" *[esp+%x] %.9g %.9g %.9g", g_probe[k].espoff, v[0], v[1], v[2]);
        } else if (g_probe[k].has_off) {
            float f;
            memcpy(&f, (void *)(uintptr_t)(c->Esp + g_probe[k].espoff), 4);
            printf(" [esp+%x] %.9g (%08x)", g_probe[k].espoff, f, *(uint32_t *)&f);
        }
        printf(" eax %x ebx %x esi %x edi %x ebp %x\n", c->Eax, c->Ebx, c->Esi, c->Edi, c->Ebp);
        *(uint8_t *)(sr_base + g_probe[k].rva) = g_probe[k].byte;
        c->Eip = (DWORD)(sr_base + g_probe[k].rva);
        c->EFlags |= 0x100;  /* single step, then put the INT3 back */
        g_rearm = k;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void set_probes(const char *spec)
{
    while (spec && *spec && g_nprobe < MAX_PROBES) {
        char *end;
        DWORD old;
        uint8_t *p;
        g_probe[g_nprobe].rva = strtoul(spec, &end, 16);
        if (*end == ':') {
            g_probe[g_nprobe].espoff = strtoul(end + 1, &end, 16);
            g_probe[g_nprobe].has_off = 1;
            if (*end == '*') {  /* rva:off*: [esp+off] is a pointer to 3 floats */
                g_probe[g_nprobe].has_off = 2;
                end++;
            }
        }
        p = (uint8_t *)(sr_base + g_probe[g_nprobe].rva);
        VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &old);
        g_probe[g_nprobe].byte = *p;
        *p = 0xcc;
        g_nprobe++;
        spec = *end == ',' ? end + 1 : NULL;
    }
    if (g_nprobe)
        AddVectoredExceptionHandler(1, probe_handler);
}

/* Watchpoint: HARNESS_WATCH=rva puts a hardware data breakpoint (DR0, 4 bytes, writes) on
 * one .data address and prints each instruction that writes it, with the new value. The
 * place is an RVA in the 024d, or an address in the harness (the lifted code). */
static uint32_t g_watch;
static int g_forbid_read, g_forbid_hits;

static LONG CALLBACK watch_handler(EXCEPTION_POINTERS *ep)
{
    CONTEXT *c = ep->ContextRecord;
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code == 0xE0574348) {  /* raised by set_watch: load the debug registers */
        c->Dr0 = (uintptr_t)sr_base + g_watch;
        c->Dr7 = 1 | ((g_forbid_read ? 3u : 1u) << 16) | (3u << 18);
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code == 0xE0574349) {
        c->Dr7 = 0;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code == EXCEPTION_SINGLE_STEP && (c->Dr6 & 1)) {
        if (g_forbid_read) {
            g_forbid_hits++;
            c->Dr6 = c->Dr7 = 0;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        uintptr_t at = c->Eip;
        uint32_t v = *(uint32_t *)(sr_base + g_watch);
        float f;
        memcpy(&f, &v, 4);
        if (at >= sr_base && at < sr_base + g_image_size)
            printf("  write %08x (%.9g) after 024d+%x\n", v, f, (unsigned)(at - sr_base));
        else
            printf("  write %08x (%.9g) after %p (harness)\n", v, f, (void *)at);
        c->Dr6 = 0;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void set_watch(const char *spec)
{
    if (!spec)
        return;
    g_watch = strtoul(spec, NULL, 16);
    AddVectoredExceptionHandler(1, watch_handler);
    RaiseException(0xE0574348, 0, 0, NULL);
}

/* Coverage: HARNESS_COVER=<blocks file> (instrumentation/ghidra/ExportBlocks.java). The harness runs
 * only the original of each call, with an INT3 on each basic block of the function, and
 * prints "cover <call> <rva> <path hash> <blocks hit>". Each INT3 fires once per call: the
 * handler puts the byte back and marks the block. instrumentation/lift/min_calls.py keeps a few calls
 * for each path and writes a shorter sv_args file. */
typedef struct CoverFunc {
    uint32_t rva;
    int n;
    uint32_t *block;   /* sorted RVAs */
    uint8_t *byte;     /* the original first byte of each block */
} CoverFunc;
static CoverFunc *g_cover;
static int g_ncover;
static CoverFunc *g_cover_now;   /* the function of the running call */
static uint8_t *g_cover_hit;

static LONG CALLBACK cover_handler(EXCEPTION_POINTERS *ep)
{
    uint32_t at;
    int lo, hi;
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT || !g_cover_now)
        return EXCEPTION_CONTINUE_SEARCH;
    at = (uint32_t)((uintptr_t)ep->ExceptionRecord->ExceptionAddress - sr_base);
    lo = 0;
    hi = g_cover_now->n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (g_cover_now->block[mid] == at) {
            *(uint8_t *)(sr_base + at) = g_cover_now->byte[mid];
            g_cover_hit[mid] = 1;
            ep->ContextRecord->Eip = (DWORD)(sr_base + at);
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        if (g_cover_now->block[mid] < at)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static int load_cover(const char *path)
{
    FILE *f = fopen(path, "r");
    static char line[1 << 16];
    int cap = 512, most = 0;
    if (!f)
        return 0;
    g_cover = calloc(cap, sizeof(CoverFunc));
    while (fgets(line, sizeof line, f)) {
        CoverFunc *c;
        char *tok = strtok(line, " \r\n");
        int bcap = 64;
        if (!tok)
            continue;
        if (g_ncover == cap)
            g_cover = realloc(g_cover, (cap *= 2) * sizeof(CoverFunc));
        c = &g_cover[g_ncover++];
        c->rva = strtoul(tok, NULL, 16);
        c->n = 0;
        c->block = malloc(bcap * sizeof(uint32_t));
        while ((tok = strtok(NULL, " \r\n"))) {
            if (c->n == bcap)
                c->block = realloc(c->block, (bcap *= 2) * sizeof(uint32_t));
            c->block[c->n++] = strtoul(tok, NULL, 16);
        }
        c->byte = malloc(c->n ? c->n : 1);
        if (c->n > most)
            most = c->n;
    }
    fclose(f);
    g_cover_hit = malloc(most ? most : 1);
    return 1;
}

/* After the .text is writable: keep the original first byte of each block. */
static void cover_init(void)
{
    IMAGE_NT_HEADERS32 *nt = (IMAGE_NT_HEADERS32 *)(sr_base + ((IMAGE_DOS_HEADER *)sr_base)->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    DWORD old;
    int i, k;
    VirtualProtect((void *)(sr_base + s->VirtualAddress), s->Misc.VirtualSize, PAGE_EXECUTE_READWRITE, &old);
    for (i = 0; i < g_ncover; i++)
        for (k = 0; k < g_cover[i].n; k++)
            g_cover[i].byte[k] = *(uint8_t *)(sr_base + g_cover[i].block[k]);
    AddVectoredExceptionHandler(1, cover_handler);
}

static CoverFunc *cover_find(uint32_t rva)
{
    int i;
    for (i = 0; i < g_ncover; i++)
        if (g_cover[i].rva == rva)
            return &g_cover[i];
    return NULL;
}

static void cover_arm(CoverFunc *c, int on)
{
    int k;
    for (k = 0; k < c->n; k++)
        *(uint8_t *)(sr_base + c->block[k]) = on ? 0xcc : c->byte[k];
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);
    if (on)
        memset(g_cover_hit, 0, c->n);
    g_cover_now = on ? c : NULL;
}

/* HARNESS_TIME=1: no comparison. Each call runs the C version and the original once with the
 * verifier (a warm-up that also finds the pages they write), then once each from the same
 * state with no page protection, in turns (the first of the two changes with each call). The
 * cycles of the timed runs add up for each function. instrumentation/lift/bench.py adds the results of
 * all the recordings. */
static int g_time;

static int safe_invoke(void *fn, const uint32_t *args, int n, int kind, uint32_t *r_eax, uint32_t *r_edx,
                       double *r_f)
{
    __try {
        invoke(fn, args, n, kind, r_eax, r_edx, r_f);
    } __except (crash_filter(GetExceptionInformation())) {
        return 0;
    }
    return 1;
}

/* HARNESS_TOUCH=<file>: no comparison. The harness runs one version of each call (the original,
 * or the C version with HARNESS_TOUCH_LIFTED=1) with every page of the snapshot set to no access.
 * The first access to a page gives the page back and marks it. At the end the file lists the
 * pages that the calls touched: "D <page of .data> <kind>" and "H <address of a heap page> <kind>".
 * Kind is a bit set: 1 = an access read the page, 2 = an access wrote it (first access of a call).
 * instrumentation/recording/trim_snapshot.py keeps only these pages. */
static const char *g_touch_path;
static int g_touch_lifted, g_touch_armed;
static uint8_t *g_touch_data;    /* one byte for each page of .data */
static uint8_t **g_touch_heap;   /* one array of bytes for each heap region */

static void touch_protect(DWORD prot)
{
    DWORD old;
    int i;
    VirtualProtect((void *)(sr_base + g_snap.data_rva), g_snap.size, prot, &old);
    for (i = 0; i < g_nregions; i++) {
        uint64_t block, end = (uint64_t)g_regions[i].base + g_regions[i].size;
        if (!g_regions[i].mapped)
            continue;
        for (block = g_regions[i].base & ~(BLOCK - 1); block < end; block += BLOCK) {
            uint64_t from = block > g_regions[i].base ? block : g_regions[i].base;
            uint64_t to = block + BLOCK < end ? block + BLOCK : end;
            VirtualProtect((void *)(uintptr_t)from, (SIZE_T)(to - from), prot, &old);
        }
    }
}

static LONG CALLBACK touch_handler(EXCEPTION_POINTERS *ep)
{
    const EXCEPTION_RECORD *er = ep->ExceptionRecord;
    uintptr_t a, data = sr_base + g_snap.data_rva;
    DWORD old;
    int i, kind;
    if (!g_touch_armed || er->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || er->NumberParameters < 2)
        return EXCEPTION_CONTINUE_SEARCH;
    a = (uintptr_t)er->ExceptionInformation[1];
    kind = er->ExceptionInformation[0] == 0 ? 1 : 2;  /* 1: the access reads, 2: it writes */
    if (a >= data && a < data + g_snap.size) {
        size_t p = (a - data) / 4096;
        g_touch_data[p] |= kind;
        VirtualProtect((void *)(data + p * 4096), 4096, PAGE_READWRITE, &old);
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    for (i = 0; i < g_nregions; i++) {
        uintptr_t base = g_regions[i].base;
        if (g_regions[i].mapped && a >= base && a < base + g_regions[i].size) {
            size_t p = (a - base) / 4096;
            g_touch_heap[i][p] |= kind;
            VirtualProtect((void *)(base + p * 4096), 4096, PAGE_READWRITE, &old);
            return EXCEPTION_CONTINUE_EXECUTION;
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static void touch_init(const char *path)
{
    int i;
    g_touch_path = path;
    g_touch_lifted = getenv("HARNESS_TOUCH_LIFTED") && atoi(getenv("HARNESS_TOUCH_LIFTED")) != 0;
    g_touch_data = calloc(g_snap.size / 4096 + 1, 1);
    g_touch_heap = calloc(g_nregions ? g_nregions : 1, sizeof(uint8_t *));
    for (i = 0; i < g_nregions; i++)
        g_touch_heap[i] = calloc(g_regions[i].size / 4096 + 1, 1);
    AddVectoredExceptionHandler(1, touch_handler);
}

static void touch_arm(int on)
{
    if (on) {
        touch_protect(PAGE_NOACCESS);
        g_touch_armed = 1;
    } else {
        g_touch_armed = 0;
        touch_protect(PAGE_READWRITE);
    }
}

static void touch_write(void)
{
    FILE *f = fopen(g_touch_path, "w");
    uint32_t i, n = g_snap.size / 4096;
    int r;
    if (!f)
        return;
    for (i = 0; i < n; i++)
        if (g_touch_data[i])
            fprintf(f, "D %u %d\n", (unsigned)i, g_touch_data[i]);
    for (r = 0; r < g_nregions; r++)
        for (i = 0; i < g_regions[r].size / 4096 + 1; i++)
            if (g_touch_heap[r][i])
                fprintf(f, "H %08x %d\n", (unsigned)(g_regions[r].base + i * 4096), g_touch_heap[r][i]);
    fclose(f);
}

/* Memory behind a pointer argument: the same, word by word, with the float tolerance of the
 * verifier (a float output can differ in the last bits, see docs/lift.md "Float precision"). */
static int same_memory(const uint8_t *a, const uint8_t *b)
{
    int i;
    for (i = 0; i < BUF; i += 4) {
        float x, y;
        if (memcmp(a + i, b + i, 4) == 0)
            continue;
        memcpy(&x, a + i, 4);
        memcpy(&y, b + i, 4);
        if (!sv_same_float(x, y))
            return 0;
    }
    return 1;
}

/* Differences that no C version can remove. They do not count as a failure. */
static const char *known_difference(const char *name)
{
    static const char *const known[][2] = {
        /* sscanf("%d") finds no number: the original returns an uninitialized stack value. */
        { "getint", "returns an uninitialized local when there is no number" },
        /* The original returns a byte in AL and leaves the other bytes of EAX as they were. */
        { "stbi_get8u", "the high bytes of EAX are not set by the original" },
#ifndef CL_HARNESS
        /* The game ends with _ftol2, which returns a 32-bit value in EAX on a CPU with SSE2 and leaves EDX unset. */
        { "testtimer", "EDX is not set by the original" },
#endif
        /* x87 precision: the error grows through the computation (docs/lift.md, "Float precision"). */
        { "buildsomeshit", "x87 precision" },
        /* The client calls the vector helpers and keeps their result in an x87 register. The clean code of the
         * server has the helpers inline. The two differ in the last bit, on a miss and for values that are not
         * finite. The client follows the server code. */
        { "lineintersectplane", "client follows the server code" },
        { "lineintersectsphere", "client follows the server code" },
        { "calculatebarycentric", "client follows the server code" },
        { "rotatevector", "client follows the server code" },
        /* A degree outside 1 to 3: the client returns an uninitialized value (curve) or 0.0 (derivative).
         * The server code returns 1 - t and the bits of the degree. No caller passes such a degree. */
        { "tesselatebezier", "degree outside 1 to 3" },
        { "tesselatebezierderivative", "degree outside 1 to 3" },
        /* Tangent length near 1.5e-5, and NaN: the sum of squares rounds in another order. */
        { "calculatefriction", "client follows the server code" },
        /* The triangle tests call lineintersectplane: they differ only for NaN and infinite points.
         * With finite points all 90 test calls are the same. */
        { "lineintersecttriangle", "client follows the server code" },
        { "lineintersecttriangletwosided", "client follows the server code" },
        /* The client divides in x87 precision by a distance that it does not round to a float. The sum of
         * terms of both signs shows the rounding: 1 call in 90 differs by 1e-5 of a weight. */
        { "objecttype_calcquadweights", "client follows the server code" },
        /* The tax of a team kill takes a smaller share of the money in the client, and the client does not
         * write the team kill rate. The server never sends this result to a player, so the client follows the
         * server code (docs/client.md, "Clean server code in the client"). */
        { "playerteamkilltax", "client follows the server code" },
        /* The client runs without Steam: these functions do nothing. The ticket never goes to the server, so
         * the protocol does not change. */
        /* A new human is protected for 3 to 6 units of 3600 ticks in the server code and for 2 to 5 units in the client.
         * All other fields are the same. The client follows the server code. */
        { "createhuman", "client follows the server code" },
        /* These functions create humans: the same protection time difference as createhuman. */
        { "createscenario_world", "client follows the server code (createhuman)" },
        { "scenario_createguards", "client follows the server code (createhuman)" },
        { "scenario_createtraffic2", "client follows the server code (createhuman)" },
        { "scenario_createchase", "client follows the server code (createhuman)" },
        /* generatetrinormal of the client rounds the two edges to floats before the cross product. The server
         * code keeps some edge terms in x87 precision. A curved model gets normals that differ in the last bit,
         * and the copies of the model on the heap differ. With the client rounding all 21 calls are the same. */
        { "setupmodel", "client follows the server code (generatetrinormal)" },
        { "createtypemodel", "client follows the server code (generatetrinormal)" },
        { "createbulletmodel", "client follows the server code (generatetrinormal)" },
        { "createcashmodel", "client follows the server code (generatetrinormal)" },
        { "createheadmodel3", "client follows the server code (generatetrinormal)" },
        /* A type other than 0 gives no vehicle. The client returns an uninitialized local, the server code -1. */
        { "createvehicle", "returns an uninitialized local for a type other than 0" },
        /* The server code checks the bounds of the packet: a read past the end ends the packet at once.
         * The client reads on. The two differ only for a damaged packet. */
        { "pbitread", "client follows the server code (damaged packets)" },
        { "pbitreadnego", "client follows the server code (damaged packets)" },
        /* With no account the client prints an uninitialized average in stats.txt. The server code prints 0. */
        { "server_writelogfile", "no account: the client prints junk for the average" },
        /* In some game modes resetgame creates humans with createhuman. Then only the two low bytes of
         * Human.protect_timer differ: the client gives 3600 ticks less protection. */
        { "resetgame", "client follows the server code (createhuman)" },
        /* A text with no number: the client returns an uninitialized float, the shared code 0. */
        { "getfloat", "returns an uninitialized local when there is no number" },
        /* The ray test subtracts two close numbers, so the last bit of the dot product shows in the result. */
        { "raydistancesphere2", "cancellation of two close numbers" },
        /* The function reads the clock: two reads never give the same value. */
        { "systemtimer", "reads the clock" },
        { "createhairmodel", "client follows the server code (generatetrinormal)" },
        { "setupclient", "client follows the server code (generatetrinormal)" },
        { "createheadmodel2", "client follows the server code (generatetrinormal)" },
        { "createkeymodel", "client follows the server code (generatetrinormal)" },
        { "createheadmodel", "client follows the server code (generatetrinormal)" },
        { "steam_init", "no Steam in the client" },
        { "steam_shutdown", "no Steam in the client" },
        { "steam_update", "no Steam in the client" },
        { "steam_getname", "no Steam in the client" },
        { "steam_getid", "no Steam in the client" },
        { "steam_requestticket", "no Steam in the client" },
        { "steam_requestauthticket", "no Steam in the client" },
    };
    size_t k;
    for (k = 0; k < sizeof known / sizeof known[0]; k++)
        if (strcmp(known[k][0], name) == 0)
            return known[k][1];
    return NULL;
}

/* ------------------------------------------------------------------ main */

/* A crash outside the guarded calls: print where, with the module and its offset, so the
 * gate log shows more than an exit code 0xc0000005. */
static LONG WINAPI unhandled(EXCEPTION_POINTERS *ep)
{
    HMODULE m = NULL;
    char name[MAX_PATH] = "?";
    uintptr_t at = (uintptr_t)ep->ExceptionRecord->ExceptionAddress;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (const char *)at, &m))
        GetModuleFileNameA(m, name, sizeof name);
    fprintf(stderr, "harness crashed: exception %08lx at %s+0x%x (data address %08x)\n",
            ep->ExceptionRecord->ExceptionCode, strrchr(name, '\\') ? strrchr(name, '\\') + 1 : name,
            (unsigned)(at - (uintptr_t)m),
            ep->ExceptionRecord->NumberParameters >= 2 ? (unsigned)ep->ExceptionRecord->ExceptionInformation[1] : 0);
    fprintf(stderr, "  esi %08lx edi %08lx ecx %08lx, 024d at %08x, snapshot pages %p (%u)\n",
            ep->ContextRecord->Esi, ep->ContextRecord->Edi, ep->ContextRecord->Ecx, (unsigned)sr_base,
            (void *)g_snap.pages, g_snap.npages);
    {
        int r;
        for (r = 0; r < g_nregions; r++)
            fprintf(stderr, "  heap region %08x size %08x mapped %d shadow %p\n", g_regions[r].base, g_regions[r].size,
                    g_regions[r].mapped, (void *)g_regions[r].shadow);
    }
    /* Stack words that point into the same module: likely return addresses (build/hook/*.map). */
    if (m) {
        const uint32_t *sp = (const uint32_t *)(uintptr_t)ep->ContextRecord->Esp;
        uintptr_t lo = (uintptr_t)m, hi = lo + 0x400000;
        int k, shown = 0;
        fprintf(stderr, "  stack:");
        for (k = 0; k < 256 && shown < 12; k++) {
            if (IsBadReadPtr(sp + k, 4))
                break;
            if (sp[k] > lo && sp[k] < hi) {
                fprintf(stderr, " +0x%x", (unsigned)(sp[k] - lo));
                shown++;
            }
        }
        fprintf(stderr, "\n");
    }
    fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}

/* A separate process supplies the timeout for these ordered calls. No reference code runs. */
static int run_clean_checks(const char *path)
{
    FILE *f;
    unsigned rva, size, k, checks = 0;
    char hex[8193];
    int i, j, failed = 0;
    if (getenv("HARNESS_FORBID_READ")) {
        g_forbid_read = 1;
        set_watch(getenv("HARNESS_FORBID_READ"));
    }
    for (i = 0; i < g_ncalls; i++) {
        const Call *c = &g_calls[i];
        const LfEntry *e = NULL;
        uint32_t a[MAX_ARGS], lo, hi;
        double fp;
        for (j = 0; j < lf_table_count + HAND_COUNT; j++)
            if (table_entry(j)->rva == c->rva) {
                e = table_entry(j);
                break;
            }
        if (!e || c->n != e->dwords || !args_usable(c, e->args) || points_into_stack(c, e->args)) {
            fprintf(stderr, "security: unusable call %d\n", i);
            return 2;
        }
        build_args(c, e->args, a);
        plat_test_set_packets(c->packets, c->npackets);
        plat_test_begin(0);
        j = safe_invoke(e->lifted, a, c->n, e->ret, &lo, &hi, &fp);
        plat_test_end(0);
        printf("security call %s: %s\n", e->name, j ? "returned" : "CRASH");
        if (!j)
            return 3;
    }
    if (g_forbid_read) {
        RaiseException(0xE0574349, 0, 0, NULL);
        printf("security forbidden row accesses: %d\n", g_forbid_hits);
        failed = g_forbid_hits != 0;
    }
    f = fopen(path, "r");
    if (!f)
        return 2;
    while (fscanf(f, "%x %x %8192s", &rva, &size, hex) == 3) {
        if (!size || size > 4096 || strlen(hex) != size * 2 ||
            rva < g_snap.data_rva || rva - g_snap.data_rva >= g_snap.size ||
            size > g_snap.size - (rva - g_snap.data_rva)) {
            fclose(f);
            return 2;
        }
        for (k = 0; k < size; k++)
            if (*(uint8_t *)(sr_base + rva + k) != (uint8_t)(hexval(hex[k * 2]) * 16 + hexval(hex[k * 2 + 1]))) {
                printf("security check %x: FAIL at +%x\n", rva, k);
                failed = 1;
                break;
            }
        checks++;
    }
    if (!feof(f))
        failed = 1;
    fclose(f);
    printf("security: %d calls, %u checks, %s\n", g_ncalls, checks, failed || !checks ? "FAIL" : "PASS");
    return failed || !checks ? 3 : 0;
}

int main(int argc, char **argv)
{
    int i, j, total_ok = 0, total_diff = 0, total_known = 0, total_skip = 0, total_crash = 0, tested = 0;
    const char *filter = argc > 4 ? argv[4] : NULL;
    const char *game_dir;
    int reset_each = getenv("HARNESS_RESET") && atoi(getenv("HARNESS_RESET")) != 0;
    int retry_crash = !getenv("HARNESS_RETRY") || atoi(getenv("HARNESS_RETRY")) != 0;
    int invalid = getenv("HARNESS_INVALID") && atoi(getenv("HARNESS_INVALID")) != 0;
    SetUnhandledExceptionFilter(unhandled);
    int imports, index = 0, total_funcs = 0, ran_any = 0;
    LARGE_INTEGER t_start, t_end, freq;
    IMAGE_NT_HEADERS32 *nt;

    if (argc < 4) {
        fprintf(stderr, "usage: harness <024d.exe> <sv_snapshot.bin> <sv_args.txt> [name filter]\n");
        return 2;
    }
    setvbuf(stdout, NULL, _IONBF, 0);  /* a crash keeps all output before it */
    ui_init();
    ui_banner();
    QueryPerformanceCounter(&t_start);
    map_regions(argv[2]);
    g_mod = LoadLibraryExA(argv[1], NULL, 0);
    if (!g_mod) {
        fprintf(stderr, "cannot load %s (error %lu)\n", argv[1], GetLastError());
        return 1;
    }
    sr_base = (uintptr_t)g_mod;
    nt = (IMAGE_NT_HEADERS32 *)(sr_base + ((IMAGE_DOS_HEADER *)sr_base)->e_lfanew);
    g_image_size = nt->OptionalHeader.SizeOfImage;
    if (!load_snapshot(argv[2]) || !load_calls(argv[3])) {
        fprintf(stderr, "cannot read the snapshot or the recorded calls\n");
        return 1;
    }
    fill_variable_words();
    if (!getenv("HARNESS_CLEAN_CHECKS"))
        add_hand_calls();
    for (i = 0; i < MAX_ARGS; i++)
        g_buf[i] = VirtualAlloc(NULL, BUF, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    apply_snapshot();
    /* The game folder: HARNESS_GAME_DIR, else the folder of the recorded server (getpaths
     * stores it at RVA 0x916d4e0) when it exists on this PC, else the original server. */
    game_dir = getenv("HARNESS_GAME_DIR");
    if (!game_dir) {
        const char *recorded = (const char *)(sr_base + 0x916d4e0);
        DWORD attr = GetFileAttributesA(recorded);
        game_dir = attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) ? recorded
                                                                                       : "original/blackhouser";
    }
    set_filter(filter);
    if (!plat_test_init(game_dir, getenv("HARNESS_ENV_DIR") ? getenv("HARNESS_ENV_DIR") : "build/harness_env")) {
        fprintf(stderr, "cannot set up the test environment (game folder %s, MSVCR100.dll)\n", game_dir);
        return 1;
    }
    plat_test_patch_globals();
    imports = resolve_imports();
    x87_init();
#ifdef CL_HARNESS
    AddVectoredExceptionHandler(1, crash_log);
    if (getenv("HARNESS_IMAGE_IO")) {
        return check_image_files(getenv("HARNESS_IMAGE_IO"));
    }
#endif
    if (getenv("HARNESS_CLEAN_CHECKS"))
        return run_clean_checks(getenv("HARNESS_CLEAN_CHECKS"));
    if (invalid && (getenv("HARNESS_TIME") || getenv("HARNESS_COVER"))) {
        fprintf(stderr, "security mode cannot run timing or coverage\n");
        return 2;
    }
    g_time = getenv("HARNESS_TIME") && atoi(getenv("HARNESS_TIME")) != 0;
    set_probes(getenv("HARNESS_PROBE"));
    set_watch(getenv("HARNESS_WATCH"));
    if (getenv("HARNESS_COVER")) {
        if (!load_cover(getenv("HARNESS_COVER"))) {
            fprintf(stderr, "cannot read the blocks file %s\n", getenv("HARNESS_COVER"));
            return 1;
        }
        cover_init();
    }
    if (getenv("HARNESS_TOUCH"))
        touch_init(getenv("HARNESS_TOUCH"));
    if (!sv_verify_init()) {
        fprintf(stderr, "verifier: no .data section\n");
        return 1;
    }
#ifdef CL_HARNESS
    sv_verify_ignore(0x1332ec0, 0x5800);  /* profiler timers (RDTSC): 0x58 bytes each from 0x1332e80, time at +0x40 */
    /* frame_models: 4096 records of 100 bytes. buildframelist gives frame_addmodel a list of two
     * texture numbers, and frame_addmodel copies four. textures[2] and textures[3] (+0x14, 8 bytes)
     * get stack bytes of the caller. No code reads them. See docs/client/render.md. */
    sv_verify_ignore_field(0x19c110b8 + 0x14, 8, 100, 4096);
    /* Option.servername (+0x48, 64 bytes): the default name is OpenSubRosa Server, the original writes Sub Rosa Server. */
    sv_verify_ignore(0x90630e0 + 0x48, 64);
#else
    sv_verify_ignore(0x14043e0, 0x5800);  /* profiler timers (RDTSC), see hooks_024d.c */
    /* Option.servername (+0x48, 64 bytes): the default name is OpenSubRosa Server, the original writes Sub Rosa Server. */
    sv_verify_ignore(0x90dc340 + 0x48, 64);
#endif
    if (invalid) {
        /* The receive bytes and cursor differ when the input policy changes a packet. */
        sv_verify_ignore(SR_RVA_BSDSOCKET + 0x10064, 0x1000c);
        /* A discard can occur before or after the ingress counter advances. */
        sv_verify_ignore(SR_RVA_SERVER + 0x78, 4);
    }
    ui_info("recording", "%s (%d calls)", argv[3], g_ncalls);
    ui_info("snapshot", "%s (%u pages, %d of %d heap regions)", argv[2], g_snap.npages, g_mapped, g_nregions);
    ui_info("024d", "%p (snapshot base %08x), %d imports", (void *)g_mod, g_snap.base, imports);
    ui_info("game folder", "%s", game_dir);
    ui_info("filter", "%s", filter ? filter : "(all functions)");
    ui_info("reset", "%s", reset_each ? "snapshot before each function" : "off");
    printf("\n");
    if ((uint32_t)sr_base != g_snap.base)
        ui_warning("the 024d did not load at the snapshot base. Pointers in the snapshot are guessed. "
                   "Use the same copy from tools/re/fixed_base.py for the server and the harness.");
    for (i = 0; i < lf_table_count + HAND_COUNT; i++)
        if (filter_match(table_entry(i)->name) && table_entry(i)->side != 2)
            total_funcs++;

    for (i = 0; i < lf_table_count + HAND_COUNT; i++) {
        const LfEntry *e = table_entry(i);
        SvVerify v;
        int ok = 0, diff = 0, skip = 0, crash = 0, ncalls = 0, stack_skip = 0, retried_ok = 0;
        unsigned __int64 time_new = 0, time_orig = 0;
        int time_n = 0;
        char first[320] = "";
        if (!filter_match(e->name) || e->side == 2)
            continue;
        /* HARNESS_RESET=1: every function starts from the snapshot. Without it, the writes of
         * the original runs stay, and a later function can see a heap that the earlier calls
         * changed (humansimulation call 1223 of 20261013-195210 crashes in the original after
         * 1222 other calls). With it, a result does not depend on the other functions, so
         * gate.py --changed gives the same counts as a full gate.
         * A function with no recorded call changes nothing, so it needs no reset (a reset takes
         * about 0.5 s and the table has more than 1000 functions). */
        {
            int has_calls = 0;
            for (j = 0; j < g_ncalls; j++)
                if (g_calls[j].rva == e->rva && g_calls[j].n == e->dwords) {
                    has_calls = 1;
                    break;
                }
            if (reset_each && has_calls && ran_any) {
                apply_snapshot();
                resolve_imports();
            }
            if (has_calls)
                ran_any = 1;
        }
        index++;
        memset(&v, 0, sizeof v);
        v.name = e->name;
        v.every = 1;
        for (j = 0; j < g_ncalls; j++) {
            const Call *c = &g_calls[j];
            uint32_t a[MAX_ARGS], ne = 0, de = 0, no = 0, dorig = 0;
            char env_why[256] = "", heap_why[256] = "";
            int env_same;
            double fe = 0, fo = 0;
            int k, new_ok, orig_ok, same, fails_before, retried = 0;
            uint32_t mask;
            if (c->rva != e->rva || c->n != e->dwords)
                continue;
            if (invalid && c->nreference != c->npackets) {
                fprintf(stderr, "security: each raw datagram needs an S line\n");
                return 2;
            }
            if (!args_usable(c, e->args)) {
                skip++;
                continue;
            }
            if (points_into_stack(c, e->args)) {
                skip++;
                stack_skip++;
                continue;
            }
            mask = e->ret_size == 1 ? 0xffu : e->ret_size == 2 ? 0xffffu : 0xffffffffu;
            ncalls++;
            if (g_time) {
                unsigned __int64 t0, t1;
                int side, run_ok;
                /* A tracked pair of runs warms up the code and the cache of each side and finds
                 * the pages that the two versions write. Each timed run then starts from the
                 * state before the call, so a function that changes the game (a purchase, a new
                 * bond) takes the same path in both versions. */
                build_args(c, e->args, a);
                plat_test_set_packets(c->packets, c->npackets);
                sv_track_begin_new(&v);
                plat_test_begin(0);
                run_ok = safe_invoke(e->lifted, a, c->n, e->ret, &ne, &de, &fe);
                plat_test_end(0);
                sv_track_switch_to_original();
                build_args(c, e->args, a);
                plat_test_set_packets(c->packets, c->npackets);
                plat_test_begin(1);
                run_ok = safe_invoke((void *)(sr_base + e->rva), a, c->n, e->ret, &no, &dorig, &fo) && run_ok;
                plat_test_end(1);
                sv_time_capture();
                /* Each side runs 4 times from the same state. The first run fills the cache with
                 * the data of this side, and the fastest of the other 3 counts: an interrupt or
                 * a page fault then changes one run, not the result. */
                for (side = 0; side < 2 && run_ok; side++) {
                    int orig = (side + j) & 1, rep;
                    unsigned __int64 best = ~0ull;
                    for (rep = 0; rep < 4 && run_ok; rep++) {
                        sv_time_restore();
                        build_args(c, e->args, a);
                        plat_test_set_packets(c->packets, c->npackets);
                        plat_test_begin(orig);
                        t0 = __rdtsc();
                        run_ok = safe_invoke(orig ? (void *)(sr_base + e->rva) : e->lifted, a, c->n, e->ret,
                                             orig ? &no : &ne, orig ? &dorig : &de, orig ? &fo : &fe);
                        t1 = __rdtsc();
                        plat_test_end(orig);
                        if (rep > 0 && t1 - t0 < best)
                            best = t1 - t0;
                    }
                    if (orig)
                        time_orig += best;
                    else
                        time_new += best;
                }
                sv_time_restore();
                if (run_ok) {
                    time_n++;
                } else {
                    apply_snapshot();
                    resolve_imports();
                }
                continue;
            }
            if (g_touch_path) {  /* touch mode: one version only, no comparison */
                int run_ok, side = g_touch_lifted ? 0 : 1;
                build_args(c, e->args, a);
                plat_test_set_packets(c->packets, c->npackets);
                plat_test_begin(side);
                touch_arm(1);
                run_ok = safe_invoke(g_touch_lifted ? e->lifted : (void *)(sr_base + e->rva), a, c->n, e->ret, &no,
                                     &dorig, &fo);
                touch_arm(0);
                plat_test_end(side);
                if (!run_ok) {
                    apply_snapshot();
                    resolve_imports();
                }
                continue;
            }
            if (g_cover) {  /* coverage mode: the original only, no comparison */
                CoverFunc *cf = cover_find(e->rva);
                uint32_t h = 2166136261u;
                int hits = 0, run_ok;
                build_args(c, e->args, a);
                plat_test_set_packets(c->packets, c->npackets);
                plat_test_begin(1);
                if (cf)
                    cover_arm(cf, 1);
                run_ok = safe_invoke((void *)(sr_base + e->rva), a, c->n, e->ret, &no, &dorig, &fo);
                if (cf) {
                    for (k = 0; k < cf->n; k++)
                        if (g_cover_hit[k]) {
                            h = (h ^ (uint32_t)k) * 16777619u;
                            hits++;
                        }
                    cover_arm(cf, 0);
                }
                plat_test_end(1);
                if (!run_ok) {
                    apply_snapshot();
                    resolve_imports();
                }
                printf("cover %d %x %08x %d%s\n", j, e->rva, h, hits, run_ok ? "" : " crashed");
                continue;
            }
        again:
            build_args(c, e->args, a);
            fails_before = v.fails;
            v.broken = 0;
            sv_track_begin_new(&v);
            if (g_nprobe)
                printf(" call %d: lifted\n", j);
            plat_test_set_packets(c->packets, c->npackets);
            plat_test_begin(0);
            heap_reset_watch();
            new_ok = safe_invoke(e->lifted, a, c->n, e->ret, &ne, &de, &fe);
            plat_test_end(0);
            heap_after_lifted();
            sv_track_switch_to_original();
            for (k = 0; k < c->n; k++)
                if (c->kind[k] == 'P')
                    memcpy(g_after_new[k], g_buf[k], BUF);
            build_args(c, e->args, a);
            if (g_nprobe)
                printf(" call %d: original\n", j);
            if (invalid)
                plat_test_set_packets(c->reference, c->nreference);
            plat_test_begin(1);
            orig_ok = safe_invoke((void *)(sr_base + e->rva), a, c->n, e->ret, &no, &dorig, &fo);
            plat_test_end(1);
            env_same = plat_test_same(env_why, sizeof env_why);
            if (!heap_after_original(heap_why, sizeof heap_why) && env_same) {
                env_same = 0;
                memcpy(env_why, heap_why, sizeof env_why);
            }
            same = e->ret == LF_RET_VOID || (e->ret == LF_RET_INT && ((ne ^ no) & mask) == 0) ||
                   (e->ret == LF_RET_INT64 && ne == no && de == dorig) ||
                   (e->ret == LF_RET_FLOAT && sv_same_float(fe, fo));
            for (k = 0; k < c->n; k++)
                if (c->kind[k] == 'P' && e->args[k] == 'p' && !same_memory(g_after_new[k], g_buf[k])) {
                    int b = 0;
                    while (g_after_new[k][b] == g_buf[k][b])
                        b++;
                    same = 0;
                    if (getenv("HARNESS_DEBUG")) {
                        float fn, fo2;
                        memcpy(&fn, g_after_new[k] + (b & ~3), 4);
                        memcpy(&fo2, g_buf[k] + (b & ~3), 4);
                        printf("  call %d arg %d: memory differs at %+d: new %02x original %02x (as float %.9g / %.9g)\n",
                               j, k, b - BUF / 2, g_after_new[k][b], g_buf[k][b], fn, fo2);
                    }
                }
            if (!env_same && getenv("HARNESS_DEBUG"))
                printf("  call %d: %s\n", j, env_why);
            if (getenv("HARNESS_DEBUG") && atoi(getenv("HARNESS_DEBUG")) >= 2)
                plat_test_dump();
            sv_verify_end(&v, same && env_same && new_ok, NULL);
            /* The original crashed, or the two runs differ: often the heap that the earlier
             * calls changed (the writes of the original runs stay), not the call itself. Put
             * the snapshot back and run this call once more (HARNESS_RETRY=0 turns it off).
             * A real difference of the lifted code shows again from the snapshot. The cost
             * is only paid on a crash or a difference; gate.py --reset does the same for every
             * function (building_buildfloorplan of murilo-20261015-221033-normal, call 260). */
            if ((!orig_ok || (new_ok && (v.fails != fails_before || !same || !env_same))) && !retried &&
                retry_crash) {
                apply_snapshot();
                resolve_imports();
                retried = 1;
                goto again;
            }
            if (!orig_ok) {
                if (invalid) {
                    crash++;
                    if (!first[0])
                        snprintf(first, sizeof first, "call %d: reference crashed: %s", j, g_crash);
                    apply_snapshot();
                    resolve_imports();
                    continue;
                }
                skip++;
                if (!first[0])
                    snprintf(first, sizeof first, "call %d: original crashed: %s", j, g_crash);
                apply_snapshot();  /* the original crashed: its partial writes stay */
                resolve_imports();
            } else if (!new_ok) {
                crash++;
                if (!first[0])
                    snprintf(first, sizeof first, "call %d: the lifted version crashed: %s", j, g_crash);
            } else if (v.fails != fails_before || !same || !env_same) {
                diff++;
                if (!first[0] && !env_same)
                    snprintf(first, sizeof first, "call %d: %s", j, env_why);
                else if (!first[0])
                    snprintf(first, sizeof first, "call %d: return %08x/%08x (float %g/%g)%s", j, ne, no, fe, fo,
                             same ? "" : ", return or pointer memory differs");
            } else {
                ok++;
                if (retried)
                    retried_ok++;
            }
        }
        /* A value argument that points into the stack is often a pointer that Ghidra typed
         * as an int: analysis/024d/params.csv gives it a pointer type. Without this note, a
         * function whose calls are all skipped left no line (loadblock, 2026-10-15). */
        if (retried_ok && !first[0])
            snprintf(first, sizeof first, "%d call(s) same when run again from the snapshot",
                     retried_ok);
        if (stack_skip && !first[0])
            snprintf(first, sizeof first, "%d skipped: value points into the stack (check params.csv)", stack_skip);
        if (g_time) {
            if (time_n)
                printf("time %s %d %I64u %I64u\n", e->name, time_n, time_new, time_orig);
            continue;
        }
        if (!ncalls) {
            if (skip) {
                total_skip += skip;
                ui_function(index, total_funcs, e->name, 0, 0, 0, skip, 0,
                            first[0] ? first : "all calls skipped: old record without a value");
            }
            continue;
        }
        tested++;
        total_ok += ok;
        if (diff && known_difference(e->name)) {
            total_known += diff;
            snprintf(first, sizeof first, "known: %s", known_difference(e->name));
        } else {
            total_diff += diff;
        }
        total_skip += skip;
        total_crash += crash;
        ui_function(index, total_funcs, e->name, ok, diff, crash, skip, diff && known_difference(e->name), first);
    }
    if (g_touch_path)
        touch_write();
    QueryPerformanceCounter(&t_end);
    QueryPerformanceFrequency(&freq);
    ui_summary(tested, total_ok, total_diff, total_known, total_crash, total_skip,
               (double)(t_end.QuadPart - t_start.QuadPart) / (double)freq.QuadPart);
    return total_diff || total_crash ? 3 : 0;
}

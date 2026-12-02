/* The file name lists of the game.
 *
 * The game keeps 8 lists in one global. A list holds up to 1024 names of 64 bytes, and the
 * name bytes follow the count. listfiles fills a list from a folder search, and
 * removeflieextentions cuts the names at the dot.
 */
#include "files.h"

#include <io.h>
#include <stdlib.h>
#include <string.h>

#include "sr_os.h"
#include "sr_runtime.h"

#define NAME_SIZE 64
#define MAX_NAMES 1024

#define g_filelist sr_data_filelist

/* Say if a name is safe to put in a file path of the data folder. The name has letters, digits,
 * underscore, minus, dot and space. It does not start or end with a dot or a space, has no two
 * dots, and is not the name of a Windows device (CON, NUL, COM1 and so on, with any extension). */
int sr_name_ok(const char *name)
{
    static const char *const devices[] = {"con", "prn", "aux", "nul"};
    size_t length, base, i, k;

    if (name == NULL)
        return 0;
    length = strnlen(name, NAME_SIZE);
    if (length == 0 || length >= NAME_SIZE)
        return 0;
    for (i = 0; i < length; i++) {
        unsigned char c = (unsigned char)name[i];
        int plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');

        if (!plain && c != '_' && c != '-' && c != '.' && c != ' ')
            return 0;
    }
    if (name[0] == '.' || name[0] == ' ' || name[length - 1] == '.' || name[length - 1] == ' ' ||
        strstr(name, "..") != NULL)
        return 0;
    for (base = 0; base < length && name[base] != '.'; base++)
        ;
    while (base > 0 && name[base - 1] == ' ')
        base--;
    for (k = 0; k < sizeof devices / sizeof devices[0]; k++)
        if (base == 3 && _strnicmp(name, devices[k], 3) == 0)
            return 0;
    if (base == 4 && (_strnicmp(name, "com", 3) == 0 || _strnicmp(name, "lpt", 3) == 0) &&
        name[3] >= '1' && name[3] <= '9')
        return 0;
    return 1;
}

int __cdecl comparestrings(const void *a, const void *b)
{
    const unsigned char *p = a, *q = b;
    for (;;) {
        if (*p != *q)
            return *p < *q ? -1 : 1;
        if (*p == 0)
            return 0;
        p++;
        q++;
    }
}

/* Reserves one name slot for the end marker. Each name has a final 0. */
void listfiles(const char *pattern, int list, int dirs)
{
    FileListSlot *l = &g_filelist.list[list];
    struct _finddata64i32_t fd;
    intptr_t handle, found;
    size_t length;

    handle = os_findfirst64i32(pattern, &fd);
    l->count = 0;
    found = handle;
    for (;;) {
        if (found == -1 || l->count >= MAX_NAMES - 1)
            break;
        if (!dirs) {
            if (!(fd.attrib & _A_SUBDIR)) {
                length = strnlen(fd.name, NAME_SIZE - 1);
                strncpy(l->name[l->count], fd.name, length);
                l->name[l->count][length] = 0;
                l->count++;
            }
        } else if ((fd.attrib & _A_SUBDIR) && fd.name[0] != '.') {
            length = strnlen(fd.name, NAME_SIZE - 1);
            strncpy(l->name[l->count], fd.name, length);
            l->name[l->count][length] = 0;
            l->count++;
        }
        found = os_findnext64i32(handle, &fd);
    }
    ((char *)l->name)[l->count * NAME_SIZE] = 0;
    os_findclose(handle);
    qsort(l->name, l->count, NAME_SIZE, comparestrings);
}

/* Compare a file name with a pattern. Either string ending completes the match. */
int checkfilespec(const char *pattern, const char *name)
{
    int p = 0, n = 0;
    while (pattern[p] && name[n]) {
        if (pattern[p] != name[n] && pattern[p] != '*')
            return 0;
        if (pattern[p] == name[n])
            ++p;
        else if (pattern[p + 1] == name[n])
            p += 2;
        ++n;
    }
    return 1;
}

/* A name with no dot and no 0 in 64 bytes loses the first byte of the next name. */
void removeflieextentions(int list)
{
    FileListSlot *l = &g_filelist.list[list];
    char *base = (char *)l->name;
    int i, j;

    for (i = 0; i < l->count; i++) {
        char *s = base + i * NAME_SIZE;
        for (j = 0; j < NAME_SIZE && s[j] != 0 && s[j] != '.'; j++)
            ;
        s[j] = 0;
    }
}

/* The file name lists of the game. See files.c. */
#ifndef SR_FILES_H
#define SR_FILES_H

/* Fills list number "list" with the files (dirs = 0) or the folders (dirs = 1) that match the
 * pattern, sorted by name. */
void listfiles(const char *pattern, int list, int dirs);

/* Say if a name is safe in a file path of the data folder (letters, digits, underscore, minus,
 * dot and space; no device names). */
int sr_name_ok(const char *name);

/* Cuts each name of the list at its first dot. */
void removeflieextentions(int list);

/* The qsort order of two names: unsigned byte compare, -1, 0 or 1. */
int __cdecl comparestrings(const void *a, const void *b);
int checkfilespec(const char *pattern, const char *name);

#endif /* SR_FILES_H */

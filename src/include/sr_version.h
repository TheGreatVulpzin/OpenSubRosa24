/* The version text that the game shows (main menu and window title of the client, log of the server).
 * The build sets it with -DSR_VERSION_TEXT="..." (CMakeLists.txt): the release tag of the workflow,
 * or the output of git describe for a local build. */
#ifndef SR_VERSION_H
#define SR_VERSION_H

#ifndef SR_VERSION_TEXT
#define SR_VERSION_TEXT "dev"
#endif

#endif

# The fan patch of the group client

The copy of the client in `original/client` (the group copy) differs from the official 0.24b in a few files.
`subrosa.exe` is the same file as the official one (same SHA-256). The changes are in the files around it:

| File | Difference |
| --- | --- |
| `wsock32.dll` | A fan DLL. The game loads it in place of the system `wsock32.dll`. It forwards the network calls and patches the game in memory. Built on 2023-03-14. |
| `texture/cash_*.png` (7 files), `data/texture/gunshopsign1.png` | Other images. The cash notes are real money. |
| `SDL2.dll` | Another build of SDL2. |
| `config.txt`, `data/gunshopsign1.png`, `sound/submachinegun01.sfk` | Settings of the group and two files that no code reads. |

The release data (`client-data-0.24`) comes from the official 0.24b folder, so none of these changes is in the release.

## What the DLL does

It has no clipboard, keyboard or SDL call. It adds no Ctrl+C, Ctrl+V or "/" key (the native client has its own code for those, `src/client/input/README.md`).
It patches code of the game with inline jumps (one `jmp` over the first bytes of a place, and a stub in the DLL that does the new work and jumps back).
Read with Ghidra (a temporary project, not the project of the repository). RVAs are the ones of `subrosa.exe`.

| Place in the game | What the patch does | Read |
| --- | --- | --- |
| `createlevel` +0xc9b (RVA 0x9c3db) | For the building named `conveniencestore1` (compared with the string function at 0x10c784, building table at 0xf30f96c, 0x54 bytes each) it sets the type byte of the object to 13. | Read, not tested in the game. |
| a texture function (slot 0x1ba) | When the game asks for slot 0x1ba it first loads `texture/cash_thousand.png` (1024 by 1024, linear filter) into that slot. | Read. |
| `setupperspectiveviewport` +0xa (RVA 0x10632a) | Starts the function with the quotient of two floats of the view data (0x19c07ccc divided by 0x19c07cc8) in the x87 stack. | Read. The use of the quotient is not followed. |
| `rendersprites` +0x18a (RVA 0xe3c9a) | When the sprite counter at 0x75a5188 is 0x100 it sets five fields of the sprite data to zero. | Read. Looks like a fix for a full sprite list. |
| `render_raycast2` +0xb7 (RVA 0xda057) | Loads the constant -0.3 in place of a constant of the code. | Read. Which constant is not checked. |

Not checked: other patch places outside the part of the DLL that was read (addresses 0x10002b80 to 0x10003370 and the function at 0x10003370).
The patches of the cash note and of the convenience store are content changes and stay out of OpenSubRosa.
The other three look like fixes. A port needs a test of each one in the game before it goes into `src/client/`.

# Changes of behavior

This repository keeps the behavior of the vanilla game. This page lists each change that alters a result. A change that does not alter a result is not listed.

| Date | Where | What changed | Why |
| --- | --- | --- | --- |
| 2026-11-25 | `src/client/input/debug.c` | The debug keys P, O and I now set `game.paused`, `game.step_once` and `game.slow_tick`. They wrote other fields before. | The old code wrote the wrong fields, so the keys did nothing. They work only with the debug flag and a host. |
| 2026-12-22 | `src/client/menu/front.c` | The native client has a Multithreading button in place of Set CPU affinity, and never binds the game to one CPU. The options also have three shadow buttons. | One CPU for the whole game is slow on a PC that runs other programs. The physics keeps its result (`docs/client/performance.md`). |
| 2026-12-22 | `src/client/menu/front.c`, `src/client/input/bindings.c` | The options of the native client have the name of the player, the field of view and the keys. | A player had to edit `config.txt` to change the name, and had no way to change the angle of the view or the keys. The start values are those of the vanilla game. |

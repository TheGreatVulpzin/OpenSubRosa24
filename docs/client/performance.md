# Speed of the client

## How to measure

Run the client with a sampler. It stops the main thread each 10 ms and prints where the thread is.

```powershell
$env:SR_SAMPLE = "1"; $env:SR_SAMPLE_MS = "10"; $env:SR_NATIVE_SAMPLE = "1"; $env:SR_SMOKE_HIDDEN = "1"
python -I instrumentation/client/smoke.py build/hook/opensubrosa_client_native_smoke.exe play --output C:\svnt\prof
python -I tools/re/profile_samples.py build/hook/opensubrosa_client_native_smoke.map C:\svnt\prof\opensubrosa_client_native_smoke\play\run.log 25
```

The tool lists the functions where the thread was (self time) and the functions on the stack (inclusive time). A sample outside the executable is a system library or the graphics driver. A function that is `static` has no name in the map: its time shows under the closest public function before it.

The `play` scenario loads the city, starts a round and fires. About 4 seconds of it is the creation of the level.

## What the profile shows

Profile of the `play` scenario (3800 samples of 10 ms):

| Where | Share |
| --- | ---: |
| Outside the executable (driver, system) | 22% |
| `area_blocksector` (level creation) | 9% |
| `bondsimulation2` (bonds of the physics) | 6% |
| `mark_block` | 4% |
| `bond_partpart` | 3% |
| `serpnoise2d` | 2% |

The creation of the level (`resetgame`, `createlevel`) takes about 11% of the run, 4 seconds at the start.

## What changed

- The client has its own `rand`. The Microsoft C runtime reads the data of the thread in each call to `rand`. The level calls it millions of times. `os_rand` and `os_srand` in `src/platform/os_calls.c` use the same generator (`state * 214013 + 2531011`, bits 16 to 30, start seed 1). A test of 400000 numbers with four seeds found no difference from the runtime. The creation of the level is about 7% faster. The server keeps the runtime `rand`, because the test environment shares its sequence with the original code.

## Threads and caches

The work of a frame is split in these parts. Each one gives the same physics, bit for bit.

- **Lists of the solver.** `bondsimulation2` (`src/game/bonds.c`) fills lists of the items, objects and humans in use, and one list of bonds for each pass. The 32 passes then read no empty slot. The server uses the same code.
- **Solver threads.** `src/client/setup/bond_islands.c` joins the bonds that share a body into islands and shares the islands among threads. Each body belongs to one thread for a whole tick, and each thread keeps the bond order, so each sum has its terms in the same order. A tick with little work stays on one thread.
- **Tick thread.** The ticks run on their own thread while the main thread draws (`src/client/setup/tick_thread.c`). A tick calls no SDL and no OpenGL function. The main thread polls the input once for each frame (`src/client/input/input_frame.c`).
- **Copy of the world.** The draw reads a copy of the humans, items, objects, players, bullets and menu items (`src/client/render/world_view.c`). Two locks guard the sectors and the effects (`src/client/setup/world_lock.c`).
- **Shadow caches.** The shadow volumes of the buildings and of the interiors stay in memory until the light moves or a sector changes (`sector_shadow.c`, `sectors.c`).
- **Rays.** `raycast.c` keeps a table of the blocks that a ray of the same frame already marked.
- **Priority.** The process runs at the priority "above normal", and the native client never binds the game to one CPU.

The options menu has these buttons:

| Button | Key of `config.txt` | Effect |
| --- | --- | --- |
| Multithreading | `multithreading=` | 1 turns on the tick thread, the copy of the world and the solver threads. A change counts at the next start. |
| Model Shadows | `shadowmodels=` | The shadows of people and vehicles. |
| Building Shadows | `shadowbuildings=` | The shadows of the outside of the buildings and the streets. |
| Interior Shadows | `shadowinteriors=` | The shadows of the rooms. |

The key `solverthreads=` has no button. The start value -1 lets the client choose the number of threads, and 0 keeps the solver on one thread.

These variables of the environment are for tests:

| Variable | Effect |
| --- | --- |
| `SR_FRAME_LOG=1` | Writes the times of each frame (`src/client/setup/frame_log.h`). `SR_FRAME_LOG_FILE` names the file. |
| `SR_PHYS_HASH=1` | Adds a hash of the physical state to each line of the log. |
| `SR_AB_SKIP`, `SR_AB_ALT` | Skip a part of the draw, always or in turn (`src/client/setup/ab_switch.h`). |
| `SR_TICK_THREAD=0`, `SR_TICK_ASYNC=0`, `SR_DRAW_SNAPSHOT=0` | Turn off one part of the threads. |
| `SR_SOLVER_THREADS` | The number of solver threads. |
| `SR_RAY_CACHE=0` | Turns off the table of the rays. The value 2 compares the two ways. |
| `SR_PRIORITY=normal` | Keeps the normal priority. |

## What is left

- The functions of the table above are shared with the server. A change there must give the same float result bit for bit. The server gate needs its recordings (`build/recordings`) for that.
- A frustum test that calls `projectvector` in the loop of its corners is in `src/client/render/frustum.c`. It gives the same result each time in a frame and is a candidate to compute once.
- A 64 bit build is not planned. It changes the layout of the records.

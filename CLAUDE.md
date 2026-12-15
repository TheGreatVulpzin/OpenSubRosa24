# CLAUDE.md

RE/decompilation project for Sub Rosa (2015).

**Language:** everything in repo in English (code, comments, docs, commit messages). Chat with user in Portuguese (BR). Old commits stay Portuguese.

**Comments:** ASD-STE100 style (short sentences, active voice, simple words). No emojis. No dashes as punctuation (use period or colon). Keep short: say why, not what code already shows.

## Rules

- Verification tools live in `instrumentation/`: `hook/`, `tests/`, `platform/plat_test.*`, `standalone/record_shim.c`, `lift/`, `ghidra/`, and `recording/`.
- The normal server uses direct C calls and separate typed objects in `src/server/storage.c`.
  Do not add address dispatch, image storage or an instrumentation include path to that target.
  The data is plain source, one file for each system: `src/server/data/*.c` with `src/include/sr_storage.h`,
  and `src/client/data/*.c` with `src/include/sr_client_storage.h` (plus `src/client/image/texts.c` and
  `src/client/native/gl_slots.h`). Edit them like any other file. `tools/re/gen_storage.py` and
  `tools/re/gen_client_native.py` write only the test adapters and the lists under `instrumentation/`.
  `bash tools/native_test.sh --guard` makes the guard data from the plain files (`instrumentation/client/gen_guards.py`).
  After a change to the client data run `python -I tools/re/gen_client_native.py` and `tools\test_client_storage.bat`:
  they compare each size and start value with the original executable. A rename needs the same rename in the CSV files of `analysis/`.
  The type headers (`sr_types.h` and its siblings) are plain source too: edit them directly.
  `python -I tools/re/check_types.py` compares them with the frozen header and with `tools/re/record_tables.py`.
  `tools/re/gen_address_headers.py` writes only the two address headers of the verification targets.
  The recording target alone uses `instrumentation/standalone/image_024d.*`.
- Only the separate `subvulpes-server-record` target uses the recorder in `instrumentation/`. The normal server has no include path to that folder.
- The lifter generates `src/lifted/lifted_table.c` and the hook tables in `instrumentation/hook/`. Never edit these outputs by hand.
- The root `CMakeLists.txt` has only the server and the native client. Every verification target is in `instrumentation/targets.cmake`, included when `SV_BUILD_INSTRUMENTATION` is ON. Add a new verification target there.
- `tools/build_hook.bat` still builds all targets into `build/hook/`. `tools/lift/pipeline.sh` forwards to `instrumentation/lift/pipeline.sh`.

- Never version the original executables (`subrosa*.exe`, `subrosadedicated*.exe`, the ELF and Mach-O binaries). The folder `original/` stays out of git except `README.md` and `MANIFEST.sha256`: it holds those executables.
- Game data (maps, models, textures, sounds, data files) may be versioned, in this repository too, because the server and the client will be published with it. Copy it out of `original/` into its own folder (for example `data/`) and record where each file came from. The data never carries player names, IP addresses or `config.txt`.
- C tables generated from 024d `.rdata` and initial `.data` (strings, constants, default values) may be versioned in `src/` (Phase 5.1). User checked them.
- `original/` read-only. Tools read from it, write to `analysis/`, `build/` or scratchpad.
- Run Python with `-I` when reading files from `original/` or `third_party/`.
- Servers' `config.txt` has passwords. Never copy content into docs or commits.
- Recordings (`build/recordings/`) hold player names, IP addresses and `config.txt`. Never commit them or copy into docs.
  Only the short copies of `data/gate/` go into git (`docs/gate_data.md`): `instrumentation/recording/trim_snapshot.py` makes them. Search each new copy for names, PC name and addresses before a commit.
- **Files that cannot be made again.** `original/`, `build/recordings/` and `ghidra-project/` are not in git and no tool makes them again. `original/` has the game files (the sources are in `original/README.md`). `build/recordings/` and `ghidra-project/` are junctions to `E:\subvulpes`. Keep a copy of each outside the repository folder.
- **Delete with care (2026-11-25 loss).** Removing the worktrees with `git worktree remove --force` deleted their `original/` (a real copy). A `rm -rf` of a temporary folder emptied `E:\subvulpes\recordings` (11 recordings, 2.9 GB), most likely through a junction. Before you delete a folder: list its junctions (`dir /AL`) and its ignored files (`git status --ignored`). Delete a junction with `rmdir`, never with `rm -rf`. Use one folder for the repository, and do not create a worktree without a copy of `original/` in the base folder.
- **Ghidra not in daily loop of server.** Rule is for server (Phase 6). Phase 7 (client) uses full method again: Ghidra, lifter, names. Phase 6 rewrites each function by hand into clean C. Lifted C = fallback and reference for rewrite. New name goes into `src/include/sr_types.h` and `analysis/structs/names.csv`, then `check_types.py`, in seconds. Lifted C has own frozen header (`src/lifted/sr_types_lifted.h`, through `lift_support.h`), so new name never breaks it. `check_types.py` stops when a record has another size in the two headers. Do not run ApplyTypes for server: new export would give lifted C new names (then copy `sr_types.h` into frozen header again). Use Ghidra only for new facts (unknown function, call target, data layout).
- **Client lifted C is frozen.** `src/lifted/client/lifted_client.c` and `lifted_table.c` are versioned outputs. Names and types for the client rewrite (Phase 7.6) go into `src/include/sr_types.h` and `analysis/structs/names.csv`, never through a new Ghidra export. Run `instrumentation/client/pipeline.sh --export` only for a new fact (unknown function, call target, data layout, variable-argument call). After it, `git diff src/lifted/client/` must show only that fact. `python -I instrumentation/client/check_variadic.py` finds printf-like calls with too few arguments.
- **Client rewrite (7.6).** Workflow, files and tests of a group: `docs/client_rewrite.md`. A function is adopted (`analysis/client_win/adopted*.txt`) only when the gate or a synthetic test shows the same result as the original client. Clean client code lives in `src/client/`.
- **Never fix lifted C with text rules.** Never add regex rule to `instrumentation/lift/lift.py`. Lifted C of a function wrong: rewrite it by hand, or find what Ghidra does not know and fix with Ghidra script. Only text exception: `LIFT_PATCHES` in `lift.py`, one explicit fix for one decompiler bug in one function.
- Hand-written function must give 0 harness differences and not be slower than original. Measure with profiler (`subvulpes.ini profile=1`). `src/server/main_loop.c` = example of code that works but is not well optimized.
- **Gate cost.** Gate runs short call files (`sv_args.min.txt`, few calls per code path, made by `instrumentation/lift/min_calls.py`). While rewriting a function: run `tools\build_hook.bat` and `gate.py --all-calls --funcs <name>` (2 to 4 min), plus synthetic tests (`instrumentation/lift/synth_bonds.py`, `synth_humans.py`) for paths no recording reaches. After rewrite moves a function out of lifted C, run `pipeline.sh` (lift, build, `gate.py --changed --quick`): reads export in `build/lift`, no Ghidra start. Before push, run full gate (`pipeline.sh --full` or `gate.py`, about 3 min). Run `gate.py --all-calls` (every recorded call, 30 to 40 min) only now and then, e.g. weekly. After new recording, run `min_calls.py`, then `trim_snapshot.py` (short copy for git, `docs/gate_data.md`), `check_gate_data.py` and `gate.py --update`. Never run two builds of `build/hook` at the same time (one fails with "Permission denied" and leaves the old executable). Before you trust a gate result, check that the harness executable is newer than your source change.
- **Wait in background.** Run every command over 1 min with `run_in_background`, then stop. System sends notification at end. No `sleep` loops, `until` loops or repeated log reads. No monitor only to watch another task.
- **Synthetic item tests.** `instrumentation/lift/synth_items.py --run <recording dir> <work dir>` builds 76 situations (guns, phones, bandages, doors, loose items, hands, bullets), runs harness on each. Case snapshot about 120 MB, so `--run` deletes it after run. Never generate all cases without `--run`: disk fills. `--no-cover` skips cover run. All cases must stay "same".
- Every lifter change must keep harness results: no "calls same" count may drop on any recording (see `docs/lift.md`).
- Knowledge that must stay goes into repo (`analysis/*.csv`, `src/include/sr_types.h`, scripts), never only Ghidra project. Ghidra project not versioned.

## Rewrite workflow (Phase 6)

One group of `docs/plano.md` ("The groups of the rewrite") per session. Split large group (4, 8) into steps of about 15 KB.

Two session kinds do a group. Opus session writes group plan to `build/plans/group<N>.md`, writes no code. Several plan sessions may run at once (2 or 3, usage limit). Sonnet session then does steps 2 to 6 from plan file. Fact missing from plan (bug in clean helper, shared helper, name): write it into plan file. Before adding a name, look for that offset in `names.csv`: another group may already name it.

1. Plan: per function, read lifted C (`git show HEAD:src/lifted/lifted_024d.c`, marker `/* --- 0x<rva> */`). Write down offsets, rounding points, NaN compare forms, dead code, locals the code reuses.
2. Names: add each field the clean code uses to `src/include/sr_types.h` and `analysis/structs/names.csv`, then run `check_types.py`.
3. Write clean C in `src/game`, `src/common` or `src/net`. Remove the `lf_XXXXX` alias of the function from its callers.
   - **Comments describe code only.** Say what code does and why, short STE sentences. Never write about process: no "the original", "as the original", "the 024d", "lifted C", "not rewritten yet", "by hand", no phase, no harness history. Describe behavior itself. Example: write "the list has no size limit", not "the list has no size limit in the original". Call to function of another file gets comment "Game functions of other files.".
   - Code keeps quirk on purpose (local keeps old value, index past array): say quirk in plain words: what happens, for which input. Put reason it must stay (bit-exact result) in `docs/game/`, not in code.
   - Before each commit: `grep -n -i "original\|lifted\|rewritten\|024d" <the files you wrote>` must find nothing. Reviewer (step 5) checks too.
4. Run `bash instrumentation/lift/step.sh [--rec <recording dir>] [--synth <name>,...] <function>,...` in background. Runs `pipeline.sh`, `gate.py --all-calls --funcs` and synthetic tests, prints summary of few lines (logs in `build/step/`). Open log only when summary shows failure.
5. Get review from another model before each commit. Then run full gate (`gate.py`) before asking for push.
6. End of group: write or update doc of its system in `docs/game/` (how system works, records, functions). Mark group done in `docs/plano.md`.

End of a step (checklist). Do every item before reporting "done". Show proof of each item in report:

1. Run `bash instrumentation/lift/pipeline.sh`. Search its log for `error C` and `build failed`.
2. Run `git status`. Commit generated outputs when their content changes. Empty lifted bodies and unchanged tables need no artificial changes.
3. Run `bash instrumentation/lift/step.sh <functions>`. Summary must name each function of the step. Missing function = not tested.
4. Run `python -I instrumentation/lift/bench.py --funcs <functions of the step, plus the rewritten functions they call>`. Report the ratio and the calls of each. Above 1.05 with fewer than 20 calls = probably noise: run again with `--all-calls` (3 runs) before you change code. Above 1.05 with many calls in all runs = slower: fix it.
5. Run comment grep of step 3 on files you wrote.
6. Docs and `names.csv` must agree. Field meaning changed: `grep` its name in `docs/`, fix each hit.
7. Get review of step 5. Step with float math needs Opus.
8. After commit, `git status` must be clean. No push.

For storage or build changes, also run `python -I instrumentation/lift/verify_storage.py`.
Build the normal target with `SV_BUILD_INSTRUMENTATION=OFF` to check its dependencies.
Keep the full gate and the relevant synthetic suites. Do not change their references to accept a regression.

Session rules (plan and execution sessions):

- Tokens: use caveman skill at ultra level for own messages. Final report to user in Portuguese (BR). Use `cavecrew-investigator` for searches. Do not read whole file when plan gives offset or line.
- Execution session reads only two parts of its plan: Names section and section of current step. Opens lifted C only at points plan marks risky.
- Model per work kind: Haiku (subagent or session) for mechanical work: names batch, `check_types.py`, `step.sh`, commits, push, docs from finished plan. Sonnet for transcription. Opus for plans and float debug.
- One plan step per commit.
- Before new name, read `names.csv` and shared notes other plan sessions left for this group.
- Measure speed (`instrumentation/lift/bench.py`) of each function that runs every tick. Clean code must not be slower.
- Review: Opus subagent for steps with float math, `cavecrew-reviewer` for other steps. Skip review of step with no float math (getters, tables, copies, names) when all-calls gate and synthetic tests of that step pass.
- Stop rule: gate shows float difference in last bits and two tries do not fix it: stop. Report function, bytes, checks done. User then moves debug to Opus.
- Ask before each push.

Traps:

- `pipeline.sh` exits 0 when build fails. Search its log for `error C` and `build failed`.
- In Git Bash, run build with `cmd //c "tools\\build_hook.bat"`. `cmd /c` does not run it.
- Lifted-style files in `src/game` (`objects.c`, `wheels.c`, `ai_car.c`) use frozen header. Do not change their `unk_` names.
- Do not write C with escapes (`\n`) through heredoc, `sed` or Python one-liner in Bash. Use Write or Edit tool.
- Rounding: store to memory rounds value to float, register does not. Lifted frame local (`*(float *)(lf_frame + n)`) = memory store. In clean C, put explicit `(float)` cast where original rounds. Value that stays in register in original (e.g. `1 / s` in `orientationtoquaternion`) stays `double`.
- Lifted C calls other functions through `SR_FN`, so uses original helpers. When caller becomes clean, it calls clean helpers, and hidden helper difference can show first time. Find with `HARNESS_WATCH` (writer of different byte), `HARNESS_PROBE` (values in original) and disassembly (`dumpbin /disasm:nobytes /range:<va>,<va>`).
- Game `rand`: call `os_rand()` (`src/include/sr_os.h`), never CRT `rand`.
- Structure: each original function stays one function, same name, parameters, bit-exact result. Inside, `static` helper may replace repeated code or split long function. Helper matches function of `subrosa.x64` (symbols): use that name. Value a helper returns is rounded to float: make sure original rounds at that point.

## Git and releases

- The product is OpenSubRosa (the GitHub repository keeps the name OpenSubRosa24). `main` is the working base. `patchless` is a frozen branch (the code of `v0.2.0`: the behavior of the original 0.24, with the OpenSubRosa name texts and the version text): it gets a fix only for a very critical security problem, never a change of behavior.
- Work on a branch, open a pull request, wait for a green CI (`ci.yml`: `repo`, `windows`, `native`), merge with a merge commit, delete the branch. Keep only `main` and `patchless`. Delete a branch or a folder only after you list it and check that it is merged or can be made again (`git cherry`, `git branch --merged`, `dir /AL`).
- A change of behavior after the rewrite (QoL) must keep the path that the gate checks: put it under `SR_CLIENT_NATIVE` or in a new file. If it must change a gated function, tell the owner and update the baseline only with the owner's yes.
- One tag `vX.Y.Z` makes one release with a server zip and a client zip (`docs/release.md`). The text of the tag is the summary of the release: the owner writes it. The game shows the tag in the menu and the window title (`SR_VERSION_TEXT`). The data releases `server-data-0.24` and `client-data-0.24` are not versions. The client data comes from the official 0.24b folder (`original/vanilla/0.24b`), never from `original/client` (the group copy has other textures, among them real money notes).
- Push and publish (a tag, a release, a pull request) only when the owner asks for it.

## Key binaries

- `original/client/subrosa.x64` — Linux ELF64 **with symbols**. Source of truth for function names.
- `original/client/subrosa.app/Contents/MacOS/subrosa` — Mach-O i386 with symbols. Reference for 32-bit layout.
- `original/blackhouser/subrosadedicated024d.exe` — PE32 without symbols. Target of server manager (SHA-256 `11e00678…`).
- 024d addresses always **RVAs** (relative to module base), as in server manager.

## Cloud session (Linux)

Cloud does heavy Ghidra work. MSVC build and game testing stay on Windows PC.

1. Run `bash tools/cloud/setup.sh`. Installs Java 21 and Ghidra 12.1.4, downloads official binaries from gart.sh. 5 to 10 min.
2. Run `bash instrumentation/ghidra/analyze_all.sh` to create Ghidra project. 10 to 30 min.
3. Commit only versionable results (`analysis/`, `docs/`, `src/`, `tools/`, `instrumentation/`). Never commit `original/`, `build/` or `ghidra-project/`.

Download fails: session needs network access to `crypticsea.gart.sh` and `github.com`.

## Tools

- `tools/re/strings.py <file> [min]` — ASCII strings.
- `tools/re/elf_symbols.py <elf> [--sections]` — ELF functions.
- `tools/re/survey_bins.py <folder> [--manifest …] [--tsv]` — format, symbols, SHA-256 of every executable in folder.
- `tools/re/manifest.py write|check` — hashes of `original/`.
- `instrumentation/ghidra/analyze_all.sh [name]` — imports and analyzes binaries. Paths in `instrumentation/ghidra/env.sh`.
- `instrumentation/ghidra/export_all.sh` — re-exports features without re-analyzing.
- `instrumentation/ghidra/decompile.sh <program> <output.c> [rva ...]` — pseudo-C. Program in project folder: `mac025/subrosa`.
- `tools/re/name_all.sh` — generates function-name CSVs.
- `tools/re/map_globals.py` — maps global variables by votes.
- `tools/re/pair_client_globals.py` — pairs the globals of the server and the client through the 236 shared functions. Writes `analysis/client_win/storage.csv` (client address of each server storage object). Needs the old full server lifted C from git.
- `tools/re/map_regions.py` — maps unnamed globals to symbols by functions that use them (`--test` checks on known globals). Output = candidate list: check each before it goes into CSV.
- `tools/re/client_resolve.py <rva> [old lifted file]` — for one client function, maps each `DAT_` address of its lifted C to the storage object, the index and the struct field. Use it before you name globals. A function already adopted is not in the lifted file: give an older copy (`git show <commit>:src/lifted/client/lifted_client.c`).
- `bash tools/native_test.sh [--guard] [--hidden] [--build-only] [scenario ...]` — builds the native client (`tools/build_native.bat`), refuses an old exe, runs the smoke test on it. `--guard` adds 256 guard bytes after each datum and names the function that writes past an object. `--hidden` takes no screen or mouse. Run it after each change to storage CSVs or the generator. Details in `docs/client/smoke.md`. A layout bug (write past an array into a live neighbor) never shows in the gate: the image layout hides it.
- `tools/re/client_overlap.py [group_globals_Cn.csv]` — lists client storage objects that overlap. Run it after you add globals and after a merge: an overlap between two group files is one address with two names.
- `tools/re/struct_fields.py` — collects struct fields from pseudo-C.
- `tools/formats/subrosa_formats.py` — readers for `.srk`, `.sbl`, `.sbb`, `.sbc`, `.csm`.

### Ghidra database (types and names)

- `tools/re/check_types.py` — checks `src/include/sr_types.h` against the frozen header and `tools/re/record_tables.py`. The header is plain source: add a field there and in `analysis/structs/names.csv` (the CSV is the record of the evidence).
- `instrumentation/ghidra/types_json.py` then `ApplyTypes.java` — put structs and global arrays (`g_human`, `g_object`...) into Ghidra project. Run both after each change to structs or globals. `analysis/024d/data_globals.csv` holds globals with base type (`float`, `int`, `char*`...) and count.
- `instrumentation/ghidra/InferFields.java` then `tools/re/infer_fields.py [--test]` — read type of each field of typed globals from all instructions that use it (x87 = float/double, `jl` after `cmp` = signed...). Writes `analysis/structs/024d/<global>.csv`. It is the evidence for the typed fields of structs with no Mac file. Piece without field becomes unsigned int in C, breaks floats and signed compares: run after adding a struct.
- `instrumentation/ghidra/FixIntLocals.java` — after `ApplyTypes.java`, run **once**: float locals no float op uses become `int`, plus locals of `analysis/024d/locals.csv` (each checked by hand). Small integer in float local = denormal on x87, very slow code. Never run twice (each run changes how decompiler merges locals).
- `instrumentation/ghidra/ApplyNames.java` — names functions from `analysis/024d/functions.csv` (only `FUN_` names). Run after each CSV change.
- `instrumentation/ghidra/ApplyParams.java` — types parameters from `analysis/024d/params.csv` (pointer typed as `int` makes harness skip the call). Run after each CSV change.
- `instrumentation/ghidra/LiftExport.java` — export for lifter. P-code rules (float bits, rounding, relocated addresses, struct pieces) live here.

### Lift and test

- `instrumentation/lift/lift.py --compile` — lifts pseudo-C to `src/lifted/lifted_024d.c`. See `docs/lift.md`.
- `tools\build_hook.bat` — builds hook DLL and harness.
- `build/hook/harness.exe <024d_fixed.exe> <sv_snapshot.bin> <sv_args.txt> [filter]` — runs each recorded call with lifted and original version, compares. `HARNESS_DEBUG`, `HARNESS_PROBE`, `HARNESS_WATCH` help find a difference (`docs/lift.md`). Side-effect functions run in test environment of `instrumentation/platform/plat_test.c` (`docs/side-effects.md`).
- `build/hook/opensubrosa_server.exe` — standalone server (Phase 5, `src/standalone/`). Run in a server folder. `SV_SAMPLE=<file>` writes samples of 1 ms sampling profiler. `python -I instrumentation/lift/samples.py <file>` counts them by function.
- `tools/launcher/build.bat` — builds `build/launcher/opensubrosa_launcher.exe`, server panel for testers (C#, .NET Framework 4 compiler that comes with Windows, 32-bit for dumps). Put next to `opensubrosa_server.exe`. Preset (Normal Playtest, Harness Recording, Playtest (For Speed Issues), Crashhunt, Custom) chooses captures. Each test goes to `logs/<time>/` (`server.log`, `profile.txt`, `packets.bin`, dumps, `marks.txt`, `session.ini`, `notes.txt`), "Pack" makes `logs/test-<time>.zip`. Ctrl+F12 marks the moment. Update zip (dropped on window or exe) replaces only exe files, `LEIA-ME.txt`, `version.txt`, with backup. `launcher.ini test_crash=<s>` tests crash path.
- `src/platform/os_calls.c` — system calls of the clean code. The normal server (`SR_OS_DIRECT`, `os_calls_server.inc`) and the native client call the static CRT, ws2_32 and KERNEL32 direct. Add a new system call to `sr_os.h` and to the three versions. `src/platform/plat_imports.c` — game imports for the verification targets only (record build, storage tests): static CRT, KERNEL32, ws2_32, three functions of `WSOCK32.dll`. `build/hook/crt_diff.exe` (`instrumentation/tests/crt_diff.c`) compares a CRT function of `MSVCR100.dll` with new CRT before it moves.
- `build/hook/opensubrosa_server_record.exe` records harness inputs (`instrumentation/standalone/record_shim.c`). Its game C has `/Gh`. `_penter` gives calls to the recorder, and `rec_return` closes side-effect records. The recording image stays at `0x20000000`, as `024d_fixed.exe`. `SV_RECORD_DIR` selects the output folder. `SV_SNAPSHOT_AFTER` selects seconds before the snapshot (default 600). The normal server has no entry instrumentation. Launcher preset Harness Recording uses the recording target.
- Server switches (environment): `SV_LOG` (console copy), `SV_SAMPLE` (profile), `SV_TIMERS`, `SV_PACKETS` (format of `instrumentation/hook/capture.c`, read by `tools/net/capture.py`), `SV_DUMP` and `SV_DUMP_TYPE=small|full` (minidump at crash), `SV_TEST_CRASH=<s>`.
- `instrumentation/hook/force.c` + `instrumentation/recording/scenarios.txt` — scenario forcer of the recording hook: `subvulpes_force.txt` in the server folder makes the recorder write chosen values into game memory at chosen ticks (short rounds, missions at once, world clock jumps). The launcher copies one `[name]` section there (tab Recording, "Server scenario"). `python -I instrumentation/recording/force.py show|find|float` reads and builds rules with field names. Details: `docs/rerecord.md`.
- `instrumentation/lift/lint.py` — float/int conversions and uninitialized variables in lifted C.
- `bash instrumentation/lift/pipeline.sh [--export] [--params] [--no-gate] [--full] [gate options]` — lift, build, gate in one command. `--export` runs LiftExport in Ghidra first (without it, lift.py reads `build/lift/ded024d.jsonl`). Gate = `--changed --quick` unless `--full`. Script stops when build fails.
- `python -I instrumentation/lift/gate.py [--changed] [--quick] [--jobs N] [--update] [--target NAME]` — harness on every recording of a target (`instrumentation/lift/targets/ded024d.json`), compared per function with local baseline. Fails when a "calls same" count drops. `--changed` runs only functions whose lifted C changed. `--quick` runs fewest recordings that test every function of baseline. `--all-calls` runs every recorded call (own baseline in `build/gate/ded024d/all`).
- `python -I instrumentation/lift/min_calls.py [--keep 2] [--reuse]` — runs harness in coverage mode (`HARNESS_COVER`, INT3 on each basic block from `instrumentation/ghidra/ExportBlocks.java`), writes `sv_args.min.txt` per recording: 2 calls per code path, counted over all recordings. Full gate went from about 36 min to about 3 min with same 284 tested functions.
- `python -I instrumentation/lift/deps.py [--func NAME]` — Phase 4 progress: globals, calls, `SR_VA` lifted C still takes from image.

### Ghidra extensions (installed in `E:\tools\ghidra_12.1.4_PUBLIC\Ghidra\Extensions`)

- **GhidraMCP** (LaurieWired, 2.0) — MCP server: Claude decompiles, renames, retypes in Ghidra directly. Own process, HTTP transport: `powershell -File instrumentation\ghidra\mcp_server.ps1 start|stop|restart|refresh|status` (port 8081, log in `build/ghidra-mcp.log`). `.mcp.json` (not versioned, template `instrumentation/ghidra/mcp.json.example`) points to `http://127.0.0.1:8081/mcp`. Server opens a copy of project. Run `bash instrumentation/ghidra/mcp_refresh.sh` after each change to real project (not after change to `LiftExport.java` or `lift.py`). Copy opens with `--discard`: changes there lost, so put permanent changes into a script.
- **ghidra-delinker-extension** (boricj, 0.9.2) — exports parts of 024d as COFF object files with relocations (Phase 4). Run "Relocation table synthesizer" analyzer first. Headless script: `DelinkProgram.java`.

## Plan

See `docs/plano.md`.

## The three projects

Changes travel in one direction: OpenSubRosa24 (OSR) to OverRosa (OR) to SubVulpes (SVS). The plan and the tools are in the OR repository (`docs/modular.md` S11, `docs/base.md`, `docs/changes-for-hosts.md`).

- **This repository is OSR**, the base game code. OR and SVS take it as their base. A change here reaches them by a merge: OR runs `tools/sync_check.py` first, then `git merge upstream/main`. Tags of this repository (such as `v0.3.x`) are not tags of OR.
- Keep the files that OR changed (OR lists them in `docs/base-delta.md`) as stable as you can, and make a fix in small commits. A big move or rename of a file makes every update harder.
- **OR** is the modified client. It adds loading of server assets, the host module (`src/host`) and wider tables, and it keeps the vanilla packets as they are.
- **SVS** is the modified server. It keeps a copy of the host module of OR. Do not change a public header of the game in a way that breaks them without a note to the owner.

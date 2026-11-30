# Short recordings for the gate

The gate (`instrumentation/lift/gate.py`) needs a snapshot of the game memory and a list of calls.
A full recording is 130 to 390 MB and holds player names, addresses and local paths. It stays out of git.
`data/gate/` holds a short copy of each recording. It is small enough for git and has no personal data.

## What the copy holds

- `sv_snapshot.bin`: the same format as a full snapshot, with only the pages that the calls read.
  A missing page of `.data` is zero. A missing heap page does not exist, so every heap page that a call touches stays.
- `sv_args.txt`: the short call file of `instrumentation/lift/min_calls.py` (a few calls for each code path).

The folder of a recording is `data/gate/<target>/<recording>/`. The target file lists it with `"dir": "data/gate/<target>"`.
`gate.py` and `bench.py` read a recording from `dir`. Without `dir` they read `build/recordings/`.

## Make a copy

1. Record, then run `python -I instrumentation/lift/min_calls.py --target <target> --only <recording>`.
2. Run `python -I instrumentation/recording/trim_snapshot.py --target <target> --recording <recording> --out data/gate/<target>/<recording> --read-only`.
   It runs the harness in touch mode (`HARNESS_TOUCH`) twice, with the original and with the C version of each call.
   A page has no access until a call touches it. The tool keeps the pages that a call reads before it writes them.
   A recording marked `"synth"` in the target file also runs the hand-made calls.
   The run takes about as long as two gate runs of the same recording.
3. Run the gate. The counts must be the same as the counts of the full recording.

## Counts and checks

- `data/gate/<target>.baseline.json` (and `<target>-reset.baseline.json` for a target in reset mode) holds the "calls same" count
  of each function, for each recording of `data/gate/`. A new checkout has no `build/gate/`: `gate.py` copies this file there
  and compares against it. `gate.py --update` writes both copies. A run with `--all-calls` has no versioned copy.
- `python -I instrumentation/recording/check_gate_data.py` checks every file of `data/gate/` for personal data.
  CI runs it. It reads the call files by their hex values, so a name in a recorded string is found too.
- `python -I tools/ci/check_repo.py` allows only `data/gate/<target>/<recording>/sv_snapshot.bin` as binary data.
- CI cannot run the gate: the harness needs `original/`. The gate runs on a PC with the game files.

To use the gate on a new PC: put the game files in `original/`, build with `tools\build_hook.bat`, then run
`python -I instrumentation/lift/gate.py --target ded024d` and `--target client_win`. The counts must not drop.

## What the tool replaces

`instrumentation/recording/scrub.py` replaces text with text of the same length, in the snapshot and in the calls.
The same length keeps loops and copies the same, so the test stays valid.

- The Windows user name, the name of the PC and the short form of the user folder.
- The names in the player and account arrays (`scrub_fields` in the target file).
- The address of each player (a field of the server player record) and the address in each recorded `sockaddr`. They become the loopback.
- The value of each `password=` line.
- Addresses written as text. The two public addresses of the game servers stay.
- Names listed in `build/scrub_names.txt` (one for each line, not in git).

The name of the project stays in the game folder path. The tool cannot find an address that a program keeps in another form.
Check a new recording before it goes into git: search the folder for your name, your PC name and your addresses.
Never copy a recording of other players into `data/gate/` without their consent.

## Results (2026-11-29)

- Server: 5 recordings, 166 MB, the same "same" count as the full recordings in each of them (522, 213, 33, 80, 9, and 288 with the hand-made calls).
- Client: 2 recordings, 128 MB: 552 and 175 calls "same" in 433 and 161 functions. The first client baseline comes from them.
  A comparison with the full snapshot of the same recording gave the same count in every function, and the same code path in 591 of 593 calls
  (the two others failed because a heap page that the call writes was missing: every heap page that a call touches stays now).
- With zlib the 7 snapshots are about 20 MB, so git stores about that. Git compresses the files itself: a `.gz` copy would not be smaller.
- Page counts: a call reads 14789 of 42221 data pages in the first client recording. Pages that calls only write are not needed.

## Limits

- A call can read a page that the touch run did not see, when the call depends on a value that the run did not give it.
  The gate then shows a difference or a crash of both versions. Make the copy again with a longer call file.
- Nothing here replaces `gate.py --all-calls`. That run needs the full recording and runs only now and then.
- The harness still needs the original executable (`original/`). The copy removes the recordings, not the game files.

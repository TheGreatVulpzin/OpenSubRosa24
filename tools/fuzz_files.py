"""Fuzz the file readers of the client with several processes at the same time.

Usage: python fuzz_files.py <exe> <minutes> [workers] [first seed]

The exe is the smoke build of the native client (use the guard build, so that a write past a data
object is reported). Each worker runs the scenario fuzzfiles in its own copy of build/client_test,
at a low priority, with its own seed. The script prints one line for each worker. It keeps the last
case of a crash in build/fuzz/crash. It deletes the worker folders at the end. Exit code 0 means
that no worker crashed, hung or reported a guard."""
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BELOW_NORMAL = 0x00004000
NO_WINDOW = 0x08000000


def start(exe, index, seconds, seed):
    folder = ROOT / "build/fuzz" / ("w%d" % index)
    if folder.exists():
        shutil.rmtree(folder)
    shutil.copytree(ROOT / "build/client_test", folder)
    out = folder / "out"
    out.mkdir()
    (out / "shots").mkdir()
    env = os.environ.copy()
    env.update(SR_SMOKE="fuzzfiles", SR_SMOKE_OUTPUT=str(out), SR_SMOKE_HIDDEN="1", SR_SMOKE_SHOTS="*",
               SR_TRACE="3", SR_DEBUGIT="1", SR_SMOKE_FUZZ_SECONDS=str(seconds), SR_SMOKE_FUZZ_SEED=str(seed))
    log = open(folder / "run.log", "w")
    process = subprocess.Popen([str(exe)], cwd=folder, env=env, stdout=log, stderr=subprocess.STDOUT,
                               creationflags=BELOW_NORMAL | NO_WINDOW)
    return {"folder": folder, "process": process, "log": log, "seed": seed, "index": index}


def main():
    exe = Path(sys.argv[1]).resolve()
    minutes = float(sys.argv[2])
    workers = int(sys.argv[3]) if len(sys.argv) > 3 else 2
    first = int(sys.argv[4]) if len(sys.argv) > 4 else int(time.time()) % 1000000 + 1
    if not exe.is_file() or not (ROOT / "build/client_test/SDL2.dll").is_file():
        raise SystemExit("the exe or build/client_test is missing")
    seconds = int(minutes * 60)
    # Run a copy of the exe, so that a new build can replace the original during a long run.
    copy = ROOT / "build/fuzz" / ("run_%d.exe" % os.getpid())
    copy.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(exe, copy)
    exe = copy
    jobs =[start(exe, i, seconds, first + i) for i in range(workers)]
    deadline = time.time() + seconds + 180
    bad = 0
    for job in jobs:
        try:
            code = job["process"].wait(timeout=max(1, deadline - time.time()))
            hung = False
        except subprocess.TimeoutExpired:
            job["process"].kill()
            code, hung = None, True
        job["log"].close()
        text = (job["folder"] / "run.log").read_text(errors="replace")
        done = [line for line in text.splitlines() if line.startswith("SMOKE FUZZ done")]
        guards = [line for line in text.splitlines() if line.startswith("GUARD")]
        passed = "SMOKE PASS fuzzfiles" in text
        ok = passed and not guards and not hung and code == 0
        print("worker %d seed %d: %s | exit %s | %s | guards %d" % (
            job["index"], job["seed"], "ok" if ok else "FAILED", code, done[-1] if done else "no summary", len(guards)))
        if not ok:
            bad += 1
            crash = ROOT / "build/fuzz/crash"
            crash.mkdir(parents=True, exist_ok=True)
            for pattern in ("model/fz_*.csm", "fz_*.png", "run.log"):
                for path in job["folder"].glob(pattern):
                    shutil.copy2(path, crash / ("w%d_%s" % (job["index"], path.name)))
    for job in jobs:
        shutil.rmtree(job["folder"], ignore_errors=True)
    copy.unlink(missing_ok=True)
    print("crash files in build/fuzz/crash" if bad else "no crash, no hang, no guard")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

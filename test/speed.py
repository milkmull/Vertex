#!/usr/bin/env python3
"""Runs a profiler with the headers of a commit and with the current ones, and compares the times.

    python test/speed.py profile_x.cpp              compared with the last commit
    python test/speed.py profile_x.cpp main         compared with a commit, tag or branch
    python test/speed.py profile_x.cpp -- /O1       anything after -- goes to the compiler

The cpp file can be any that uses vertex_test/profiler.hpp. A loop can get a lot faster or
slower only because other code moved it to another address. So both versions are built four
times with the code shifted a little, and run in turns (--rounds repeats that). A case counts as
changed if it moved by more than 5%, and every run of one version was faster than every run of
the other. Everything else is taken for noise.

A case that doesn't use vx, like the ones with std, should not change. If some do, the machine
was noisy, so don't trust changes of that size in the others.

The full list goes to out/speed. All other files are temporary and get deleted.
"""

import argparse
import csv
import os
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from build_tools import build, headers_of, is_msvc, parse, run, save, ROOT

LIMIT = 0.05

# A function in front of everything else. With this many stores it takes 0, 16, 32 and 48 bytes.
SHIFTS = (0, 1, 2, 4)
SHIFT = """
static volatile int vx_shift_value;
void vx_shift() {{ {} }}
void (*volatile vx_shift_keep)() = vx_shift;
"""


def profile(program):
    """Runs it once. {case: fastest sample in ns}"""
    for old in program.parent.glob("*.csv"):
        old.unlink()
    run(program, cwd=program.parent)

    best = {}
    for path in program.parent.glob("*.csv"):
        with path.open(newline="", encoding="utf-8", errors="replace") as f:
            for row in csv.DictReader(f):
                time = float(row["elapsed_time"])
                best[row["name"]] = min(time, best.get(row["name"], time))
    if not best:
        sys.exit("the profiler wrote no csv")
    return best


def report(title, file, old_runs, new_runs):
    head = "{:>14} {:>14} {:>7}  {}".format("old ns", "new ns", "ratio", "case")
    faster, slower, same = [], [], []

    for name in new_runs[0]:
        if name not in old_runs[0]:
            continue
        old = [r[name] for r in old_runs]
        new = [r[name] for r in new_runs]
        a, b = min(old), min(new)
        ratio = b / a if a > 0 else 1.0
        row = ratio, "{:>14.1f} {:>14.1f} {:>7.2f}  {}".format(a, b, ratio, name)
        if ratio < 1 - LIMIT and max(new) < min(old):
            faster.append(row)
        elif ratio > 1 + LIMIT and min(new) > max(old):
            slower.append(row)
        else:
            same.append(row)

    faster.sort(key=lambda r: r[0])
    slower.sort(key=lambda r: -r[0])

    def part(name, rows):
        return ["", "{} ({})".format(name, len(rows))] + [r for _, r in rows]

    short = [title, "new / old, below 1.00 is faster", "", head] + part("slower", slower) + part("faster", faster)
    path = save(file, "\n".join(short + part("no clear change", same)))
    print("\n".join(short))
    print("\nno clear change ({})\n\nall of it: {}\n".format(len(same), path))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rounds", type=int, default=1, help="how often each of the builds is run (1)")
    args = parse(parser)
    ref = args.ref or "HEAD"
    if args.rounds < 1:
        sys.exit("--rounds has to be at least 1")

    with tempfile.TemporaryDirectory() as tmp:
        old_include = headers_of(ref, tmp)

        for cxx in args.compilers:
            compiler = Path(cxx).stem
            builds = []
            programs = [], []
            for shift in SHIFTS:
                for which, include in enumerate((old_include, ROOT / "vertex" / "include")):
                    folder = Path(tmp) / compiler / "{}{}".format(("old", "new")[which], shift)
                    folder.mkdir(parents=True)
                    flags = list(args.flags)
                    if shift:
                        header = folder / "shift.hpp"
                        header.write_text(SHIFT.format("vx_shift_value = 1; " * shift))
                        flags += ["/FI{}".format(header)] if is_msvc(cxx) else ["-include", header]
                    programs[which].append(folder / "profile.exe")
                    builds.append((cxx, args.cpp, include, programs[which][-1], flags, True))

            print("building with {}".format(compiler), flush=True)
            with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
                list(pool.map(lambda b: build(*b), builds))

            results = [], []
            total = args.rounds * len(SHIFTS)
            for i in range(total):
                print("run {} of {}".format(i + 1, total), flush=True)
                for which in ((0, 1) if i % 2 == 0 else (1, 0)):  # swap who goes first
                    results[which].append(profile(programs[which][i % len(SHIFTS)]))

            print()
            report("{}, {}, compared with {}".format(args.cpp.name, compiler, ref),
                   "speed/{}-{}.txt".format(args.cpp.stem, compiler), *results)


if __name__ == "__main__":
    main()

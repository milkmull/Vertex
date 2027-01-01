#!/usr/bin/env python3
"""Shows the code size of every function in one cpp file.

    python test/size.py file.cpp                      sizes now
    python test/size.py file.cpp HEAD                 compared with the headers of a commit, tag or branch
    python test/size.py file.cpp HEAD --asm resize    also compares the assembly of every function with
                                                      "resize" in its name
    python test/size.py file.cpp -- /O1               anything after -- goes to the compiler

Uses MSVC on Windows (no developer prompt needed), and every one of g++ and clang++ that is
installed elsewhere. --cxx picks another compiler. The full lists go to out/size. All other
files are temporary and get deleted.
"""

import argparse
import difflib
import re
import sys
import tempfile
from pathlib import Path

from build_tools import build, headers_of, is_msvc, parse, run, save, ROOT

SHOWN = 20  # rows on the console
SHOWN_ASM = 80


#=========================================================================
# reading object files
#=========================================================================

def clean(name):
    name = re.sub(r"\b(class|struct|enum|__cdecl|__ptr64|public:|private:|protected:) ?", "", name)
    return re.sub(r", ?vx::mem::default_allocator<[^<>]*> ?", "", name).strip()


def sizes_dumpbin(text):
    kinds = {".text": "code", ".xdata": "unwind", ".pdata": "unwind", ".rdata": "data", ".data": "data", ".bss": "data"}
    for section in text.split("SECTION HEADER #")[1:]:
        name = re.search(r"^\s*(\.\w+)\S* name", section, re.M)
        size = re.search(r"^\s*([0-9A-F]+) size of raw data", section, re.M)
        kind = kinds.get(name.group(1)) if name else None
        if not kind or not size:
            continue
        sym = re.search(r'COMDAT; sym= (?:"(.*)" \(\S+\)|(.*))', section)
        sym = (sym.group(1) or sym.group(2)) if sym else "(" + name.group(1) + ")"
        yield kind, sym, int(size.group(1), 16)


def sizes_nm(text):
    for line in text.splitlines():
        m = re.match(r"[0-9a-f]+ ([0-9a-f]+) (\w) (.*)", line)
        if m:
            yield "code" if m.group(2) in "tTwWi" else "data", m.group(3), int(m.group(1), 16)


def read_sizes(obj, msvc):
    """{(kind, name): bytes}"""
    rows = sizes_dumpbin(run("dumpbin", "/nologo", "/headers", obj)) if msvc else sizes_nm(run("nm", "-S", "-C", obj))
    sizes = {}
    for kind, name, size in rows:
        key = kind, clean(name)
        sizes[key] = sizes.get(key, 0) + size
    if not sizes:
        sys.exit("no functions found")
    return sizes


def read_asm(obj, msvc, wanted):
    """{name: [instructions]}. Addresses are replaced, so that code that only moved stays equal."""
    if msvc:
        text = run("dumpbin", "/nologo", "/disasm:nobytes", obj)
        title = re.compile(r"^(?:\S+ \((.*)\)|(\S+)):$")
    else:
        text = run("objdump", "-d", "-r", "-C", "-M", "intel", "--no-show-raw-insn", obj)
        title = re.compile(r"^[0-9a-f]+ <(.*)()>:$")

    functions = {}
    current = None
    for line in text.splitlines():
        m = title.match(line)
        if m:
            name = clean(m.group(1) or m.group(2))
            current = functions.setdefault(name, []) if wanted in name else None
            continue
        if current is None:
            continue
        m = re.match(r"^\s+[0-9a-f]+: (R_\S+)\s+(.*)", line)
        if m:  # what the linker fills in, on the line after the instruction
            at, code = current[-1]
            code = re.sub(r"\s*(#.*|<.*>)$", "", code)
            target = clean(re.sub(r"[-+]0x[0-9a-f]+$", "", m.group(2)))
            current[-1] = at, (code.split()[0] + " " + target if re.match(r"(call|j\w+) ", code) else code + "  ; " + target)
            continue
        m = re.match(r"^\s+([0-9A-Fa-f]+):\s+(.*)", line)
        if m:
            current.append((int(m.group(1), 16), " ".join(m.group(2).split())))

    return {name: label_jumps(code) for name, code in functions.items()}


def label_jumps(code):
    while code and re.match(r"(nop|int3|int 3|npad|xchg ax,ax|cs nop|data16)", code[-1][1]):
        code.pop()  # padding
    starts = {at for at, _ in code}
    jump = re.compile(r"^(j\w+) ([0-9A-Fa-f]+)\b(?: <.*>)?$")
    targets = sorted({int(m.group(2), 16) for m in (jump.match(c) for _, c in code) if m} & starts)
    labels = {at: "L{}".format(i) for i, at in enumerate(targets)}
    lines = []
    for at, c in code:
        if at in labels:
            lines.append(labels[at] + ":")
        m = jump.match(c)
        if m and int(m.group(2), 16) in labels:
            c = m.group(1) + " " + labels[int(m.group(2), 16)]
        lines.append("    " + c)
    return lines


#=========================================================================
# reports
#=========================================================================

def print_rows(rows, shown):
    print("\n".join(r[:150] for r in rows[:shown]))
    if len(rows) > shown:
        print("     ... {} more".format(len(rows) - shown))


def report_sizes(title, file, new, old):
    def total(sizes, kind):
        return sum(v for (k, _), v in sizes.items() if k == kind)

    def line(a, b, name):
        return "{:>8} {:>8} {:>+8}  {}".format(a, b, b - a, name) if old is not None else "{:>8}  {}".format(b, name)

    before = old or {}
    keys = [k for k in set(new) | set(before) if k[0] != "unwind"]  # those rows only repeat the functions
    if old is None:
        keys.sort(key=lambda k: (-new[k], k[1]))
    else:
        keys.sort(key=lambda k: (-abs(new.get(k, 0) - before.get(k, 0)), -new.get(k, 0), k[1]))

    head = "{:>8} {:>8} {:>8}".format("old", "new", "change") if old is not None else "{:>8}".format("bytes")
    totals = [line(total(before, k), total(new, k), "total " + k) for k in ("code", "data", "unwind")
              if total(before, k) or total(new, k)]
    top = [title, "", head] + totals + [""]
    rows = [line(before.get(k, 0), new.get(k, 0), k[1]) for k in keys]
    path = save(file, "\n".join(top + rows))

    print("\n".join(top))
    print_rows([r for r, k in zip(rows, keys) if old is None or new.get(k) != before.get(k)], SHOWN)
    print("\nall of it: {}\n".format(path))


def report_asm(title, file, new, old):
    """One list for each function, where - is only in the old code and + only in the new."""
    full = [title]
    short = []
    for name in sorted(set(new) | set(old or {})):
        a = (old or {}).get(name, [])
        b = new.get(name, [])
        if old is None:
            state = ""
            body = b
        else:
            state = "  (only in old)" if not b else "  (only in new)" if not a else "  (same)" if a == b else ""
            body = list(difflib.unified_diff(a, b, lineterm="", n=len(a) + len(b)))[3:] or [" " + x for x in b]
        full += ["", name + state] + body
        short += ["", name + state]
        if old is None or not state:
            short += body if old is None else list(difflib.unified_diff(a, b, lineterm="", n=3))[3:]
    if len(full) == 1:
        print("no function has that in its name\n")
        return
    path = save(file, "\n".join(full))
    print_rows(short[1:], SHOWN_ASM)
    print("\nall of it: {}\n".format(path))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--asm", metavar="NAME", help="show the assembly of the functions with this in their name")
    args = parse(parser)

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        old_include = headers_of(args.ref, tmp) if args.ref else None

        for cxx in args.compilers:
            msvc = is_msvc(cxx)
            new_obj = tmp / "new.obj"
            old_obj = tmp / "old.obj"
            build(cxx, args.cpp, ROOT / "vertex" / "include", new_obj, args.flags, link=False)
            if args.ref:
                build(cxx, args.cpp, old_include, old_obj, args.flags, link=False)

            title = "{}, {}{}".format(args.cpp.name, Path(cxx).stem, ", compared with " + args.ref if args.ref else "")
            file = "size/{}-{}".format(args.cpp.stem, Path(cxx).stem)
            report_sizes(title, file + ".txt", read_sizes(new_obj, msvc), read_sizes(old_obj, msvc) if args.ref else None)
            if args.asm:
                report_asm(title, file + "-asm.diff", read_asm(new_obj, msvc, args.asm),
                           read_asm(old_obj, msvc, args.asm) if args.ref else None)


if __name__ == "__main__":
    main()

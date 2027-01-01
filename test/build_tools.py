"""What size.py and speed.py share: finding a compiler, compiling, and the headers of a commit."""

import argparse
import io
import os
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "out"


def run(*args, cwd=ROOT, text=True):
    how = {"universal_newlines": True, "errors": "replace"} if text else {}
    args = [str(a) for a in args]
    try:
        r = subprocess.run(args, cwd=str(cwd), stdout=subprocess.PIPE, stderr=subprocess.PIPE, **how)
    except FileNotFoundError:
        sys.exit("not found: " + args[0])
    if r.returncode != 0:
        log = (r.stdout + r.stderr) if text else r.stderr.decode(errors="replace")
        sys.exit("failed: {}\n{}".format(" ".join(args), log))
    return r.stdout


def is_msvc(cxx):
    return Path(cxx).stem.lower() in ("cl", "clang-cl")


def load_msvc():
    """Does what opening a developer prompt does."""
    if shutil.which("cl") and shutil.which("dumpbin"):
        return
    base = os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")
    vswhere = Path(base) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
    if not vswhere.exists():
        sys.exit("Visual Studio was not found")
    found = run(vswhere, "-latest", "-prerelease", "-products", "*", "-property", "installationPath").strip()
    bat = Path(found) / "VC" / "Auxiliary" / "Build" / "vcvars64.bat"
    if not found or not bat.exists():
        sys.exit("Visual Studio has no C++ tools")
    env = subprocess.run('"{}" >nul && set'.format(bat), shell=True, stdout=subprocess.PIPE,
                         universal_newlines=True, errors="replace").stdout
    os.environ.update(line.split("=", 1) for line in env.splitlines() if "=" in line[1:])
    if not shutil.which("cl"):
        sys.exit("could not set up " + str(bat))


def parse(parser):
    """Adds the arguments that both scripts have. Returns them with cpp, compilers and flags filled in."""
    argv = sys.argv[1:]
    flags = []
    if "--" in argv:
        flags = argv[argv.index("--") + 1:]
        argv = argv[:argv.index("--")]

    parser.formatter_class = argparse.RawDescriptionHelpFormatter
    parser.add_argument("cpp", type=Path)
    parser.add_argument("ref", nargs="?", help="commit, tag or branch to compare with")
    parser.add_argument("--cxx", help="compiler")
    args = parser.parse_args(argv)
    args.flags = flags

    if not args.cpp.is_file():
        sys.exit("no such file: {}".format(args.cpp))
    args.cpp = args.cpp.resolve()

    if args.cxx:
        args.compilers = [args.cxx]
    elif os.name == "nt":
        args.compilers = ["cl"]
    else:
        args.compilers = [c for c in ("g++", "clang++") if shutil.which(c)]
    if not args.compilers:
        sys.exit("no compiler found")
    if os.name == "nt" and any(map(is_msvc, args.compilers)):
        load_msvc()
    return args


def headers_of(ref, folder):
    """Writes the headers of a commit to folder and returns the include directory."""
    tar = run("git", "archive", ref, "vertex/include", text=False)
    safe = {"filter": "data"} if hasattr(tarfile, "data_filter") else {}
    tarfile.open(fileobj=io.BytesIO(tar)).extractall(str(folder), **safe)
    return Path(folder) / "vertex" / "include"


def build(cxx, cpp, include, output, flags, link):
    """Compiles to an object file, or to a program if link is set."""
    includes = [include, ROOT / "test" / "src"]
    folder = Path(output).parent
    if is_msvc(cxx):
        # Zc:inline leaves out functions that nothing calls, mostly because every call got inlined. The linker
        # drops them from a release build too, so they would only distort the sizes.
        run(cxx, "/nologo", *([] if link else ["/c"]), "/O2", "/DNDEBUG", "/DVX_TESTING", "/EHsc", "/std:c++17",
            "/permissive-", "/Zc:__cplusplus", "/Zc:inline", *["/I{}".format(i) for i in includes], *flags,
            *(["/Fe{}".format(output), "/Fo{}.obj".format(output)] if link else ["/Fo{}".format(output)]), cpp,
            cwd=folder)
    else:
        # cmake uses O3 for a release build. O2 is the usual level to compare sizes at.
        run(cxx, *(["-O3"] if link else ["-c", "-O2"]), "-DNDEBUG", "-DVX_TESTING", "-std=c++17", "-fno-math-errno",
            *["-I{}".format(i) for i in includes], *flags, "-o", output, cpp, cwd=folder)


def save(name, text):
    """Writes a result file below out and returns its path for the console."""
    path = OUT / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text + "\n", encoding="utf-8")
    return path.relative_to(ROOT)

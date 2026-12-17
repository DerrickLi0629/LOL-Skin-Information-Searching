"""Run the offline catalog, C11, GDI and private-desktop checks on Windows.

Run from a terminal with MinGW-w64's gcc in PATH. Use --no-ui to skip the
desktop tests, --frames for pixel checks, or --exe to test a staged EXE.
The check programs are built in a temporary subdirectory and removed on exit.
"""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT))
from build import LIBRARIES, mingw_compiler, mingw_environment

CORE = ("search", "motion", "collection", "update", "gallery", "query_support")
GDI = ("layout", "cards", "rows", "overview", "zoom", "related", "lines")


def run(*args, env=None):
    completed = subprocess.run(
        [str(a) for a in args], cwd=ROOT, env=env, creationflags=subprocess.CREATE_NO_WINDOW,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding="utf8", errors="replace")
    if completed.stdout:
        print(completed.stdout, end="", flush=True)
    completed.check_returncode()


def check_c(directory):
    gcc = [*mingw_compiler(directory), "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-static", "-s"]
    relative = directory.relative_to(ROOT)
    env = mingw_environment(directory)
    collection = relative / "collection.o"
    run(*gcc, "-c", "collection.c", "-o", collection, env=env)
    # Linking the UI also links imports from Common Controls 6. Include the
    # actual manifest and the small color table in the memory-DC tests.
    # The 100 MB JPEG pack belongs to the app, not the test binaries.
    rc = directory / "test.rc"
    resource = relative / "test.o"
    rc.write_text('1 24 "app.manifest"\n403 RCDATA "data/gallery-colors.bin"\n', encoding="ascii")
    run("windres", "-c", "65001", "-I", ".", "-i", rc.relative_to(ROOT), "-o", resource, env=env)
    for suite in CORE + GDI:
        print(f"Checking {suite}", flush=True)
        binary = directory / f"test_{suite}.exe"
        extra = [collection, resource, *["-l" + lib for lib in LIBRARIES]] if suite in GDI else []
        run(*gcc, HERE.relative_to(ROOT) / f"test_{suite}.c", *extra,
            "-o", binary.relative_to(ROOT), env=env)
        run(binary)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, help="use an explicit build in the desktop checks")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--no-ui", action="store_true", help="skip desktop checks")
    modes.add_argument("--frames", action="store_true", help="also sample the window with Pillow")
    args = parser.parse_args()
    if sys.platform != "win32":
        parser.error("Run on Windows with MinGW-w64 available")
    if args.exe and not args.exe.is_file():
        parser.error("Test executable not found")
    run(sys.executable, "-X", "utf8", "-B", HERE / "test_catalog.py")
    with tempfile.TemporaryDirectory(prefix="skin-checks-", dir=ROOT) as path:
        check_c(Path(path))
    if not args.no_ui:
        # test_windows.py creates its own non-interactive desktop, synthetic
        # profiles and an offline environment before starting the application.
        options = ["--frames"] if args.frames else []
        if args.exe:
            options += ["--exe", args.exe.resolve()]
        run(sys.executable, "-X", "utf8", "-B", HERE / "test_windows.py", *options)
    print("All requested checks passed.")


if __name__ == "__main__":
    main()

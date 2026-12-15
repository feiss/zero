#!/usr/bin/env python3
"""Build and run the ZERO implementation test suite."""

import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TESTS = ROOT / "tests"
OUT = TESTS / "out"
MOCKS = TESTS / "c" / "mocks"
BIN_EXT = ".exe" if os.name == "nt" else ""


def run(cmd, cwd=None, timeout=60):
    print("$", " ".join(str(c) for c in cmd), flush=True)
    proc = subprocess.run(
        cmd, cwd=cwd or ROOT, text=True, capture_output=True, timeout=timeout
    )
    if proc.stdout:
        print(proc.stdout, end="")
    if proc.stderr:
        print(proc.stderr, end="", file=sys.stderr)
    return proc.returncode


def build(name, source, include_mocks=False, extra=None):
    exe = OUT / (name + BIN_EXT)
    cmd = ["gcc", "-std=gnu11", "-O0", "-Wall", "-Wextra"]
    if include_mocks:
        cmd += ["-I", str(MOCKS)]
    cmd += ["-I", str(TESTS / "c"), str(TESTS / "c" / source), "-o", str(exe)]
    if extra:
        cmd += extra
    rc = run(cmd)
    if rc != 0:
        raise RuntimeError(f"failed to build {name}")
    return exe


def expect_png(filename, size, mode, pixels):
    from PIL import Image

    path = OUT / filename
    assert path.exists(), f"{filename} was not created"
    with Image.open(path) as img:
        assert img.mode == mode, f"{filename}: mode {img.mode} != {mode}"
        assert img.size == size, f"{filename}: size {img.size} != {size}"
        for (x, y), expected in pixels.items():
            actual = img.getpixel((x, y))
            assert actual == expected, (
                f"{filename}: pixel ({x},{y}) = {actual}, expected {expected}"
            )


def test_png():
    exe = build("png_test", "png_test.c")
    rc = run([str(exe)], cwd=OUT)
    if rc != 0:
        return False

    expect_png(
        "png_rgb.png", (4, 4), "RGB",
        {
            (0, 0): (255, 0, 0), (1, 1): (255, 0, 0),
            (2, 0): (0, 255, 0), (3, 1): (0, 255, 0),
            (0, 2): (0, 0, 255), (1, 3): (0, 0, 255),
            (2, 2): (10, 20, 30), (3, 3): (10, 20, 30),
        },
    )
    expect_png(
        "png_rgba.png", (2, 2), "RGBA",
        {
            (0, 0): (100, 0, 0, 255), (1, 0): (0, 100, 0, 128),
            (0, 1): (0, 0, 100, 64), (1, 1): (10, 20, 30, 200),
        },
    )
    expect_png(
        "png_indexed.png", (2, 2), "RGBA",
        {
            (0, 0): (10, 20, 30, 255), (1, 0): (0, 0, 255, 255),
            (0, 1): (0, 255, 0, 255), (1, 1): (255, 0, 0, 255),
        },
    )
    assert not (OUT / "png_indexed_guard.png").exists(), (
        "indexed output without palette should not be written"
    )
    print("png image output validation: passed")
    return True


def test_js():
    rc = run(["node", str(TESTS / "js" / "canvas_test.js")])
    return rc == 0


def test_linuxfb():
    exe = build("linuxfb_test", "linuxfb_test.c", include_mocks=True)
    return run([str(exe)], cwd=OUT) == 0


def test_linuxx11():
    exe = build("linuxx11_test", "linuxx11_test.c", include_mocks=True)
    return run([str(exe)], cwd=OUT) == 0


def test_linuxgl():
    exe = build("linuxgl_test", "linuxgl_test.c", include_mocks=True)
    return run([str(exe)], cwd=OUT) == 0


def test_wingdi():
    exe = build("wingdi_test", "wingdi_test.c", extra=["-lgdi32", "-luser32"])
    return run([str(exe)], cwd=OUT, timeout=60) == 0


TEST_GROUPS = [
    ("png", test_png),
    ("wingdi", test_wingdi),
    ("linuxx11", test_linuxx11),
    ("linuxgl", test_linuxgl),
    ("linuxfb", test_linuxfb),
    ("js/canvas", test_js),
]


def main():
    if OUT.exists():
        shutil.rmtree(OUT)
    OUT.mkdir(parents=True)

    results = []
    for name, fn in TEST_GROUPS:
        print(f"\n=== {name} ===", flush=True)
        try:
            ok = fn()
        except Exception as exc:  # noqa: BLE001
            print(f"ERROR: {exc}", file=sys.stderr)
            ok = False
        results.append((name, ok))
        print(f"--- {name}: {'PASS' if ok else 'FAIL'}", flush=True)

    print("\n=== summary ===")
    for name, ok in results:
        print(f"{name:12s} {'PASS' if ok else 'FAIL'}")
    failed = [name for name, ok in results if not ok]
    if failed:
        print(f"\n{len(failed)} test group(s) failed: {', '.join(failed)}")
        return 1
    print("\nAll test groups passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

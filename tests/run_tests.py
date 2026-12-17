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


def test_js_webgl():
    rc = run(["node", str(TESTS / "js" / "webgl_test.js")])
    return rc == 0


def test_wingl():
    exe = build("wingl_test", "wingl_test.c",
                extra=["-lopengl32", "-lgdi32", "-luser32"])
    return run([str(exe)], cwd=OUT, timeout=60) == 0


def test_sdl2():
    exe = build("sdl2_test", "sdl2_test.c", include_mocks=True)
    return run([str(exe)], cwd=OUT) == 0


def ensure_sdl_mock():
    dll_name = "SDL2.dll" if os.name == "nt" else "libSDL2.so"
    out_dir = OUT / "sdl_mock"
    out_dir.mkdir(parents=True, exist_ok=True)
    target = out_dir / dll_name
    if not target.exists():
        rc = run([
            "gcc", "-shared", "-O2",
            str(TESTS / "sdl2_mock" / "mock_sdl2.c"), "-o", str(target)
        ])
        if rc != 0:
            raise RuntimeError("failed to build mock SDL2 library")
    return target


def test_python():
    rc = run([sys.executable, str(TESTS / "python" / "png_test.py")], cwd=OUT)
    if rc != 0:
        return False
    rc = run([sys.executable, str(TESTS / "python" / "tkinter_test.py")], cwd=OUT)
    if rc != 0:
        return False
    old = os.environ.get("ZERO_SDL2_MOCK")
    os.environ["ZERO_SDL2_MOCK"] = str(ensure_sdl_mock())
    try:
        rc = run([sys.executable, str(TESTS / "python" / "sdl_test.py")], cwd=OUT)
    finally:
        if old is None:
            os.environ.pop("ZERO_SDL2_MOCK", None)
        else:
            os.environ["ZERO_SDL2_MOCK"] = old
    return rc == 0


def test_rust_png():
    exe = OUT / ("rust_png_test" + BIN_EXT)
    rc = run([
        "rustc", "--edition", "2021", "-O",
        str(TESTS / "rust" / "png_test.rs"), "-o", str(exe)
    ], timeout=120)
    if rc != 0:
        return False
    if run([str(exe)], cwd=OUT) != 0:
        return False
    expect_png(
        "rust_png_rgb.png", (4, 4), "RGB",
        {
            (0, 0): (255, 0, 0), (3, 3): (10, 20, 30),
        },
    )
    expect_png(
        "rust_png_rgba.png", (2, 2), "RGBA",
        {
            (0, 0): (100, 0, 0, 255), (1, 0): (0, 100, 0, 128),
            (0, 1): (0, 0, 100, 64), (1, 1): (10, 20, 30, 200),
        },
    )
    expect_png(
        "rust_png_indexed.png", (2, 2), "RGBA",
        {
            (0, 0): (10, 20, 30, 255), (1, 0): (0, 0, 255, 255),
            (0, 1): (0, 255, 0, 255), (1, 1): (255, 0, 0, 255),
        },
    )
    assert not (OUT / "rust_png_guard.png").exists()
    return True


def test_rust_wingdi():
    exe = OUT / ("rust_wingdi_test" + BIN_EXT)
    rc = run([
        "rustc", "--edition", "2021", "-O",
        str(TESTS / "rust" / "wingdi_test.rs"), "-o", str(exe)
    ], timeout=120)
    if rc != 0:
        return False
    return run([str(exe)], cwd=OUT, timeout=60) == 0


def test_go():
    rc = run(["go", "test", "./png", "./wingdi"], cwd=ROOT / "src" / "go", timeout=180)
    return rc == 0


def test_csharp():
    csproj = TESTS / "csharp" / "ZeroTests" / "ZeroTests.csproj"
    build_dir = OUT / "csharp"
    rc = run([
        "dotnet", "build", str(csproj), "-c", "Release", "-o", str(build_dir)
    ], timeout=180)
    if rc != 0:
        return False
    mock_sdl = ensure_sdl_mock()
    dll_name = "SDL2.dll" if os.name == "nt" else "libSDL2.so"
    shutil.copy(mock_sdl, build_dir / dll_name)
    exe = build_dir / ("ZeroTests" + BIN_EXT)
    if run([str(exe)], cwd=OUT, timeout=60) != 0:
        return False
    expect_png(
        "cs_png_rgb.png", (4, 4), "RGB",
        {
            (0, 0): (255, 0, 0), (3, 3): (10, 20, 30),
        },
    )
    expect_png(
        "cs_png_rgba.png", (2, 2), "RGBA",
        {
            (0, 0): (100, 0, 0, 255), (1, 0): (0, 100, 0, 128),
            (0, 1): (0, 0, 100, 64), (1, 1): (10, 20, 30, 200),
        },
    )
    expect_png(
        "cs_png_indexed.png", (2, 2), "RGBA",
        {
            (0, 0): (10, 20, 30, 255), (1, 0): (0, 0, 255, 255),
            (0, 1): (0, 255, 0, 255), (1, 1): (255, 0, 0, 255),
        },
    )
    assert not (OUT / "cs_png_guard.png").exists()
    return True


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


def test_rust_sdl2():
    rmeta = OUT / "rust_sdl2.rmeta"
    rc = run([
        "rustc", "--edition", "2021", "--crate-type", "lib", "--emit=metadata",
        str(ROOT / "src" / "rust" / "sdl2" / "zero.rs"), "-o", str(rmeta)
    ], timeout=120)
    return rc == 0


def test_objc_sdl2():
    clang = shutil.which("clang")
    if not clang:
        print("objc/sdl2: clang not found, skipping syntax check")
        return True
    mocks = TESTS / "c" / "mocks"
    files = [
        ROOT / "src" / "objc" / "sdl2" / "zero.m",
        ROOT / "src" / "objc" / "sdl2" / "examples" / "main.m",
    ]
    for source in files:
        rc = run([
            clang, "-x", "objective-c", "-fsyntax-only",
            "-I", str(mocks), "-Wall", "-Wextra", str(source)
        ])
        if rc != 0:
            return False
    print("objc/sdl2 syntax check: passed")
    return True


def test_objc_macos():
    clang = shutil.which("clang")
    if not clang:
        print("objc/macos: clang not found, skipping syntax check")
        return True
    mocks = TESTS / "objc" / "mocks"
    files = [
        ROOT / "src" / "objc" / "macos" / "zero.m",
        ROOT / "src" / "objc" / "macos" / "examples" / "rgb.m",
        ROOT / "src" / "objc" / "macos" / "examples" / "paint.m",
    ]
    for source in files:
        rc = run([
            clang, "-x", "objective-c", "-fsyntax-only", "-fobjc-arc",
            "-fobjc-runtime=gnustep-2.0", "-I", str(mocks),
            "-Wall", "-Wextra", str(source)
        ])
        if rc != 0:
            return False
    print("objc/macos syntax check: passed")
    return True


def test_swift_cocoa():
    swiftc = shutil.which("swiftc")
    if not swiftc:
        print("swift/cocoa: swiftc not found, skipping compile check")
        return True
    zero_swift = ROOT / "src" / "swift" / "cocoa" / "zero.swift"
    rc = run([swiftc, "-typecheck", str(zero_swift)], timeout=120)
    if rc != 0:
        return False
    examples = [
        ROOT / "src" / "swift" / "cocoa" / "examples" / "rgb" / "rgb.swift",
        ROOT / "src" / "swift" / "cocoa" / "examples" / "paint" / "paint.swift",
    ]
    for example in examples:
        rc = run([swiftc, "-typecheck", str(zero_swift), str(example)], timeout=120)
        if rc != 0:
            return False
    print("swift/cocoa typecheck: passed")
    return True


def test_web():
    for script in ("i18n.js", "catalog.js", "app.js"):
        rc = run(["node", "--check", str(ROOT / "web" / script)])
        if rc != 0:
            return False
    rc = run(["node", str(TESTS / "web" / "site_test.js")])
    return rc == 0


def test_cpp_png():
    exe = OUT / ("cpp_png_test" + BIN_EXT)
    rc = run([
        "g++", "-std=c++17", "-O2", "-I", str(TESTS / "c"),
        str(TESTS / "cpp" / "png_test.cpp"), "-o", str(exe)
    ], timeout=120)
    if rc != 0:
        return False
    if run([str(exe)], cwd=OUT) != 0:
        return False
    expect_png(
        "cpp_png_rgb.png", (4, 4), "RGB",
        {
            (0, 0): (255, 0, 0), (3, 3): (10, 20, 30),
        },
    )
    expect_png(
        "cpp_png_rgba.png", (2, 2), "RGBA",
        {
            (0, 0): (100, 0, 0, 255), (1, 0): (0, 100, 0, 128),
            (0, 1): (0, 0, 100, 64), (1, 1): (10, 20, 30, 200),
        },
    )
    expect_png(
        "cpp_png_indexed.png", (2, 2), "RGBA",
        {
            (0, 0): (10, 20, 30, 255), (1, 0): (0, 0, 255, 255),
            (0, 1): (0, 255, 0, 255), (1, 1): (255, 0, 0, 255),
        },
    )
    assert not (OUT / "cpp_png_guard.png").exists()
    return True


def test_cpp_opengl():
    exe = OUT / ("cpp_opengl_test" + BIN_EXT)
    rc = run([
        "g++", "-std=c++17", "-O2", "-I", str(TESTS / "c"),
        "-I", str(MOCKS), str(TESTS / "cpp" / "opengl_test.cpp"),
        "-o", str(exe)
    ], timeout=120)
    if rc != 0:
        return False
    return run([str(exe)], cwd=OUT) == 0


def test_cpp_vulkan():
    vk_root = None
    sdk = os.environ.get("VULKAN_SDK")
    if sdk and (Path(sdk) / "Include" / "vulkan" / "vulkan.h").exists():
        vk_root = Path(sdk) / "Include"
    glfw_include = Path("C:/libs/glfw/include")
    if vk_root is None or not (glfw_include / "GLFW" / "glfw3.h").exists():
        print("cpp/vulkan: Vulkan/GLFW headers not found, skipping compile check")
        return True
    rc = run([
        "g++", "-std=c++17", "-fsyntax-only", "-I", str(glfw_include),
        "-I", str(vk_root), str(ROOT / "src" / "cpp" / "vulkan" / "examples" / "main.cpp")
    ], timeout=120)
    return rc == 0


def test_cpp_sdl2():
    exe = OUT / ("cpp_sdl2_test" + BIN_EXT)
    rc = run([
        "g++", "-std=c++17", "-O2", "-I", str(TESTS / "c"),
        "-I", str(MOCKS), str(TESTS / "cpp" / "sdl2_test.cpp"),
        "-o", str(exe)
    ], timeout=120)
    if rc != 0:
        return False
    return run([str(exe)], cwd=OUT) == 0


def test_typescript_png():
    tsc = shutil.which("tsc")
    node = shutil.which("node")
    if not tsc or not node:
        print("typescript/png: tsc or node not found, skipping")
        return True
    build_dir = OUT / "ts_build"
    build_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy(ROOT / "src" / "typescript" / "png" / "zero.ts", build_dir / "zero.ts")
    shutil.copy(TESTS / "typescript" / "png_test.ts", build_dir / "png_test.ts")
    rc = run([
        tsc, "zero.ts", "png_test.ts", "--target", "ES2020",
        "--module", "commonjs", "--outDir", "dist", "--skipLibCheck"
    ], cwd=build_dir, timeout=120)
    if rc != 0:
        return False
    if run([node, str(build_dir / "dist" / "png_test.js")], cwd=OUT) != 0:
        return False
    expect_png(
        "ts_png_rgb.png", (4, 4), "RGB",
        {
            (0, 0): (255, 0, 0), (3, 3): (10, 20, 30),
        },
    )
    expect_png(
        "ts_png_rgba.png", (2, 2), "RGBA",
        {
            (0, 0): (100, 0, 0, 255), (1, 0): (0, 100, 0, 128),
            (0, 1): (0, 0, 100, 64), (1, 1): (10, 20, 30, 200),
        },
    )
    expect_png(
        "ts_png_indexed.png", (2, 2), "RGBA",
        {
            (0, 0): (10, 20, 30, 255), (1, 0): (0, 0, 255, 255),
            (0, 1): (0, 255, 0, 255), (1, 1): (255, 0, 0, 255),
        },
    )
    assert not (OUT / "ts_png_guard.png").exists()
    return True


def test_asm_png():
    nasm = shutil.which("nasm")
    if not nasm:
        print("asm/png: nasm not found, skipping")
        return True
    build_dir = OUT / "asm_build"
    build_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy(ROOT / "src" / "asm" / "x64-windows" / "zero.asm", build_dir / "zero.asm")
    shutil.copy(TESTS / "asm" / "png_test.asm", build_dir / "main.asm")
    for src, obj in (("zero.asm", "zero.obj"), ("main.asm", "main.obj")):
        rc = run([nasm, "-f", "win64", src, "-o", obj], cwd=build_dir)
        if rc != 0:
            return False
    exe = build_dir / ("asm_png_test" + BIN_EXT)
    rc = run(["gcc", "main.obj", "zero.obj", "-o", str(exe)], cwd=build_dir)
    if rc != 0:
        return False
    if run([str(exe)], cwd=OUT) != 0:
        return False
    expect_png(
        "asm_png_rgb.png", (4, 4), "RGB",
        {
            (0, 0): (255, 0, 0), (3, 3): (10, 20, 30),
        },
    )
    expect_png(
        "asm_png_rgba.png", (2, 2), "RGBA",
        {
            (0, 0): (100, 0, 0, 255), (1, 0): (0, 100, 0, 128),
            (0, 1): (0, 0, 100, 64), (1, 1): (10, 20, 30, 200),
        },
    )
    expect_png(
        "asm_png_indexed.png", (2, 2), "RGBA",
        {
            (0, 0): (10, 20, 30, 255), (1, 0): (0, 0, 255, 255),
            (0, 1): (0, 255, 0, 255), (1, 1): (255, 0, 0, 255),
        },
    )
    assert not (OUT / "asm_png_guard.png").exists()
    return True


TEST_GROUPS = [
    ("png", test_png),
    ("wingdi", test_wingdi),
    ("linuxx11", test_linuxx11),
    ("linuxgl", test_linuxgl),
    ("linuxfb", test_linuxfb),
    ("js/canvas", test_js),
    ("js/webgl", test_js_webgl),
    ("c/wingl", test_wingl),
    ("c/sdl2", test_sdl2),
    ("python", test_python),
    ("rust/png", test_rust_png),
    ("rust/wingdi", test_rust_wingdi),
    ("rust/sdl2", test_rust_sdl2),
    ("go", test_go),
    ("csharp", test_csharp),
    ("objc/macos", test_objc_macos),
    ("objc/sdl2", test_objc_sdl2),
    ("swift/cocoa", test_swift_cocoa),
    ("cpp/png", test_cpp_png),
    ("cpp/opengl", test_cpp_opengl),
    ("cpp/vulkan", test_cpp_vulkan),
    ("cpp/sdl2", test_cpp_sdl2),
    ("typescript/png", test_typescript_png),
    ("asm/png", test_asm_png),
    ("web", test_web),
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

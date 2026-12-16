# Tests

Run the whole suite from the repository root:

```sh
python tests/run_tests.py
```

The runner builds and runs one test group per implementation:

| Group | What it verifies |
|---|---|
| `png` | RGB/RGBA pixel output, scaling, indexed palette conversion/reuse, palette guard, color macros, title truncation |
| `wingdi` | Actual GDI window pixel output for RGB/RGBA/indexed modes + palette reuse, scaling, and keyboard/mouse/enter/leave/resize events |
| `linuxx11` | Mocked X11 rendering (`XPutImage` target, scale), image uploads, and key/button/motion/enter/leave/resize/close events |
| `linuxgl` | Mocked OpenGL/GLFW texture uploads for RGBA/RGB/indexed modes, palette reuse, and key/cursor/button events |
| `linuxfb` | Mocked framebuffer output for 32/24/16bpp with padded row stride, indexed palette conversion/reuse, and cleanup |
| `js/canvas` | Mocked DOM/canvas rendering (RGB + indexed odd dimensions), palette reuse, mouse/keyboard/resize events, listener cleanup |
| `js/webgl` | Mocked WebGL shader/texture/draw pipeline for RGB/RGBA/indexed modes, palette reuse, events and cleanup |
| `c/wingl` | Real Win32 OpenGL window readback via `glReadPixels` for RGB/RGBA/indexed modes + palette reuse, and events |
| `c/sdl2` | Mocked SDL2 renderer/texture pipeline, indexed palette reuse, and key/mouse/window/quit events |
| `python` | Pure-stdlib PNG output validated with Pillow and mocked Tkinter window rendering/events |
| `rust/png` | Rust stdlib PNG encoder output validated with Pillow, palette guard/reuse |
| `rust/wingdi` | Real Win32 GDI window pixels and events via Rust FFI |
| `go` | Go stdlib PNG output validated by decoding with `image/png`, and real Win32 GDI pixels/events |
| `csharp` | .NET BCL PNG output validated with Pillow, and WinForms rendering/events |
| `objc/macos` | Objective-C/Cocoa backend and examples syntax-checked against mock Cocoa headers with clang/ARC |
| `swift/cocoa` | Typechecked with `swiftc` when available; skipped if no Swift toolchain is installed |

The Linux and SDL2 implementation tests use stub headers and mock API calls in `tests/c/mocks/`, so they can run on Windows without X11, OpenGL, SDL2, or a framebuffer device. `png` outputs are validated with Pillow (`PIL`) and JS tests use Node.js. `wingdi`, `wingl`, `rust/wingdi`, `go`, and `csharp` WinForms tests run against real Win32 windows. The native macOS backends require macOS to run; this environment syntax-checks Objective-C with mocked Cocoa headers and skips Swift compilation if `swiftc` is unavailable.

Generated files and binaries go to `tests/out/`.

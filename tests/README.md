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

The Linux implementation tests use stub headers and mock API calls in `tests/c/mocks/`, so they can run on Windows without X11, OpenGL, or a framebuffer device. `png` is validated with Pillow (`PIL`) and `js/canvas` uses Node.js; `wingdi` runs against a real Win32 window.

Generated files and binaries go to `tests/out/`.

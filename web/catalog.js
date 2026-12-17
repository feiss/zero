(function (global) {
  'use strict';

  const REPO = { owner: 'feiss', repo: 'zero', branch: 'master' };
  const RAW_BASE = `https://raw.githubusercontent.com/${REPO.owner}/${REPO.repo}/${REPO.branch}/`;
  const BLOB_BASE = `https://github.com/${REPO.owner}/${REPO.repo}/blob/${REPO.branch}/`;

  const OS_LIST = [
    { id: 'windows', name: 'Windows', shell: 'PowerShell / cmd' },
    { id: 'linux', name: 'Linux', shell: 'shell' },
    { id: 'macos', name: 'macOS', shell: 'zsh' }
  ];

  const LANGUAGES = [
    { id: 'c', name: 'C' },
    { id: 'javascript', name: 'JavaScript' },
    { id: 'rust', name: 'Rust' },
    { id: 'go', name: 'Go' },
    { id: 'python', name: 'Python' },
    { id: 'csharp', name: 'C#' },
    { id: 'objective-c', name: 'Objective-C' },
    { id: 'swift', name: 'Swift' },
    { id: 'cpp', name: 'C++' },
    { id: 'typescript', name: 'TypeScript' },
    { id: 'java', name: 'Java' },
    { id: 'zig', name: 'Zig' },
    { id: 'lua', name: 'Lua' },
    { id: 'v', name: 'V' },
    { id: 'kotlin', name: 'Kotlin' },
    { id: 'asm', name: 'Assembly' },
    { id: 'jai', name: 'Jai' }
  ];

  const C_TOOLCHAIN = {
    windows: {
      requirements: ['A C compiler: MinGW-w64 GCC (recommended) or Clang for Windows'],
      install: ['# In an MSYS2 MINGW64 shell (https://www.msys2.org/):', 'pacman -S mingw-w64-x86_64-gcc']
    },
    linux: {
      requirements: ['GCC or Clang and standard build tools'],
      install: ['sudo apt install build-essential   # Debian / Ubuntu']
    },
    macos: {
      requirements: ['Xcode Command Line Tools (provides clang)'],
      install: ['xcode-select --install']
    }
  };

  function cGuide(os, commands, extraReq, extraInstall, note) {
    const base = C_TOOLCHAIN[os];
    return {
      requirements: base.requirements.concat(extraReq || []),
      install: base.install.concat(extraInstall || []),
      commands: commands,
      note: note || ''
    };
  }

  function cGuideAll(commandsByOs, extraReqByOs, extraInstallByOs, note) {
    const guide = {};
    for (const os of ['windows', 'linux', 'macos']) {
      extraReqByOs = extraReqByOs || {};
      extraInstallByOs = extraInstallByOs || {};
      guide[os] = cGuide(os, commandsByOs[os], extraReqByOs[os], extraInstallByOs[os], note);
    }
    return guide;
  }

  function webGuide(isWebGL) {
    const label = isWebGL ? 'with WebGL enabled' : '';
    const req = ['A modern web browser' + (label ? ' ' + label : '')];
    const note = 'Open index.html directly in your browser, or serve the folder over HTTP and open http://localhost:8000. No compiler is needed.';
    return {
      windows: {
        requirements: req.concat(['No compiler or build tools required']),
        install: [],
        commands: ['# No build step required', 'python -m http.server 8000'],
        note: note
      },
      linux: {
        requirements: req.concat(['No compiler or build tools required']),
        install: [],
        commands: ['# No build step required', 'python3 -m http.server 8000'],
        note: note
      },
      macos: {
        requirements: req.concat(['No compiler or build tools required']),
        install: [],
        commands: ['# No build step required', 'python3 -m http.server 8000'],
        note: note
      }
    };
  }

  const C_PNG_CODE = String.raw`#include "zero.h"

int main(void) {
  unsigned char fb[320 * 200 * 3];
  for (int y = 0; y < 200; y++) {
    for (int x = 0; x < 320; x++) {
      int i = (y * 320 + x) * 3;
      fb[i + 0] = (unsigned char)(x * 255 / 319);
      fb[i + 1] = (unsigned char)(y * 255 / 199);
      fb[i + 2] = 64;
    }
  }

  zero_open("gradient.png", 320, 200, 3, 1);
  int ok = zero_update(fb, NULL);
  zero_close();
  return ok ? 0 : 1;
}`;

  const C_WINDOW_CODE = String.raw`#include "zero.h"

static int running = 1;

static void on_event(int type, int p1, int p2) {
  (void)p1;
  (void)p2;
  if (type == KEY_DOWN || type == MOUSE_UP) running = 0;
}

int main(void) {
  static unsigned char fb[320 * 200 * 4];
  for (int y = 0; y < 200; y++) {
    for (int x = 0; x < 320; x++) {
      int i = (y * 320 + x) * 4;
      fb[i + 0] = (unsigned char)(x * 255 / 319);
      fb[i + 1] = (unsigned char)(y * 255 / 199);
      fb[i + 2] = 64;
      fb[i + 3] = 255;
    }
  }

  zero_open("Zero demo", 320, 200, 4, 2);
  zero_events(on_event);
  while (running) {
    if (!zero_update(fb, NULL)) break;
  }
  zero_close();
  return 0;
}`;

  const C_SDL2_CODE = String.raw`#define SDL_MAIN_HANDLED
` + C_WINDOW_CODE;

  const C_X11_CODE = String.raw`#include "zero.h"

static int running = 1;

static void on_event(int type, int p1, int p2) {
  (void)p1;
  (void)p2;
  if (type == KEY_DOWN || type == MOUSE_UP) running = 0;
}

int main(void) {
  unsigned char *fb = zero_open("Zero demo", 320, 200, 4, 2);
  if (!fb) return 1;
  unsigned char *p = fb;
  for (int y = 0; y < 200; y++) {
    for (int x = 0; x < 320; x++) {
      p[0] = (unsigned char)(x * 255 / 319);
      p[1] = (unsigned char)(y * 255 / 199);
      p[2] = 64;
      p[3] = 255;
      p += 4;
    }
  }

  zero_events(on_event);
  while (running) {
    if (!zero_update(fb, NULL)) break;
  }
  zero_close();
  return 0;
}`;

  const C_LINUXFB_CODE = String.raw`#include "zero.h"
#include <unistd.h>

int main(void) {
  int w, h, d, line;
  zero_open(NULL, &w, &h, &d, 1, &line);

  unsigned char *fb = (unsigned char *)malloc((size_t)w * h * 4);
  unsigned char *p = fb;
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      p[0] = (unsigned char)(x * 255 / (w - 1));
      p[1] = (unsigned char)(y * 255 / (h - 1));
      p[2] = 64;
      p[3] = 255;
      p += 4;
    }
  }

  // Framebuffer backends have no window events; run for about 5 seconds.
  for (int frame = 0; frame < 300; frame++) {
    zero_update(fb, NULL);
    usleep(16000);
  }
  free(fb);
  zero_close();
  return 0;
}`;

  const WEB_CODE = String.raw`<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>Zero demo</title>
</head>
<body>
  <div id="app"></div>
  <script src="zero.js"></script>
  <script>
    const fb = zero_open('#app', 320, 200, 3, 2);
    for (let y = 0; y < 200; y++) {
      for (let x = 0; x < 320; x++) {
        const i = (y * 320 + x) * 3;
        fb.data[i + 0] = Math.floor(x * 255 / 319);
        fb.data[i + 1] = Math.floor(y * 255 / 199);
        fb.data[i + 2] = 64;
      }
    }
    zero_update(fb);
  </script>
</body>
</html>`;

  const RUST_PNG_CODE = String.raw`#[path = "zero.rs"]
mod zero;

fn main() {
    let w = 320usize;
    let h = 200usize;
    let mut fb = vec![0u8; w * h * 3];
    for y in 0..h {
        for x in 0..w {
            let i = (y * w + x) * 3;
            fb[i] = (x * 255 / (w - 1)) as u8;
            fb[i + 1] = (y * 255 / (h - 1)) as u8;
            fb[i + 2] = 64;
        }
    }

    zero::zero_open("gradient.png", w as i32, h as i32, 3, 1);
    zero::zero_update(&fb, None);
    zero::zero_close();
}`;

  const RUST_WINGDI_CODE = String.raw`#[path = "zero.rs"]
mod zero;

use std::sync::atomic::{AtomicBool, Ordering};

static RUNNING: AtomicBool = AtomicBool::new(true);

fn on_event(event_type: i32, _p1: i32, _p2: i32) {
    if event_type == zero::KEY_DOWN || event_type == zero::MOUSE_UP {
        RUNNING.store(false, Ordering::Relaxed);
    }
}

fn main() {
    let w = 320usize;
    let h = 200usize;
    let mut fb = vec![0u8; w * h * 4];
    for y in 0..h {
        for x in 0..w {
            let i = (y * w + x) * 4;
            fb[i] = (x * 255 / (w - 1)) as u8;
            fb[i + 1] = (y * 255 / (h - 1)) as u8;
            fb[i + 2] = 64;
            fb[i + 3] = 255;
        }
    }

    zero::zero_open("Zero demo", w as i32, h as i32, 4, 2);
    zero::zero_events(Some(on_event));
    while RUNNING.load(Ordering::Relaxed) {
        if !zero::zero_update(&fb, None) {
            break;
        }
    }
    zero::zero_close();
}`;

  const GO_PNG_CODE = String.raw`package main

import zero "myapp/zero"

func main() {
	const w, h = 320, 200
	fb := make([]byte, w*h*3)
	for y := 0; y < h; y++ {
		for x := 0; x < w; x++ {
			i := (y*w + x) * 3
			fb[i+0] = byte(x * 255 / (w - 1))
			fb[i+1] = byte(y * 255 / (h - 1))
			fb[i+2] = 64
		}
	}
	zero.Open("gradient.png", w, h, 3, 1)
	zero.Update(fb, nil)
	zero.Close()
}`;

  const GO_WINGDI_CODE = String.raw`package main

import zero "myapp/zero"

func main() {
	const w, h = 320, 200
	fb := make([]byte, w*h*4)
	for y := 0; y < h; y++ {
		for x := 0; x < w; x++ {
			i := (y*w + x) * 4
			fb[i+0] = byte(x * 255 / (w - 1))
			fb[i+1] = byte(y * 255 / (h - 1))
			fb[i+2] = 64
			fb[i+3] = 255
		}
	}

	running := true
	zero.Open("Zero demo", w, h, 4, 2)
	zero.Events(func(eventType, _p1, _p2 int) {
		if eventType == zero.KeyDown || eventType == zero.MouseUp {
			running = false
		}
	})
	for running {
		if !zero.Update(fb, nil) {
			break
		}
	}
	zero.Close()
}`;

  const PYTHON_PNG_CODE = String.raw`import zero

w, h = 320, 200
fb = bytearray(w * h * 3)
for y in range(h):
    for x in range(w):
        i = (y * w + x) * 3
        fb[i + 0] = x * 255 // (w - 1)
        fb[i + 1] = y * 255 // (h - 1)
        fb[i + 2] = 64

zero.zero_open("gradient.png", w, h, 3, 1)
zero.zero_update(fb)
zero.zero_close()`;

  const PYTHON_TK_CODE = String.raw`import zero

w, h = 320, 200
fb = bytearray(w * h * 3)
for y in range(h):
    for x in range(w):
        i = (y * w + x) * 3
        fb[i + 0] = x * 255 // (w - 1)
        fb[i + 1] = y * 255 // (h - 1)
        fb[i + 2] = 64

state = {"running": True}
zero.zero_open("Zero demo", w, h, 3, 2)
zero.zero_events(lambda t, p1, p2: state.update(running=False)
                 if t in (zero.KEY_DOWN, zero.MOUSE_UP) else None)
while state["running"]:
    if not zero.zero_update(fb):
        break
zero.zero_close()`;

  const CSHARP_PNG_CODE = String.raw`using System;
using PngZero = Zero.Png.Zero;

internal static class Program
{
    private static void Main()
    {
        const int w = 320, h = 200;
        byte[] fb = new byte[w * h * 3];
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                int i = (y * w + x) * 3;
                fb[i + 0] = (byte)(x * 255 / (w - 1));
                fb[i + 1] = (byte)(y * 255 / (h - 1));
                fb[i + 2] = 64;
            }
        }

        PngZero.Open("gradient.png", w, h, 3, 1);
        PngZero.Update(fb);
        PngZero.Close();
    }
}`;

  const CSHARP_WINFORMS_CODE = String.raw`using System;
using FormZero = Zero.WinForms.Zero;

internal static class Program
{
    private static bool running = true;

    private static void OnEvent(int type, int p1, int p2)
    {
        if (type == FormZero.KeyDown || type == FormZero.MouseUp)
            running = false;
    }

    [STAThread]
    private static void Main()
    {
        const int w = 320, h = 200;
        byte[] fb = new byte[w * h * 4];
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                int i = (y * w + x) * 4;
                fb[i + 0] = (byte)(x * 255 / (w - 1));
                fb[i + 1] = (byte)(y * 255 / (h - 1));
                fb[i + 2] = 64;
                fb[i + 3] = 255;
            }
        }

        FormZero.Open("Zero demo", w, h, 4, 2);
        FormZero.Events(OnEvent);
        while (running)
        {
            if (!FormZero.Update(fb)) break;
        }
        FormZero.Close();
    }
}`;

  const OBJC_CODE = String.raw`#include "zero.m"

static int running = 1;

static void on_event(int type, int p1, int p2) {
  (void)p1;
  (void)p2;
  if (type == KEY_DOWN || type == MOUSE_UP) running = 0;
}

int main(void) {
  static unsigned char fb[320 * 200 * 4];
  for (int y = 0; y < 200; y++) {
    for (int x = 0; x < 320; x++) {
      int i = (y * 320 + x) * 4;
      fb[i + 0] = (unsigned char)(x * 255 / 319);
      fb[i + 1] = (unsigned char)(y * 255 / 199);
      fb[i + 2] = 64;
      fb[i + 3] = 255;
    }
  }

  zero_open("Zero demo", 320, 200, 4, 2);
  zero_events(on_event);
  while (running) {
    if (!zero_update(fb, NULL)) break;
  }
  zero_close();
  return 0;
}`;

  const SWIFT_CODE = String.raw`import Foundation

final class AppState {
    var running = true
}

@main
struct Demo {
    @MainActor
    static func main() {
        let w = 320
        let h = 200
        var fb = [UInt8](repeating: 0, count: w * h * 4)
        for y in 0..<h {
            for x in 0..<w {
                let i = (y * w + x) * 4
                fb[i + 0] = UInt8(x * 255 / (w - 1))
                fb[i + 1] = UInt8(y * 255 / (h - 1))
                fb[i + 2] = 64
                fb[i + 3] = 255
            }
        }

        let state = AppState()
        Zero.open("Zero demo", w, h, 4, 2)
        Zero.events { type, _, _ in
            if type == Zero.KEY_DOWN || type == Zero.MOUSE_UP {
                state.running = false
            }
        }
        while state.running {
            if !Zero.update(fb) { break }
        }
        Zero.close()
    }
}`;

  const CPP_PNG_CODE = String.raw`#include "zero.hpp"

int main() {
  const int w = 320;
  const int h = 200;
  static unsigned char fb[w * h * 3];
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      int i = (y * w + x) * 3;
      fb[i + 0] = (unsigned char)(x * 255 / (w - 1));
      fb[i + 1] = (unsigned char)(y * 255 / (h - 1));
      fb[i + 2] = 64;
    }
  }
  zero_open("gradient.png", w, h, 3, 1);
  zero_update(fb);
  zero_close();
  return 0;
}`;

  const TYPESCRIPT_PNG_CODE = String.raw`import * as zero from "./zero";

const w = 320;
const h = 200;
const fb = new Uint8Array(w * h * 3);
for (let y = 0; y < h; y++) {
  for (let x = 0; x < w; x++) {
    const i = (y * w + x) * 3;
    fb[i + 0] = Math.floor(x * 255 / (w - 1));
    fb[i + 1] = Math.floor(y * 255 / (h - 1));
    fb[i + 2] = 64;
  }
}
zero.zero_open("gradient.png", w, h, 3, 1);
zero.zero_update(fb);
zero.zero_close();`;

  const JAVA_PNG_CODE = String.raw`public class Main {
    public static void main(String[] args) {
        int w = 320;
        int h = 200;
        byte[] fb = new byte[w * h * 3];
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int i = (y * w + x) * 3;
                fb[i + 0] = (byte) (x * 255 / (w - 1));
                fb[i + 1] = (byte) (y * 255 / (h - 1));
                fb[i + 2] = 64;
            }
        }
        zero.zero_open("gradient.png", w, h, 3, 1);
        zero.zero_update(fb, null);
        zero.zero_close();
    }
}`;

  const ZIG_PNG_CODE = String.raw`const std = @import("std");
const zero = @import("zero.zig");

pub fn main() !void {
    const allocator = std.heap.page_allocator;
    const w: usize = 320;
    const h: usize = 200;
    const fb = try allocator.alloc(u8, w * h * 3);
    defer allocator.free(fb);
    for (0..h) |y| {
        for (0..w) |x| {
            const i = (y * w + x) * 3;
            fb[i + 0] = @intCast((x * 255) / (w - 1));
            fb[i + 1] = @intCast((y * 255) / (h - 1));
            fb[i + 2] = 64;
        }
    }
    zero.zero_open("gradient.png", @intCast(w), @intCast(h), 3, 1);
    _ = zero.zero_update(fb, null);
    zero.zero_close();
}`;

  const LUA_LOVE_CODE = String.raw`local zero = require("zero")

local w, h = 320, 200
local fb
local running = true

function love.load()
    fb = zero.zero_open("Zero demo", w, h, 3, 2)
    for y = 0, h - 1 do
        for x = 0, w - 1 do
            local i = (y * w + x) * 3
            fb.data[i + 1] = math.floor(x * 255 / (w - 1))
            fb.data[i + 2] = math.floor(y * 255 / (h - 1))
            fb.data[i + 3] = 64
        end
    end
    zero.zero_events(function(eventType, p1, p2)
        if eventType == zero.KEY_DOWN or eventType == zero.MOUSE_UP then
            running = false
        end
    end)
end

function love.update(dt)
    if not running then
        love.event.quit()
    end
end

function love.draw()
    if running then
        zero.zero_update(fb)
    end
end

function love.quit()
    zero.zero_close()
end`;

  const V_PNG_CODE = String.raw`fn main() {
	w := 320
	h := 200
	mut fb := []u8{len: w * h * 3, init: 0}
	for y := 0; y < h; y++ {
		for x := 0; x < w; x++ {
			i := (y * w + x) * 3
			fb[i + 0] = u8(x * 255 / (w - 1))
			fb[i + 1] = u8(y * 255 / (h - 1))
			fb[i + 2] = 64
		}
	}
	zero_open('gradient.png', w, h, 3, 1)
	zero_update(fb, []u8{})
	zero_close()
}`;

  const KOTLIN_PNG_CODE = String.raw`fun main() {
    val w = 320
    val h = 200
    val fb = ByteArray(w * h * 3)
    for (y in 0 until h) {
        for (x in 0 until w) {
            val i = (y * w + x) * 3
            fb[i + 0] = (x * 255 / (w - 1)).toByte()
            fb[i + 1] = (y * 255 / (h - 1)).toByte()
            fb[i + 2] = 64.toByte()
        }
    }
    Zero.zero_open("gradient.png", w, h, 3, 1)
    Zero.zero_update(fb)
    Zero.zero_close()
}`;

  const ASM_PNG_CODE = String.raw`; Basic ZERO x86-64 Windows assembly PNG example.
; Build in a folder containing zero.asm and main.asm:
;   nasm -f win64 zero.asm
;   nasm -f win64 main.asm
;   gcc main.obj zero.obj -o main.exe
;   .\main.exe

bits 64
default rel

extern zero_open
extern zero_update
extern zero_close

global main

section .data
title: db "gradient.png", 0

section .bss
fb: resb 320 * 200 * 3

section .text
main:
    sub rsp, 40

    xor r8d, r8d                 ; y
.y_loop:
    cmp r8d, 200
    jge .done
    xor r9d, r9d                 ; x
.x_loop:
    cmp r9d, 320
    jge .y_done

    mov eax, r9d
    imul eax, 255
    xor edx, edx
    mov ecx, 319
    div ecx
    mov r11d, eax

    mov eax, r8d
    imul eax, 255
    xor edx, edx
    mov ecx, 199
    div ecx

    mov r10d, r8d
    imul r10d, 320
    add r10d, r9d
    imul r10d, 3
    lea rdx, [fb]
    add rdx, r10
    mov [rdx], r11b
    mov [rdx+1], al
    mov byte [rdx+2], 64

    inc r9d
    jmp .x_loop
.y_done:
    inc r8d
    jmp .y_loop

.done:
    lea rcx, [title]
    mov edx, 320
    mov r8d, 200
    mov r9d, 3
    mov dword [rsp+32], 1
    call zero_open

    lea rcx, [fb]
    xor edx, edx
    call zero_update

    call zero_close
    xor eax, eax
    add rsp, 40
    ret`;

  const JAI_PNG_CODE = String.raw`#import "Basic";

main :: () {
    w := 320;
    h := 200;
    fb: [..] u8;
    array_reserve(*fb, w * h * 3);
    for i: 0..w * h * 3 - 1 {
        array_add(*fb, cast(u8) 0);
    }
    for y: 0..h - 1 {
        for x: 0..w - 1 {
            i := (y * w + x) * 3;
            fb[i + 0] = cast(u8) (x * 255 / (w - 1));
            fb[i + 1] = cast(u8) (y * 255 / (h - 1));
            fb[i + 2] = 64;
        }
    }
    pal: [..] u8;
    zero_open("gradient.png", w, h, 3, 1);
    zero_update(fb, pal);
    zero_close();
}`;

  const CPP_SDL2_CODE = String.raw`#include "zero.hpp"

static int running = 1;

static void on_event(int type, int p1, int p2) {
  (void)p1;
  (void)p2;
  if (type == KEY_DOWN || type == MOUSE_UP) running = 0;
}

int main() {
  const int w = 320;
  const int h = 200;
  static unsigned char fb[w * h * 4];
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      int i = (y * w + x) * 4;
      fb[i + 0] = (unsigned char)(x * 255 / (w - 1));
      fb[i + 1] = (unsigned char)(y * 255 / (h - 1));
      fb[i + 2] = 64;
      fb[i + 3] = 255;
    }
  }
  zero_open("Zero demo", w, h, 4, 2);
  zero_events(on_event);
  while (running) {
    if (!zero_update(fb)) break;
  }
  zero_close();
  return 0;
}`;

  const ZIG_SDL2_CODE = String.raw`const std = @import("std");
const zero = @import("zero.zig");

var running: bool = true;

fn on_event(event_type: i32, _p1: i32, _p2: i32) void {
    if (event_type == zero.KEY_DOWN or event_type == zero.MOUSE_UP) {
        running = false;
    }
}

pub fn main() !void {
    const allocator = std.heap.page_allocator;
    const w: usize = 320;
    const h: usize = 200;
    const fb = try allocator.alloc(u8, w * h * 4);
    defer allocator.free(fb);
    for (0..h) |y| {
        for (0..w) |x| {
            const i = (y * w + x) * 4;
            fb[i + 0] = @intCast((x * 255) / (w - 1));
            fb[i + 1] = @intCast((y * 255) / (h - 1));
            fb[i + 2] = 64;
            fb[i + 3] = 255;
        }
    }
    zero.zero_open("Zero demo", @intCast(w), @intCast(h), 4, 2);
    zero.zero_events(on_event);
    while (running) {
        if (!zero.zero_update(fb, null)) break;
    }
    zero.zero_close();
}`;

  const PYTHON_SDL2_CODE = String.raw`import zero

w, h = 320, 200
fb = bytearray(w * h * 4)
for y in range(h):
    for x in range(w):
        i = (y * w + x) * 4
        fb[i + 0] = x * 255 // (w - 1)
        fb[i + 1] = y * 255 // (h - 1)
        fb[i + 2] = 64
        fb[i + 3] = 255

state = {"running": True}
zero.zero_open("Zero SDL2 demo", w, h, 4, 2)
zero.zero_events(lambda t, p1, p2: state.update(running=False)
                 if t in (zero.KEY_DOWN, zero.MOUSE_UP) else None)
while state["running"]:
    if not zero.zero_update(fb):
        break
zero.zero_close()`;

  const CSHARP_SDL2_CODE = String.raw`using System;
using SdlZero = Zero.Sdl2.Zero;

internal static class Program
{
    private static bool running = true;

    private static void OnEvent(int type, int p1, int p2)
    {
        if (type == SdlZero.KeyDown || type == SdlZero.MouseUp)
            running = false;
    }

    private static void Main()
    {
        const int w = 320, h = 200;
        byte[] fb = new byte[w * h * 4];
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                int i = (y * w + x) * 4;
                fb[i + 0] = (byte)(x * 255 / (w - 1));
                fb[i + 1] = (byte)(y * 255 / (h - 1));
                fb[i + 2] = 64;
                fb[i + 3] = 255;
            }
        }
        SdlZero.Open("Zero SDL2 demo", w, h, 4, 2);
        SdlZero.Events(OnEvent);
        while (running)
        {
            if (!SdlZero.Update(fb)) break;
        }
        SdlZero.Close();
    }
}`;

  const CSHARP_CONSOLE_CSPROJ = String.raw`<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <Nullable>disable</Nullable>
    <ImplicitUsings>disable</ImplicitUsings>
  </PropertyGroup>
</Project>`;

  const CSHARP_WINFORMS_CSPROJ = String.raw`<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0-windows</TargetFramework>
    <UseWindowsForms>true</UseWindowsForms>
    <Nullable>disable</Nullable>
    <ImplicitUsings>disable</ImplicitUsings>
  </PropertyGroup>
</Project>`;

  const GO_MOD = 'module myapp\n\ngo 1.20\n';

  const DRAW_NOTE = 'Keep the library file(s) and the example file in the same folder unless noted otherwise.';
  const GO_NOTE = 'The bundle includes go.mod and the library in zero/zero.go. If you create the files manually, run "go mod init myapp" first.';
  const DOTNET_NOTE = 'The bundle includes a .csproj file. If you create a project manually with "dotnet new console", copy Zero.cs and Program.cs into the project folder.';
  const JS_NOTE = 'Save zero.js and index.html in the same folder.';
  const MAC_NOTE = 'Keep zero.m and main.m in the same folder. Install Xcode Command Line Tools first.';

  const IMPLEMENTATIONS = [
    // ---------------- C ----------------
    {
      id: 'c-png',
      language: 'c',
      backend: 'PNG',
      name: 'C · PNG files',
      summary: 'Writes frames to PNG files using stb_image_write.',
      os: ['windows', 'linux', 'macos'],
      library: [
        { src: 'src/c/png/zero.h', as: 'zero.h' },
        { src: 'src/c/png/stb_image_write.h', as: 'stb_image_write.h' }
      ],
      example: { name: 'main.c', code: C_PNG_CODE },
      extraFiles: [],
      guide: cGuideAll(
        {
          windows: ['gcc main.c -o main.exe', '.\\main.exe'],
          linux: ['gcc main.c -o main', './main'],
          macos: ['clang main.c -o main', './main']
        },
        {},
        {},
        'Put zero.h, stb_image_write.h and main.c in the same folder. Running the program writes gradient.png.'
      )
    },
    {
      id: 'c-wingdi',
      language: 'c',
      backend: 'wingdi',
      name: 'C · Windows GDI',
      summary: 'Native Win32 GDI window with keyboard, mouse and resize events.',
      os: ['windows'],
      library: [{ src: 'src/c/wingdi/zero.h', as: 'zero.h' }],
      example: { name: 'main.c', code: C_WINDOW_CODE },
      extraFiles: [],
      guide: {
        windows: cGuide('windows',
          ['gcc main.c -o main.exe -lgdi32 -luser32', '.\\main.exe'],
          [],
          [],
          DRAW_NOTE + ' Press a key or release the mouse button to close the window.')
      }
    },
    {
      id: 'c-wingl',
      language: 'c',
      backend: 'wingl',
      name: 'C · Windows OpenGL',
      summary: 'Windows OpenGL 1.1 (WGL) window, no extra libraries beyond opengl32.',
      os: ['windows'],
      library: [{ src: 'src/c/wingl/zero.h', as: 'zero.h' }],
      example: { name: 'main.c', code: C_WINDOW_CODE },
      extraFiles: [],
      guide: {
        windows: cGuide('windows',
          ['gcc main.c -o main.exe -lopengl32 -lgdi32 -luser32', '.\\main.exe'],
          [],
          [],
          DRAW_NOTE + ' Press a key or release the mouse button to close the window.')
      }
    },
    {
      id: 'c-sdl2',
      language: 'c',
      backend: 'SDL2',
      name: 'C · SDL2',
      summary: 'Cross-platform SDL2 window for Windows, Linux and macOS.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/c/sdl2/zero.h', as: 'zero.h' }],
      example: { name: 'main.c', code: C_SDL2_CODE },
      extraFiles: [],
      guide: cGuideAll(
        {
          windows: ['gcc main.c -o main.exe -lSDL2', '.\\main.exe'],
          linux: ['gcc main.c -o main $(sdl2-config --cflags --libs)', './main'],
          macos: ['clang main.c -o main $(sdl2-config --cflags --libs)', './main']
        },
        {
          windows: ['SDL2 development library (e.g. MSYS2 pacman package mingw-w64-x86_64-SDL2)'],
          linux: ['SDL2 development package (libsdl2-dev or SDL2-devel)'],
          macos: ['SDL2 from Homebrew (brew install sdl2)']
        },
        {
          windows: ['# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-SDL2'],
          linux: ['sudo apt install libsdl2-dev   # Debian / Ubuntu'],
          macos: ['brew install sdl2']
        },
        DRAW_NOTE + ' The example defines SDL_MAIN_HANDLED.'
      )
    },
    {
      id: 'c-linuxx11',
      language: 'c',
      backend: 'linuxx11',
      name: 'C · Linux X11',
      summary: 'X11 window with software blitting and X11 events.',
      os: ['linux'],
      library: [{ src: 'src/c/linuxx11/zero.h', as: 'zero.h' }],
      example: { name: 'main.c', code: C_X11_CODE },
      extraFiles: [],
      guide: {
        linux: cGuide('linux',
          ['gcc main.c -o main -lX11', './main'],
          ['X11 development headers and libraries'],
          ['sudo apt install libx11-dev   # Debian / Ubuntu'],
          DRAW_NOTE + ' Draw into the buffer returned by zero_open().')
      }
    },
    {
      id: 'c-linuxgl',
      language: 'c',
      backend: 'linuxgl',
      name: 'C · Linux OpenGL',
      summary: 'GLFW + GLEW OpenGL window on Linux.',
      os: ['linux'],
      library: [{ src: 'src/c/linuxgl/zero.h', as: 'zero.h' }],
      example: { name: 'main.c', code: C_WINDOW_CODE },
      extraFiles: [],
      guide: {
        linux: cGuide('linux',
          ['gcc main.c -o main -lglfw -lGL -lGLEW', './main'],
          ['GLFW, GLEW and OpenGL development packages'],
          ['sudo apt install libglfw3-dev libglew-dev libgl1-mesa-dev   # Debian / Ubuntu'],
          DRAW_NOTE + ' Press a key or release the mouse button to close the window.')
      }
    },
    {
      id: 'c-linuxfb',
      language: 'c',
      backend: 'linuxfb',
      name: 'C · Linux framebuffer',
      summary: 'Linux framebuffer output (fbdev), no window system needed.',
      os: ['linux'],
      library: [{ src: 'src/c/linuxfb/zero.h', as: 'zero.h' }],
      example: { name: 'main.c', code: C_LINUXFB_CODE },
      extraFiles: [],
      guide: {
        linux: cGuide('linux',
          ['gcc main.c -o main', 'sudo ./main'],
          ['Linux framebuffer device access (/dev/fb0)', 'Run from a virtual terminal, not inside a desktop session'],
          [],
          DRAW_NOTE + ' zero_open() returns the screen size and line stride as output parameters.')
      }
    },

    // ---------------- JavaScript ----------------
    {
      id: 'js-canvas',
      language: 'javascript',
      backend: 'canvas',
      name: 'JavaScript · Canvas',
      summary: 'HTML canvas 2D backend, works in any modern browser.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/js/canvas/zero.js', as: 'zero.js' }],
      example: { name: 'index.html', code: WEB_CODE },
      extraFiles: [],
      guide: webGuide(false)
    },
    {
      id: 'js-webgl',
      language: 'javascript',
      backend: 'WebGL',
      name: 'JavaScript · WebGL',
      summary: 'HTML WebGL backend with shader-based textures and palette lookup.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/js/webgl/zero.js', as: 'zero.js' }],
      example: { name: 'index.html', code: WEB_CODE },
      extraFiles: [],
      guide: webGuide(true)
    },

    // ---------------- Rust ----------------
    {
      id: 'rust-png',
      language: 'rust',
      backend: 'PNG',
      name: 'Rust · PNG files',
      summary: 'Pure stdlib PNG writer, no crates required.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/rust/png/zero.rs', as: 'zero.rs' }],
      example: { name: 'main.rs', code: RUST_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Rust toolchain (rustc) — install from https://rustup.rs'],
          install: ['winget install Rustlang.Rustup'],
          commands: ['rustc --edition 2021 main.rs -o main.exe', '.\\main.exe'],
          note: 'Keep zero.rs next to main.rs. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['Rust toolchain (rustc) — install from https://rustup.rs'],
          install: ['curl --proto \'=https\' --tlsv1.2 -sSf https://sh.rustup.rs | sh'],
          commands: ['rustc --edition 2021 main.rs -o main', './main'],
          note: 'Keep zero.rs next to main.rs. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['Rust toolchain (rustc) — install from https://rustup.rs'],
          install: ['curl --proto \'=https\' --tlsv1.2 -sSf https://sh.rustup.rs | sh'],
          commands: ['rustc --edition 2021 main.rs -o main', './main'],
          note: 'Keep zero.rs next to main.rs. Running the program writes gradient.png.'
        }
      }
    },
    {
      id: 'rust-wingdi',
      language: 'rust',
      backend: 'wingdi',
      name: 'Rust · Windows GDI',
      summary: 'Win32 GDI window and events using pure Rust FFI, no crates required.',
      os: ['windows'],
      library: [{ src: 'src/rust/wingdi/zero.rs', as: 'zero.rs' }],
      example: { name: 'main.rs', code: RUST_WINGDI_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Rust toolchain (rustc) — install from https://rustup.rs'],
          install: ['winget install Rustlang.Rustup'],
          commands: ['rustc --edition 2021 main.rs -o main.exe', '.\\main.exe'],
          note: 'Keep zero.rs next to main.rs. Press a key or release the mouse button to close the window.'
        }
      }
    },

    {
      id: 'rust-sdl2',
      language: 'rust',
      backend: 'SDL2',
      name: 'Rust · SDL2',
      summary: 'Cross-platform SDL2 window and events using raw FFI, no external crates.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/rust/sdl2/zero.rs', as: 'zero.rs' }],
      example: { name: 'main.rs', code: RUST_WINGDI_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Rust toolchain (rustc) — install from https://rustup.rs', 'SDL2 development library (e.g. MSYS2 mingw-w64-x86_64-SDL2)'],
          install: ['winget install Rustlang.Rustup', '# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-SDL2'],
          commands: ['rustc --edition 2021 main.rs -L native=C:/path/to/SDL2/lib -o main.exe', '.\\main.exe'],
          note: 'Keep zero.rs next to main.rs. Adjust the -L native path to your SDL2 library folder. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['Rust toolchain (rustc) — install from https://rustup.rs', 'SDL2 development package'],
          install: ['curl --proto \'=https\' --tlsv1.2 -sSf https://sh.rustup.rs | sh', 'sudo apt install libsdl2-dev   # Debian / Ubuntu'],
          commands: ['rustc --edition 2021 main.rs -o main', './main'],
          note: 'Keep zero.rs next to main.rs. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Rust toolchain (rustc) — install from https://rustup.rs', 'SDL2 from Homebrew'],
          install: ['curl --proto \'=https\' --tlsv1.2 -sSf https://sh.rustup.rs | sh', 'brew install sdl2'],
          commands: ['rustc --edition 2021 main.rs -L native=/opt/homebrew/lib -o main', './main'],
          note: 'Keep zero.rs next to main.rs. Adjust the -L native path for your Homebrew prefix if needed. Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- Go ----------------
    {
      id: 'go-png',
      language: 'go',
      backend: 'PNG',
      name: 'Go · PNG files',
      summary: 'PNG output using only the Go standard library.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/go/png/zero.go', as: 'zero/zero.go' }],
      example: { name: 'main.go', code: GO_PNG_CODE },
      extraFiles: [
        { name: 'go.mod', content: GO_MOD }
      ],
      guide: {
        windows: {
          requirements: ['Go 1.20 or newer — install from https://go.dev/dl/'],
          install: ['winget install GoLang.Go'],
          commands: ['go mod init myapp   # skip if you downloaded the bundle', 'go run .'],
          note: GO_NOTE
        },
        linux: {
          requirements: ['Go 1.20 or newer — install from https://go.dev/dl/'],
          install: ['sudo apt install golang-go   # or install a newer release from go.dev'],
          commands: ['go mod init myapp   # skip if you downloaded the bundle', 'go run .'],
          note: GO_NOTE
        },
        macos: {
          requirements: ['Go 1.20 or newer — install from https://go.dev/dl/'],
          install: ['brew install go'],
          commands: ['go mod init myapp   # skip if you downloaded the bundle', 'go run .'],
          note: GO_NOTE
        }
      }
    },
    {
      id: 'go-wingdi',
      language: 'go',
      backend: 'wingdi',
      name: 'Go · Windows GDI',
      summary: 'Win32 GDI window and events using the Go standard library only.',
      os: ['windows'],
      library: [{ src: 'src/go/wingdi/zero.go', as: 'zero/zero.go' }],
      example: { name: 'main.go', code: GO_WINGDI_CODE },
      extraFiles: [
        { name: 'go.mod', content: GO_MOD }
      ],
      guide: {
        windows: {
          requirements: ['Go 1.20 or newer — install from https://go.dev/dl/'],
          install: ['winget install GoLang.Go'],
          commands: ['go mod init myapp   # skip if you downloaded the bundle', 'go run .'],
          note: GO_NOTE + ' Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- Python ----------------
    {
      id: 'python-png',
      language: 'python',
      backend: 'PNG',
      name: 'Python · PNG files',
      summary: 'PNG output using only the Python standard library.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/python/png/zero.py', as: 'zero.py' }],
      example: { name: 'main.py', code: PYTHON_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Python 3.8 or newer — install from https://www.python.org/downloads/'],
          install: ['winget install Python.Python.3.12'],
          commands: ['python main.py'],
          note: 'Keep zero.py next to main.py. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['Python 3.8 or newer (already installed on most distributions)'],
          install: ['sudo apt install python3   # Debian / Ubuntu'],
          commands: ['python3 main.py'],
          note: 'Keep zero.py next to main.py. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['Python 3.8 or newer — install from https://www.python.org/downloads/ or Homebrew'],
          install: ['brew install python'],
          commands: ['python3 main.py'],
          note: 'Keep zero.py next to main.py. Running the program writes gradient.png.'
        }
      }
    },
    {
      id: 'python-tkinter',
      language: 'python',
      backend: 'tkinter',
      name: 'Python · Tkinter',
      summary: 'Tkinter window with keyboard, mouse and resize events.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/python/tkinter/zero.py', as: 'zero.py' }],
      example: { name: 'main.py', code: PYTHON_TK_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Python 3.8 or newer with Tkinter (included in the python.org installer)'],
          install: ['winget install Python.Python.3.12'],
          commands: ['python main.py'],
          note: 'Keep zero.py next to main.py. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['Python 3.8 or newer', 'Tkinter (python3-tk package)'],
          install: ['sudo apt install python3 python3-tk   # Debian / Ubuntu'],
          commands: ['python3 main.py'],
          note: 'Keep zero.py next to main.py. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Python 3.8 or newer with Tk support (python.org installer includes Tk)'],
          install: ['brew install python-tk   # if using Homebrew Python'],
          commands: ['python3 main.py'],
          note: 'Keep zero.py next to main.py. Press a key or release the mouse button to close the window.'
        }
      }
    },
    {
      id: 'python-sdl2',
      language: 'python',
      backend: 'SDL2',
      name: 'Python · SDL2',
      summary: 'Cross-platform SDL2 window and events using only ctypes from the standard library.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/python/sdl2/zero.py', as: 'zero.py' }],
      example: { name: 'main.py', code: PYTHON_SDL2_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Python 3.8 or newer', 'SDL2 runtime library (SDL2.dll) — https://libsdl.org/'],
          install: ['# Download SDL2 runtime from https://libsdl.org/ and put SDL2.dll on PATH or next to main.py'],
          commands: ['python main.py'],
          note: 'Keep zero.py next to main.py. No pip packages are needed; if SDL2 is not on PATH, set the SDL2_LIBRARY environment variable to the SDL2 library path. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['Python 3.8 or newer', 'SDL2 runtime library'],
          install: ['sudo apt install libsdl2-2.0-0   # Debian / Ubuntu'],
          commands: ['python3 main.py'],
          note: 'Keep zero.py next to main.py. No pip packages are needed. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Python 3.8 or newer', 'SDL2 runtime library'],
          install: ['brew install sdl2'],
          commands: ['python3 main.py'],
          note: 'Keep zero.py next to main.py. No pip packages are needed. Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- C# ----------------
    {
      id: 'csharp-png',
      language: 'csharp',
      backend: 'PNG',
      name: 'C# · PNG files',
      summary: 'PNG output using .NET base class libraries only.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/csharp/png/Zero.cs', as: 'Zero.cs' }],
      example: { name: 'Program.cs', code: CSHARP_PNG_CODE },
      extraFiles: [
        { name: 'ZeroPng.csproj', content: CSHARP_CONSOLE_CSPROJ }
      ],
      guide: {
        windows: {
          requirements: ['.NET 8 SDK or newer — https://dotnet.microsoft.com/download'],
          install: ['winget install Microsoft.DotNet.SDK.8'],
          commands: ['dotnet run'],
          note: DOTNET_NOTE + ' Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['.NET 8 SDK or newer — https://dotnet.microsoft.com/download'],
          install: ['sudo apt install dotnet-sdk-8.0   # Debian / Ubuntu (or use the official installer)'],
          commands: ['dotnet run'],
          note: DOTNET_NOTE + ' Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['.NET 8 SDK or newer — https://dotnet.microsoft.com/download'],
          install: ['brew install --cask dotnet-sdk'],
          commands: ['dotnet run'],
          note: DOTNET_NOTE + ' Running the program writes gradient.png.'
        }
      }
    },
    {
      id: 'csharp-winforms',
      language: 'csharp',
      backend: 'WinForms',
      name: 'C# · WinForms',
      summary: 'Windows Forms window with keyboard, mouse and resize events.',
      os: ['windows'],
      library: [{ src: 'src/csharp/winforms/Zero.cs', as: 'Zero.cs' }],
      example: { name: 'Program.cs', code: CSHARP_WINFORMS_CODE },
      extraFiles: [
        { name: 'ZeroWinForms.csproj', content: CSHARP_WINFORMS_CSPROJ }
      ],
      guide: {
        windows: {
          requirements: ['.NET 8 SDK or newer — https://dotnet.microsoft.com/download'],
          install: ['winget install Microsoft.DotNet.SDK.8'],
          commands: ['dotnet run'],
          note: DOTNET_NOTE + ' Press a key or release the mouse button to close the window.'
        }
      }
    },
    {
      id: 'csharp-sdl2',
      language: 'csharp',
      backend: 'SDL2',
      name: 'C# · SDL2',
      summary: 'Cross-platform SDL2 window and events using direct P/Invoke, no external .NET packages.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/csharp/sdl2/Zero.cs', as: 'Zero.cs' }],
      example: { name: 'Program.cs', code: CSHARP_SDL2_CODE },
      extraFiles: [
        { name: 'ZeroSdl2.csproj', content: CSHARP_CONSOLE_CSPROJ }
      ],
      guide: {
        windows: {
          requirements: ['.NET 8 SDK or newer — https://dotnet.microsoft.com/download', 'SDL2 runtime library (SDL2.dll) — https://libsdl.org/'],
          install: ['winget install Microsoft.DotNet.SDK.8', '# Download SDL2.dll from https://libsdl.org/ and place it next to the built executable'],
          commands: ['dotnet run'],
          note: DOTNET_NOTE + ' Copy SDL2.dll next to the built executable. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['.NET 8 SDK or newer — https://dotnet.microsoft.com/download', 'SDL2 runtime library'],
          install: ['sudo apt install dotnet-sdk-8.0 libsdl2-2.0-0   # Debian / Ubuntu'],
          commands: ['dotnet run'],
          note: DOTNET_NOTE + ' Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['.NET 8 SDK or newer — https://dotnet.microsoft.com/download', 'SDL2 runtime library'],
          install: ['brew install --cask dotnet-sdk', 'brew install sdl2'],
          commands: ['dotnet run'],
          note: DOTNET_NOTE + ' Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- Objective-C ----------------
    {
      id: 'objc-macos',
      language: 'objective-c',
      backend: 'Cocoa',
      name: 'Objective-C · Cocoa',
      summary: 'Single-file native macOS Cocoa backend with CoreGraphics rendering and events.',
      os: ['macos'],
      library: [{ src: 'src/objc/macos/zero.m', as: 'zero.m' }],
      example: { name: 'main.m', code: OBJC_CODE },
      extraFiles: [],
      guide: {
        macos: {
          requirements: ['macOS with Xcode Command Line Tools (clang + Cocoa SDK)'],
          install: ['xcode-select --install'],
          commands: ['clang -fobjc-arc -framework Cocoa main.m -o main', './main'],
          note: MAC_NOTE + ' Press a key or release the mouse button to close the window.'
        }
      }
    },

    {
      id: 'objc-sdl2',
      language: 'objective-c',
      backend: 'SDL2',
      name: 'Objective-C · SDL2',
      summary: 'Cross-platform SDL2 window and events in a single Objective-C source file.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/objc/sdl2/zero.m', as: 'zero.m' }],
      example: { name: 'main.m', code: OBJC_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Clang (LLVM/MinGW-w64 clang)', 'SDL2 development library (e.g. MSYS2 mingw-w64-x86_64-SDL2)'],
          install: ['# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-clang mingw-w64-x86_64-SDL2'],
          commands: ['clang main.m -o main.exe -lSDL2', '.\\main.exe'],
          note: 'Keep zero.m next to main.m. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['Clang', 'SDL2 development package'],
          install: ['sudo apt install clang libsdl2-dev   # Debian / Ubuntu'],
          commands: ['clang main.m -o main $(sdl2-config --cflags --libs)', './main'],
          note: 'Keep zero.m next to main.m. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Xcode Command Line Tools (clang)', 'SDL2 from Homebrew'],
          install: ['xcode-select --install', 'brew install sdl2'],
          commands: ['clang main.m -o main $(sdl2-config --cflags --libs)', './main'],
          note: 'Keep zero.m next to main.m. Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- Swift ----------------
    {
      id: 'swift-cocoa',
      language: 'swift',
      backend: 'Cocoa',
      name: 'Swift · Cocoa',
      summary: 'Single-file native macOS Swift/AppKit backend with CoreGraphics rendering and events.',
      os: ['macos'],
      library: [{ src: 'src/swift/cocoa/zero.swift', as: 'zero.swift' }],
      example: { name: 'App.swift', code: SWIFT_CODE },
      extraFiles: [],
      guide: {
        macos: {
          requirements: ['macOS with Xcode or Xcode Command Line Tools (provides swiftc and AppKit)'],
          install: ['xcode-select --install'],
          commands: ['swiftc -O zero.swift App.swift -o app', './app'],
          note: 'Keep zero.swift and App.swift in the same folder. Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- C++ ----------------
    {
      id: 'cpp-png',
      language: 'cpp',
      backend: 'PNG',
      name: 'C++ · PNG files',
      summary: 'Single-header C++ PNG backend with no external dependencies.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/cpp/png/zero.hpp', as: 'zero.hpp' }],
      example: { name: 'main.cpp', code: CPP_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['C++ compiler: MinGW-w64 g++ (recommended) or Clang/MSVC'],
          install: ['# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-gcc'],
          commands: ['g++ main.cpp -o main.exe', '.\\main.exe'],
          note: 'Keep zero.hpp next to main.cpp. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['g++ or clang++'],
          install: ['sudo apt install g++   # Debian / Ubuntu'],
          commands: ['g++ main.cpp -o main', './main'],
          note: 'Keep zero.hpp next to main.cpp. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['Xcode Command Line Tools (clang++)'],
          install: ['xcode-select --install'],
          commands: ['clang++ -std=c++17 main.cpp -o main', './main'],
          note: 'Keep zero.hpp next to main.cpp. Running the program writes gradient.png.'
        }
      }
    },
    {
      id: 'cpp-opengl',
      language: 'cpp',
      backend: 'OpenGL',
      name: 'C++ · OpenGL',
      summary: 'OpenGL 4.3 window and events via GLFW and GLEW.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/cpp/opengl/zero.hpp', as: 'zero.hpp' }],
      example: { name: 'main.cpp', code: CPP_SDL2_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['MinGW-w64 g++ (recommended)', 'GLFW 3 and GLEW development libraries'],
          install: ['# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-glfw mingw-w64-x86_64-glew'],
          commands: ['g++ main.cpp -o main.exe -lglfw3 -lglew32 -lopengl32 -lgdi32', '.\\main.exe'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['g++ or clang++', 'GLFW, GLEW and OpenGL development packages'],
          install: ['sudo apt install g++ libglfw3-dev libglew-dev libgl1-mesa-dev   # Debian / Ubuntu'],
          commands: ['g++ main.cpp -o main -lglfw -lGLEW -lGL', './main'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Xcode Command Line Tools (clang++)', 'GLFW and GLEW from Homebrew'],
          install: ['xcode-select --install', 'brew install glfw glew'],
          commands: ['clang++ -std=c++17 main.cpp -o main -lglfw -lGLEW -framework OpenGL', './main'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        }
      }
    },
    {
      id: 'cpp-vulkan',
      language: 'cpp',
      backend: 'Vulkan',
      name: 'C++ · Vulkan',
      summary: 'Vulkan window, blitting and events via GLFW and the Vulkan SDK.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/cpp/vulkan/zero.hpp', as: 'zero.hpp' }],
      example: { name: 'main.cpp', code: CPP_SDL2_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['MinGW-w64 g++ (recommended)', 'GLFW 3 development libraries', 'Vulkan SDK / loader'],
          install: ['# Install GLFW 3 and the LunarG Vulkan SDK'],
          commands: ['g++ -std=c++17 main.cpp -o main.exe -lglfw3 -lvulkan-1 -lgdi32 -luser32', '.\\main.exe'],
          note: 'Keep zero.hpp next to main.cpp. Adjust library search paths for your GLFW/Vulkan SDK installation. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['g++ or clang++', 'GLFW 3 development package', 'Vulkan loader and headers'],
          install: ['sudo apt install g++ libglfw3-dev libvulkan-dev vulkan-tools   # Debian / Ubuntu'],
          commands: ['g++ -std=c++17 main.cpp -o main -lglfw -lvulkan', './main'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Xcode Command Line Tools (clang++)', 'GLFW and MoltenVK/Vulkan libraries'],
          install: ['xcode-select --install', 'brew install glfw molten-vk vulkan-headers vulkan-loader'],
          commands: ['clang++ -std=c++17 main.cpp -o main -lglfw -lvulkan', './main'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        }
      }
    },
    {
      id: 'cpp-sdl2',
      language: 'cpp',
      backend: 'SDL2',
      name: 'C++ · SDL2',
      summary: 'Cross-platform SDL2 window and events in a single C++ header.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/cpp/sdl2/zero.hpp', as: 'zero.hpp' }],
      example: { name: 'main.cpp', code: CPP_SDL2_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['MinGW-w64 g++ (recommended) or Clang/MSVC', 'SDL2 development library (e.g. MSYS2 mingw-w64-x86_64-SDL2)'],
          install: ['# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2'],
          commands: ['g++ main.cpp -o main.exe -lSDL2', '.\\main.exe'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['g++ or clang++', 'SDL2 development package'],
          install: ['sudo apt install g++ libsdl2-dev   # Debian / Ubuntu'],
          commands: ['g++ main.cpp -o main $(sdl2-config --cflags --libs)', './main'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Xcode Command Line Tools (clang++)', 'SDL2 from Homebrew'],
          install: ['xcode-select --install', 'brew install sdl2'],
          commands: ['clang++ -std=c++17 main.cpp -o main $(sdl2-config --cflags --libs)', './main'],
          note: 'Keep zero.hpp next to main.cpp. Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- TypeScript ----------------
    {
      id: 'typescript-png',
      language: 'typescript',
      backend: 'PNG',
      name: 'TypeScript · PNG files',
      summary: 'PNG output in TypeScript for Node.js using only the standard library.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/typescript/png/zero.ts', as: 'zero.ts' }],
      example: { name: 'main.ts', code: TYPESCRIPT_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Node.js 18 or newer', 'TypeScript compiler (tsc)'],
          install: ['winget install OpenJS.NodeJS.LTS', 'npm install -g typescript'],
          commands: ['tsc zero.ts main.ts --target ES2020 --module commonjs --outDir dist', 'node dist/main.js'],
          note: 'Keep zero.ts next to main.ts. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['Node.js 18 or newer', 'TypeScript compiler (tsc)'],
          install: ['sudo apt install nodejs npm   # Debian / Ubuntu', 'sudo npm install -g typescript'],
          commands: ['tsc zero.ts main.ts --target ES2020 --module commonjs --outDir dist', 'node dist/main.js'],
          note: 'Keep zero.ts next to main.ts. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['Node.js 18 or newer', 'TypeScript compiler (tsc)'],
          install: ['brew install node', 'npm install -g typescript'],
          commands: ['tsc zero.ts main.ts --target ES2020 --module commonjs --outDir dist', 'node dist/main.js'],
          note: 'Keep zero.ts next to main.ts. Running the program writes gradient.png.'
        }
      }
    },

    // ---------------- Java ----------------
    {
      id: 'java-png',
      language: 'java',
      backend: 'PNG',
      name: 'Java · PNG files',
      summary: 'PNG output using only the JDK.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/java/png/zero.java', as: 'zero.java' }],
      example: { name: 'Main.java', code: JAVA_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['JDK 17 or newer (javac and java on PATH)'],
          install: ['winget install EclipseAdoptium.Temurin.21.JDK'],
          commands: ['javac zero.java Main.java', 'java Main'],
          note: 'Keep zero.java and Main.java in the same folder. The class file name zero.java must stay lowercase.'
        },
        linux: {
          requirements: ['JDK 17 or newer (javac and java on PATH)'],
          install: ['sudo apt install default-jdk   # Debian / Ubuntu'],
          commands: ['javac zero.java Main.java', 'java Main'],
          note: 'Keep zero.java and Main.java in the same folder. The class file name zero.java must stay lowercase.'
        },
        macos: {
          requirements: ['JDK 17 or newer (javac and java on PATH)'],
          install: ['brew install openjdk'],
          commands: ['javac zero.java Main.java', 'java Main'],
          note: 'Keep zero.java and Main.java in the same folder. The class file name zero.java must stay lowercase.'
        }
      }
    },

    // ---------------- Zig ----------------
    {
      id: 'zig-png',
      language: 'zig',
      backend: 'PNG',
      name: 'Zig · PNG files',
      summary: 'PNG output using only the Zig standard library.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/zig/png/zero.zig', as: 'zero.zig' }],
      example: { name: 'main.zig', code: ZIG_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Zig 0.13 or newer — https://ziglang.org/download/'],
          install: ['# Download Zig from https://ziglang.org/download/'],
          commands: ['zig build-exe main.zig -femit-bin=main.exe', '.\\main.exe'],
          note: 'Keep zero.zig next to main.zig. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['Zig 0.13 or newer — https://ziglang.org/download/'],
          install: ['# Download Zig from https://ziglang.org/download/'],
          commands: ['zig build-exe main.zig -femit-bin=main', './main'],
          note: 'Keep zero.zig next to main.zig. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['Zig 0.13 or newer — https://ziglang.org/download/'],
          install: ['brew install zig'],
          commands: ['zig build-exe main.zig -femit-bin=main', './main'],
          note: 'Keep zero.zig next to main.zig. Running the program writes gradient.png.'
        }
      }
    },
    {
      id: 'zig-sdl2',
      language: 'zig',
      backend: 'SDL2',
      name: 'Zig · SDL2',
      summary: 'Cross-platform SDL2 window and events using Zig C interop.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/zig/sdl2/zero.zig', as: 'zero.zig' }],
      example: { name: 'main.zig', code: ZIG_SDL2_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Zig 0.13 or newer — https://ziglang.org/download/', 'SDL2 development library (MSYS2 mingw-w64-x86_64-SDL2)'],
          install: ['# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-SDL2', '# Download Zig from https://ziglang.org/download/'],
          commands: ['zig build-exe main.zig -lc -lSDL2 -femit-bin=main.exe', '.\\main.exe'],
          note: 'Keep zero.zig next to main.zig. Adjust SDL2 include/library paths with Zig flags if needed. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['Zig 0.13 or newer — https://ziglang.org/download/', 'SDL2 development package'],
          install: ['sudo apt install libsdl2-dev   # Debian / Ubuntu', '# Download Zig from https://ziglang.org/download/'],
          commands: ['zig build-exe main.zig -lc -lSDL2 -femit-bin=main', './main'],
          note: 'Keep zero.zig next to main.zig. Adjust SDL2 include/library paths with Zig flags if needed. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['Zig 0.13 or newer — https://ziglang.org/download/', 'SDL2 from Homebrew'],
          install: ['brew install zig sdl2'],
          commands: ['zig build-exe main.zig -lc -lSDL2 -femit-bin=main', './main'],
          note: 'Keep zero.zig next to main.zig. Adjust SDL2 include/library paths with Zig flags if needed. Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- Lua ----------------
    {
      id: 'lua-love',
      language: 'lua',
      backend: 'LÖVE',
      name: 'Lua · LÖVE',
      summary: 'LÖVE window and events backend for Lua.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/lua/love/zero.lua', as: 'zero.lua' }],
      example: { name: 'main.lua', code: LUA_LOVE_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['LÖVE 11 or newer — https://love2d.org/'],
          install: ['# Download LÖVE from https://love2d.org/'],
          commands: ['love .'],
          note: 'Put zero.lua and main.lua in the same folder and run "love ." from that folder. Press a key or release the mouse button to close the window.'
        },
        linux: {
          requirements: ['LÖVE 11 or newer — https://love2d.org/'],
          install: ['sudo apt install love   # Debian / Ubuntu'],
          commands: ['love .'],
          note: 'Put zero.lua and main.lua in the same folder and run "love ." from that folder. Press a key or release the mouse button to close the window.'
        },
        macos: {
          requirements: ['LÖVE 11 or newer — https://love2d.org/'],
          install: ['brew install --cask love'],
          commands: ['love .'],
          note: 'Put zero.lua and main.lua in the same folder and run "love ." from that folder. Press a key or release the mouse button to close the window.'
        }
      }
    },

    // ---------------- V ----------------
    {
      id: 'v-png',
      language: 'v',
      backend: 'PNG',
      name: 'V · PNG files',
      summary: 'PNG output using only the V standard library.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/v/png/zero.v', as: 'zero.v' }],
      example: { name: 'main.v', code: V_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['V compiler 0.4 or newer — https://vlang.io/'],
          install: ['# Download V from https://vlang.io/'],
          commands: ['v run .'],
          note: 'Keep zero.v and main.v in the same folder and run "v run ." from that folder. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['V compiler 0.4 or newer — https://vlang.io/'],
          install: ['git clone https://github.com/vlang/v.git && cd v && make'],
          commands: ['v run .'],
          note: 'Keep zero.v and main.v in the same folder and run "v run ." from that folder. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['V compiler 0.4 or newer — https://vlang.io/'],
          install: ['brew install vlang'],
          commands: ['v run .'],
          note: 'Keep zero.v and main.v in the same folder and run "v run ." from that folder. Running the program writes gradient.png.'
        }
      }
    },

    // ---------------- Kotlin ----------------
    {
      id: 'kotlin-png',
      language: 'kotlin',
      backend: 'PNG',
      name: 'Kotlin · PNG files',
      summary: 'PNG output on the JVM using only the Kotlin/Java standard libraries.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/kotlin/png/Zero.kt', as: 'Zero.kt' }],
      example: { name: 'Main.kt', code: KOTLIN_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['JDK 17 or newer', 'Kotlin compiler (kotlinc) — https://kotlinlang.org/docs/command-line.html'],
          install: ['winget install EclipseAdoptium.Temurin.21.JDK', '# Install kotlinc from https://kotlinlang.org/docs/command-line.html'],
          commands: ['kotlinc Zero.kt Main.kt -include-runtime -d app.jar', 'java -jar app.jar'],
          note: 'Keep Zero.kt and Main.kt in the same folder. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['JDK 17 or newer', 'Kotlin compiler (kotlinc) — https://kotlinlang.org/docs/command-line.html'],
          install: ['sudo snap install kotlin --classic'],
          commands: ['kotlinc Zero.kt Main.kt -include-runtime -d app.jar', 'java -jar app.jar'],
          note: 'Keep Zero.kt and Main.kt in the same folder. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['JDK 17 or newer', 'Kotlin compiler (kotlinc) — https://kotlinlang.org/docs/command-line.html'],
          install: ['brew install kotlin'],
          commands: ['kotlinc Zero.kt Main.kt -include-runtime -d app.jar', 'java -jar app.jar'],
          note: 'Keep Zero.kt and Main.kt in the same folder. Running the program writes gradient.png.'
        }
      }
    },

    // ---------------- Assembly ----------------
    {
      id: 'asm-png',
      language: 'asm',
      backend: 'PNG',
      name: 'Assembly · PNG files',
      summary: 'x86-64 Windows assembly PNG backend using Win32 file APIs.',
      os: ['windows'],
      library: [{ src: 'src/asm/x64-windows/zero.asm', as: 'zero.asm' }],
      example: { name: 'main.asm', code: ASM_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['x86-64 Windows', 'NASM assembler', 'MinGW-w64 GCC (for linking)'],
          install: ['# In an MSYS2 MINGW64 shell:', 'pacman -S mingw-w64-x86_64-gcc nasm'],
          commands: ['nasm -f win64 zero.asm', 'nasm -f win64 main.asm', 'gcc main.obj zero.obj -o main.exe', '.\\main.exe'],
          note: 'Keep zero.asm and main.asm in the same folder. Running the program writes gradient.png.'
        }
      }
    },

    // ---------------- Jai ----------------
    {
      id: 'jai-png',
      language: 'jai',
      backend: 'PNG',
      name: 'Jai · PNG files',
      summary: 'PNG output in Jai using only the standard library.',
      os: ['windows', 'linux', 'macos'],
      library: [{ src: 'src/jai/png/zero.jai', as: 'zero.jai' }],
      example: { name: 'main.jai', code: JAI_PNG_CODE },
      extraFiles: [],
      guide: {
        windows: {
          requirements: ['Jai compiler (beta) — https://jai-lang.org/'],
          install: ['# Install the Jai compiler from https://jai-lang.org/'],
          commands: ['jai main.jai'],
          note: 'Keep zero.jai next to main.jai. Running the program writes gradient.png.'
        },
        linux: {
          requirements: ['Jai compiler (beta) — https://jai-lang.org/'],
          install: ['# Install the Jai compiler from https://jai-lang.org/'],
          commands: ['jai main.jai'],
          note: 'Keep zero.jai next to main.jai. Running the program writes gradient.png.'
        },
        macos: {
          requirements: ['Jai compiler (beta) — https://jai-lang.org/'],
          install: ['# Install the Jai compiler from https://jai-lang.org/'],
          commands: ['jai main.jai'],
          note: 'Keep zero.jai next to main.jai. Running the program writes gradient.png.'
        }
      }
    }
  ];

  global.ZERO_CATALOG = {
    REPO,
    RAW_BASE,
    BLOB_BASE,
    OS_LIST,
    LANGUAGES,
    IMPLEMENTATIONS
  };
})(typeof window !== 'undefined' ? window : globalThis);

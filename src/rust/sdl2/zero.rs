//! ZERO Rust SDL2 backend - raw FFI, no external crates (requires SDL2).

#![allow(static_mut_refs)]

use std::ffi::{c_char, c_int, c_uint, c_void, CString};

pub const RESIZE: i32 = 1;
pub const KEY_DOWN: i32 = 2;
pub const KEY_UP: i32 = 3;
pub const MOUSE_DOWN: i32 = 4;
pub const MOUSE_UP: i32 = 5;
pub const MOUSE_MOVE: i32 = 6;
pub const MOUSE_ENTER: i32 = 7;
pub const MOUSE_LEAVE: i32 = 8;

pub const SHIFT: i32 = 1;
pub const CONTROL: i32 = 2;
pub const ALT: i32 = 4;
pub const SUPER: i32 = 8;

pub const MOUSE_LEFT: i32 = 0;
pub const MOUSE_RIGHT: i32 = 1;
pub const MOUSE_MIDDLE: i32 = 2;

pub type ZeroHandler = fn(i32, i32, i32);

const SDL_INIT_VIDEO: u32 = 0x20;
const SDL_WINDOWPOS_CENTERED: c_int = 0x2FFF0000;
const SDL_WINDOW_SHOWN: u32 = 0x4;
const SDL_RENDERER_ACCELERATED: u32 = 0x2;
const SDL_TEXTUREACCESS_STREAMING: c_int = 1;
const SDL_PIXELFORMAT_RGBA32: u32 = 0x16762004;
const SDL_BLENDMODE_NONE: c_int = 0;

const SDL_QUIT: u32 = 0x100;
const SDL_WINDOWEVENT: u32 = 0x200;
const SDL_KEYDOWN: u32 = 0x300;
const SDL_KEYUP: u32 = 0x301;
const SDL_MOUSEMOTION: u32 = 0x400;
const SDL_MOUSEBUTTONDOWN: u32 = 0x401;
const SDL_MOUSEBUTTONUP: u32 = 0x402;

const SDL_WINDOWEVENT_RESIZED: u8 = 5;
const SDL_WINDOWEVENT_SIZE_CHANGED: u8 = 6;
const SDL_WINDOWEVENT_ENTER: u8 = 10;
const SDL_WINDOWEVENT_LEAVE: u8 = 11;

const SDL_BUTTON_LEFT: u8 = 1;
const SDL_BUTTON_MIDDLE: u8 = 2;
const SDL_BUTTON_RIGHT: u8 = 3;

const KMOD_SHIFT: u16 = 0x0003;
const KMOD_CTRL: u16 = 0x00C0;
const KMOD_ALT: u16 = 0x0300;
const KMOD_GUI: u16 = 0x0C00;

#[repr(C)]
#[derive(Copy, Clone)]
struct SdlRect {
    x: c_int,
    y: c_int,
    w: c_int,
    h: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
struct SdlKeysym {
    scancode: c_int,
    sym: c_int,
    mod_: u16,
    unused: u32,
}

#[repr(C)]
#[derive(Copy, Clone)]
struct SdlKeyboardEvent {
    type_: u32,
    timestamp: u32,
    window_id: u32,
    state: u8,
    repeat: u8,
    padding2: u8,
    padding3: u8,
    keysym: SdlKeysym,
}

#[repr(C)]
#[derive(Copy, Clone)]
struct SdlMouseButtonEvent {
    type_: u32,
    timestamp: u32,
    window_id: u32,
    which: u32,
    button: u8,
    state: u8,
    clicks: u8,
    padding1: u8,
    x: i32,
    y: i32,
}

#[repr(C)]
#[derive(Copy, Clone)]
struct SdlMouseMotionEvent {
    type_: u32,
    timestamp: u32,
    window_id: u32,
    which: u32,
    state: u32,
    x: i32,
    y: i32,
    xrel: i32,
    yrel: i32,
}

#[repr(C)]
#[derive(Copy, Clone)]
struct SdlWindowEvent {
    type_: u32,
    timestamp: u32,
    window_id: u32,
    event: u8,
    padding1: u8,
    padding2: u8,
    padding3: u8,
    data1: i32,
    data2: i32,
}

#[repr(C)]
#[derive(Copy, Clone)]
union SdlEvent {
    type_: u32,
    key: SdlKeyboardEvent,
    button: SdlMouseButtonEvent,
    motion: SdlMouseMotionEvent,
    window: SdlWindowEvent,
    padding: [u8; 56],
}

#[link(name = "SDL2")]
extern "C" {
    fn SDL_Init(flags: c_uint) -> c_int;
    fn SDL_Quit();
    fn SDL_CreateWindow(title: *const c_char, x: c_int, y: c_int,
                        w: c_int, h: c_int, flags: c_uint) -> *mut c_void;
    fn SDL_DestroyWindow(window: *mut c_void);
    fn SDL_CreateRenderer(window: *mut c_void, index: c_int, flags: c_uint) -> *mut c_void;
    fn SDL_DestroyRenderer(renderer: *mut c_void);
    fn SDL_CreateTexture(renderer: *mut c_void, format: c_uint, access: c_int,
                         w: c_int, h: c_int) -> *mut c_void;
    fn SDL_DestroyTexture(texture: *mut c_void);
    fn SDL_SetTextureBlendMode(texture: *mut c_void, blend_mode: c_int) -> c_int;
    fn SDL_UpdateTexture(texture: *mut c_void, rect: *const SdlRect,
                         pixels: *const c_void, pitch: c_int) -> c_int;
    fn SDL_RenderClear(renderer: *mut c_void) -> c_int;
    fn SDL_RenderCopy(renderer: *mut c_void, texture: *mut c_void,
                      srcrect: *const SdlRect, dstrect: *const SdlRect) -> c_int;
    fn SDL_RenderPresent(renderer: *mut c_void);
    fn SDL_PollEvent(event: *mut SdlEvent) -> c_int;
    fn SDL_GetModState() -> c_int;
}

struct State {
    window: *mut c_void,
    renderer: *mut c_void,
    texture: *mut c_void,
    width: i32,
    height: i32,
    depth: i32,
    scale: i32,
    converted: Vec<u8>,
    palette: [u8; 768],
    has_palette: bool,
    handler: Option<ZeroHandler>,
}

static mut STATE: State = State {
    window: std::ptr::null_mut(),
    renderer: std::ptr::null_mut(),
    texture: std::ptr::null_mut(),
    width: 1,
    height: 1,
    depth: 3,
    scale: 1,
    converted: Vec::new(),
    palette: [0; 768],
    has_palette: false,
    handler: None,
};

fn modifiers(mod_state: u16) -> i32 {
    let mut out = 0;
    if mod_state & KMOD_SHIFT != 0 { out |= SHIFT; }
    if mod_state & KMOD_CTRL != 0 { out |= CONTROL; }
    if mod_state & KMOD_ALT != 0 { out |= ALT; }
    if mod_state & KMOD_GUI != 0 { out |= SUPER; }
    out
}

fn button_code(button: u8) -> i32 {
    match button {
        SDL_BUTTON_LEFT => MOUSE_LEFT,
        SDL_BUTTON_RIGHT => MOUSE_RIGHT,
        SDL_BUTTON_MIDDLE => MOUSE_MIDDLE,
        _ => -1,
    }
}

fn emit(event_type: i32, p1: i32, p2: i32) {
    unsafe {
        if let Some(handler) = STATE.handler {
            handler(event_type, p1, p2);
        }
    }
}

pub fn zero_open(title: &str, w: i32, h: i32, d: i32, s: i32) {
    unsafe {
        if !STATE.window.is_null() {
            zero_close();
        }
        STATE.width = if w > 0 { w } else { 1 };
        STATE.height = if h > 0 { h } else { 1 };
        STATE.depth = if d == 1 { 1 } else if d == 3 { 3 } else { 4 };
        STATE.scale = if s > 1 { s } else { 1 };
        STATE.has_palette = false;

        if SDL_Init(SDL_INIT_VIDEO) != 0 {
            return;
        }
        let c_title = CString::new(title).unwrap_or_else(|_| CString::new("Zero").unwrap());
        STATE.window = SDL_CreateWindow(
            c_title.as_ptr(),
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            STATE.width * STATE.scale,
            STATE.height * STATE.scale,
            SDL_WINDOW_SHOWN,
        );
        if STATE.window.is_null() {
            return;
        }
        STATE.renderer = SDL_CreateRenderer(STATE.window, -1, SDL_RENDERER_ACCELERATED);
        if STATE.renderer.is_null() {
            STATE.renderer = SDL_CreateRenderer(STATE.window, -1, 0);
        }
        if STATE.renderer.is_null() {
            return;
        }
        STATE.texture = SDL_CreateTexture(
            STATE.renderer,
            SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING,
            STATE.width,
            STATE.height,
        );
        if STATE.texture.is_null() {
            return;
        }
        SDL_SetTextureBlendMode(STATE.texture, SDL_BLENDMODE_NONE);
        STATE.converted = vec![0u8; (STATE.width * STATE.height * 4) as usize];
    }
}

pub fn zero_update(fb: &[u8], palette: Option<&[u8]>) -> bool {
    unsafe {
        if STATE.window.is_null() || STATE.renderer.is_null() || STATE.texture.is_null() {
            return false;
        }
        if let Some(pal) = palette {
            if pal.len() >= 768 {
                STATE.palette.copy_from_slice(&pal[..768]);
                STATE.has_palette = true;
            }
        }
        if STATE.depth == 1 && !STATE.has_palette {
            return false;
        }

        let pixels = (STATE.width * STATE.height) as usize;
        if STATE.depth == 1 {
            for i in 0..pixels {
                let idx = fb[i] as usize;
                STATE.converted[i * 4] = STATE.palette[idx * 3];
                STATE.converted[i * 4 + 1] = STATE.palette[idx * 3 + 1];
                STATE.converted[i * 4 + 2] = STATE.palette[idx * 3 + 2];
                STATE.converted[i * 4 + 3] = 255;
            }
        } else if STATE.depth == 3 {
            for i in 0..pixels {
                STATE.converted[i * 4] = fb[i * 3];
                STATE.converted[i * 4 + 1] = fb[i * 3 + 1];
                STATE.converted[i * 4 + 2] = fb[i * 3 + 2];
                STATE.converted[i * 4 + 3] = 255;
            }
        } else {
            STATE.converted[..pixels * 4].copy_from_slice(&fb[..pixels * 4]);
        }

        SDL_UpdateTexture(
            STATE.texture,
            std::ptr::null(),
            STATE.converted.as_ptr() as *const c_void,
            STATE.width * 4,
        );
        SDL_RenderClear(STATE.renderer);
        let dst = SdlRect {
            x: 0,
            y: 0,
            w: STATE.width * STATE.scale,
            h: STATE.height * STATE.scale,
        };
        SDL_RenderCopy(STATE.renderer, STATE.texture, std::ptr::null(), &dst);
        SDL_RenderPresent(STATE.renderer);

        let mut alive = true;
        let mut event: SdlEvent = std::mem::zeroed();
        while SDL_PollEvent(&mut event) != 0 {
            let etype = event.type_;
            if etype == SDL_QUIT {
                alive = false;
            } else if etype == SDL_KEYDOWN || etype == SDL_KEYUP {
                let key = event.key;
                emit(
                    if etype == SDL_KEYDOWN { KEY_DOWN } else { KEY_UP },
                    key.keysym.sym,
                    modifiers(key.keysym.mod_),
                );
            } else if etype == SDL_MOUSEBUTTONDOWN || etype == SDL_MOUSEBUTTONUP {
                let btn = event.button;
                let mapped = button_code(btn.button);
                if mapped >= 0 {
                    emit(
                        if etype == SDL_MOUSEBUTTONDOWN { MOUSE_DOWN } else { MOUSE_UP },
                        mapped,
                        modifiers(SDL_GetModState() as u16),
                    );
                }
            } else if etype == SDL_MOUSEMOTION {
                let motion = event.motion;
                emit(MOUSE_MOVE, motion.x / STATE.scale, motion.y / STATE.scale);
            } else if etype == SDL_WINDOWEVENT {
                let win = event.window;
                if win.event == SDL_WINDOWEVENT_ENTER {
                    emit(MOUSE_ENTER, 0, 0);
                } else if win.event == SDL_WINDOWEVENT_LEAVE {
                    emit(MOUSE_LEAVE, 0, 0);
                } else if win.event == SDL_WINDOWEVENT_RESIZED ||
                          win.event == SDL_WINDOWEVENT_SIZE_CHANGED {
                    emit(RESIZE, win.data1, win.data2);
                }
            }
        }
        alive
    }
}

pub fn zero_events(handler: Option<ZeroHandler>) {
    unsafe {
        STATE.handler = handler;
    }
}

pub fn zero_close() {
    unsafe {
        if !STATE.texture.is_null() {
            SDL_DestroyTexture(STATE.texture);
            STATE.texture = std::ptr::null_mut();
        }
        if !STATE.renderer.is_null() {
            SDL_DestroyRenderer(STATE.renderer);
            STATE.renderer = std::ptr::null_mut();
        }
        if !STATE.window.is_null() {
            SDL_DestroyWindow(STATE.window);
            STATE.window = std::ptr::null_mut();
        }
        SDL_Quit();
        STATE.converted.clear();
        STATE.has_palette = false;
        STATE.handler = None;
    }
}

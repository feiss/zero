//! ZERO Win32 GDI backend - pure Rust standard library FFI, no external crates.

#![allow(static_mut_refs)]

use std::ffi::{c_void, CString};
use std::mem::size_of;
use std::ptr;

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

const WM_PAINT: u32 = 0x000F;
const WM_CLOSE: u32 = 0x0010;
const WM_SIZE: u32 = 0x0005;
const WM_KEYDOWN: u32 = 0x0100;
const WM_KEYUP: u32 = 0x0101;
const WM_MOUSEMOVE: u32 = 0x0200;
const WM_LBUTTONDOWN: u32 = 0x0201;
const WM_LBUTTONUP: u32 = 0x0202;
const WM_RBUTTONDOWN: u32 = 0x0204;
const WM_RBUTTONUP: u32 = 0x0205;
const WM_MBUTTONDOWN: u32 = 0x0207;
const WM_MBUTTONUP: u32 = 0x0208;
const WM_MOUSELEAVE: u32 = 0x02A3;

const MK_SHIFT: usize = 0x0004;
const MK_CONTROL: usize = 0x0008;
const VK_SHIFT: i32 = 0x10;
const VK_CONTROL: i32 = 0x11;
const VK_MENU: i32 = 0x12;
const VK_LWIN: i32 = 0x5B;
const VK_RWIN: i32 = 0x5C;

const WS_POPUP: u32 = 0x8000_0000;
const WS_CAPTION: u32 = 0x00C0_0000;
const WS_SYSMENU: u32 = 0x0008_0000;
const WS_OVERLAPPEDWINDOW: u32 = 0x00CF_0000;
const WS_MAXIMIZEBOX: u32 = 0x0001_0000;
const WS_THICKFRAME: u32 = 0x0004_0000;

const SW_NORMAL: i32 = 1;
const SM_CXSCREEN: i32 = 0;
const SM_CYSCREEN: i32 = 1;
const TME_LEAVE: u32 = 0x0000_0002;
const HOVER_DEFAULT: u32 = 0xFFFF_FFFF;
const SIZE_MINIMIZED: usize = 1;

const SRCCOPY: u32 = 0x00CC_0020;
const DIB_RGB_COLORS: u32 = 0;
const BI_BITFIELDS: u32 = 3;
const PM_REMOVE: u32 = 1;

#[repr(C)]
struct Point {
    x: i32,
    y: i32,
}

#[repr(C)]
struct Rect {
    left: i32,
    top: i32,
    right: i32,
    bottom: i32,
}

type WndProc = unsafe extern "system" fn(*mut c_void, u32, usize, isize) -> isize;

#[repr(C)]
struct WndClassA {
    style: u32,
    lpfn_wnd_proc: Option<WndProc>,
    cb_cls_extra: i32,
    cb_wnd_extra: i32,
    h_instance: *mut c_void,
    h_icon: *mut c_void,
    h_cursor: *mut c_void,
    hbr_background: *mut c_void,
    lpsz_menu_name: *const i8,
    lpsz_class_name: *const i8,
}

#[repr(C)]
struct Msg {
    hwnd: *mut c_void,
    message: u32,
    w_param: usize,
    l_param: isize,
    time: u32,
    pt: Point,
}

#[repr(C)]
struct TrackMouseEventData {
    cb_size: u32,
    dw_flags: u32,
    hwnd_track: *mut c_void,
    dw_hover_time: u32,
}

#[repr(C)]
struct BitmapInfoHeader {
    bi_size: u32,
    bi_width: i32,
    bi_height: i32,
    bi_planes: u16,
    bi_bit_count: u16,
    bi_compression: u32,
    bi_size_image: u32,
    bi_x_pels_per_meter: i32,
    bi_y_pels_per_meter: i32,
    bi_clr_used: u32,
    bi_clr_important: u32,
}

#[repr(C)]
struct BitmapInfo {
    header: BitmapInfoHeader,
    masks: [u32; 3],
}

impl BitmapInfo {
    const fn new() -> Self {
        BitmapInfo {
            header: BitmapInfoHeader {
                bi_size: size_of::<BitmapInfoHeader>() as u32,
                bi_width: 0,
                bi_height: 0,
                bi_planes: 1,
                bi_bit_count: 32,
                bi_compression: BI_BITFIELDS,
                bi_size_image: 0,
                bi_x_pels_per_meter: 0,
                bi_y_pels_per_meter: 0,
                bi_clr_used: 0,
                bi_clr_important: 0,
            },
            masks: [0x00FF_0000, 0x0000_FF00, 0x0000_00FF],
        }
    }
}

#[link(name = "user32")]
extern "system" {
    fn RegisterClassA(wc: *const WndClassA) -> u16;
    fn CreateWindowExA(
        ex_style: u32,
        class_name: *const i8,
        window_name: *const i8,
        style: u32,
        x: i32,
        y: i32,
        width: i32,
        height: i32,
        parent: *mut c_void,
        menu: *mut c_void,
        instance: *mut c_void,
        param: *mut c_void,
    ) -> *mut c_void;
    fn ShowWindow(hwnd: *mut c_void, cmd_show: i32) -> i32;
    fn DestroyWindow(hwnd: *mut c_void) -> i32;
    fn DefWindowProcA(hwnd: *mut c_void, msg: u32, w_param: usize, l_param: isize) -> isize;
    fn GetDC(hwnd: *mut c_void) -> *mut c_void;
    fn ReleaseDC(hwnd: *mut c_void, hdc: *mut c_void) -> i32;
    fn LoadCursorA(instance: *mut c_void, name: *const i8) -> *mut c_void;
    fn GetSystemMetrics(index: i32) -> i32;
    fn AdjustWindowRect(rect: *mut Rect, style: u32, menu: i32) -> i32;
    fn InvalidateRect(hwnd: *mut c_void, rect: *const Rect, erase: i32) -> i32;
    fn SendMessageA(hwnd: *mut c_void, msg: u32, w_param: usize, l_param: isize) -> isize;
    fn PeekMessageA(
        msg: *mut Msg,
        hwnd: *mut c_void,
        min: u32,
        max: u32,
        remove: u32,
    ) -> i32;
    fn TranslateMessage(msg: *const Msg) -> i32;
    fn DispatchMessageA(msg: *const Msg) -> isize;
    fn GetKeyState(vk: i32) -> i16;
    fn TrackMouseEvent(data: *mut TrackMouseEventData) -> i32;
    fn ValidateRect(hwnd: *mut c_void, rect: *const Rect) -> i32;
}

#[link(name = "gdi32")]
extern "system" {
    fn StretchDIBits(
        hdc: *mut c_void,
        x_dest: i32,
        y_dest: i32,
        w_dest: i32,
        h_dest: i32,
        x_src: i32,
        y_src: i32,
        w_src: i32,
        h_src: i32,
        bits: *const c_void,
        bmi: *const c_void,
        usage: u32,
        rop: u32,
    ) -> i32;
}

static mut WIDTH: i32 = 0;
static mut HEIGHT: i32 = 0;
static mut DEPTH: i32 = 0;
static mut SCALE: i32 = 1;
static mut WND: *mut c_void = ptr::null_mut();
static mut HDC: *mut c_void = ptr::null_mut();
static mut BITMAP_INFO: BitmapInfo = BitmapInfo::new();
static mut CONVERTED: Vec<u8> = Vec::new();
static mut ACTIVE_PAL: Option<Vec<u8>> = None;
static mut HANDLER: Option<ZeroHandler> = None;
static mut MOUSE_INSIDE: bool = false;

fn zero_modifiers(w_param: usize, is_mouse: bool) -> i32 {
    unsafe {
        let mut mods = 0;
        if is_mouse {
            if w_param & MK_SHIFT != 0 {
                mods |= SHIFT;
            }
            if w_param & MK_CONTROL != 0 {
                mods |= CONTROL;
            }
        } else {
            if GetKeyState(VK_SHIFT) as u16 & 0x8000 != 0 {
                mods |= SHIFT;
            }
            if GetKeyState(VK_CONTROL) as u16 & 0x8000 != 0 {
                mods |= CONTROL;
            }
        }
        if GetKeyState(VK_MENU) as u16 & 0x8000 != 0 {
            mods |= ALT;
        }
        if (GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) as u16 & 0x8000 != 0 {
            mods |= SUPER;
        }
        mods
    }
}

fn emit(event_type: i32, p1: i32, p2: i32) {
    unsafe {
        if let Some(handler) = HANDLER {
            handler(event_type, p1, p2);
        }
    }
}

unsafe extern "system" fn wnd_proc(hwnd: *mut c_void, message: u32, w_param: usize, l_param: isize) -> isize {
    match message {
        WM_PAINT => {
            if !CONVERTED.is_empty() {
                StretchDIBits(
                    HDC,
                    0,
                    0,
                    WIDTH * SCALE,
                    HEIGHT * SCALE,
                    0,
                    0,
                    WIDTH,
                    HEIGHT,
                    CONVERTED.as_ptr() as *const c_void,
                    &BITMAP_INFO as *const BitmapInfo as *const c_void,
                    DIB_RGB_COLORS,
                    SRCCOPY,
                );
            }
            ValidateRect(hwnd, ptr::null());
            0
        }
        WM_KEYDOWN | WM_KEYUP => {
            let event_type = if message == WM_KEYDOWN { KEY_DOWN } else { KEY_UP };
            emit(event_type, w_param as i32, zero_modifiers(0, false));
            0
        }
        WM_LBUTTONDOWN | WM_LBUTTONUP | WM_RBUTTONDOWN | WM_RBUTTONUP
        | WM_MBUTTONDOWN | WM_MBUTTONUP => {
            let down = matches!(message, WM_LBUTTONDOWN | WM_RBUTTONDOWN | WM_MBUTTONDOWN);
            let button = match message {
                WM_LBUTTONDOWN | WM_LBUTTONUP => MOUSE_LEFT,
                WM_RBUTTONDOWN | WM_RBUTTONUP => MOUSE_RIGHT,
                _ => MOUSE_MIDDLE,
            };
            emit(
                if down { MOUSE_DOWN } else { MOUSE_UP },
                button,
                zero_modifiers(w_param, true),
            );
            0
        }
        WM_MOUSEMOVE => {
            if HANDLER.is_some() {
                if !MOUSE_INSIDE {
                    MOUSE_INSIDE = true;
                    emit(MOUSE_ENTER, 0, 0);
                }
                let mut tme = TrackMouseEventData {
                    cb_size: size_of::<TrackMouseEventData>() as u32,
                    dw_flags: TME_LEAVE,
                    hwnd_track: hwnd,
                    dw_hover_time: HOVER_DEFAULT,
                };
                TrackMouseEvent(&mut tme);
                let s = if SCALE > 0 { SCALE } else { 1 };
                let x = ((l_param as usize & 0xFFFF) as u16 as i16 as i32) / s;
                let y = (((l_param as usize >> 16) & 0xFFFF) as u16 as i16 as i32) / s;
                emit(MOUSE_MOVE, x, y);
            }
            0
        }
        WM_MOUSELEAVE => {
            if HANDLER.is_some() && MOUSE_INSIDE {
                MOUSE_INSIDE = false;
                emit(MOUSE_LEAVE, 0, 0);
            }
            0
        }
        WM_SIZE => {
            if HANDLER.is_some() && w_param != SIZE_MINIMIZED {
                let w = (l_param as usize & 0xFFFF) as i32;
                let h = ((l_param as usize >> 16) & 0xFFFF) as i32;
                emit(RESIZE, w, h);
            }
            0
        }
        WM_CLOSE => {
            zero_close();
            std::process::exit(0);
        }
        _ => DefWindowProcA(hwnd, message, w_param, l_param),
    }
}

pub fn zero_open(title: &str, width: i32, height: i32, depth: i32, scale: i32) {
    unsafe {
        if !WND.is_null() {
            zero_close();
        }
        WIDTH = width;
        HEIGHT = height;
        DEPTH = if depth == 1 { 1 } else if depth == 3 { 3 } else { 4 };
        SCALE = if scale > 0 { scale } else { 1 };
        ACTIVE_PAL = None;
        MOUSE_INSIDE = false;

        let c_title = CString::new(title).unwrap_or_else(|_| CString::new("Zero").unwrap());
        let wc = WndClassA {
            style: 0x0002 | 0x0001 | 0x0020, // CS_HREDRAW|CS_VREDRAW|CS_OWNDC
            lpfn_wnd_proc: Some(wnd_proc),
            cb_cls_extra: 0,
            cb_wnd_extra: 0,
            h_instance: ptr::null_mut(),
            h_icon: ptr::null_mut(),
            h_cursor: LoadCursorA(ptr::null_mut(), 32512usize as *const i8),
            hbr_background: ptr::null_mut(),
            lpsz_menu_name: ptr::null(),
            lpsz_class_name: c_title.as_ptr(),
        };
        RegisterClassA(&wc);

        let mut rect = Rect {
            left: 0,
            top: 0,
            right: WIDTH * SCALE,
            bottom: HEIGHT * SCALE,
        };
        AdjustWindowRect(&mut rect, WS_POPUP | WS_SYSMENU | WS_CAPTION, 0);
        rect.right -= rect.left;
        rect.bottom -= rect.top;

        let pos_x = (GetSystemMetrics(SM_CXSCREEN) - rect.right) >> 1;
        let pos_y = (GetSystemMetrics(SM_CYSCREEN) - rect.bottom) >> 1;
        let style = WS_OVERLAPPEDWINDOW & !WS_MAXIMIZEBOX & !WS_THICKFRAME;
        WND = CreateWindowExA(
            0,
            c_title.as_ptr(),
            c_title.as_ptr(),
            style,
            pos_x,
            pos_y,
            rect.right,
            rect.bottom,
            ptr::null_mut(),
            ptr::null_mut(),
            ptr::null_mut(),
            ptr::null_mut(),
        );
        ShowWindow(WND, SW_NORMAL);

        BITMAP_INFO = BitmapInfo::new();
        BITMAP_INFO.header.bi_width = WIDTH;
        BITMAP_INFO.header.bi_height = -HEIGHT;
        BITMAP_INFO.masks = [0x00FF_0000, 0x0000_FF00, 0x0000_00FF];
        CONVERTED = vec![0u8; (WIDTH * HEIGHT * 4) as usize];
        HDC = GetDC(WND);
    }
}

pub fn zero_update(fb: &[u8], palette: Option<&[u8]>) -> bool {
    unsafe {
        if WND.is_null() || CONVERTED.is_empty() {
            return false;
        }
        if let Some(pal) = palette {
            ACTIVE_PAL = Some(pal.to_vec());
        }
        let pixels = (WIDTH * HEIGHT) as usize;
        if DEPTH == 1 {
            let pal = match &ACTIVE_PAL {
                Some(p) => p.clone(),
                None => return false,
            };
            for i in 0..pixels {
                let idx = fb[i] as usize;
                CONVERTED[i * 4] = pal[idx * 3 + 2];
                CONVERTED[i * 4 + 1] = pal[idx * 3 + 1];
                CONVERTED[i * 4 + 2] = pal[idx * 3];
                CONVERTED[i * 4 + 3] = 255;
            }
        } else if DEPTH == 3 {
            for i in 0..pixels {
                CONVERTED[i * 4] = fb[i * 3 + 2];
                CONVERTED[i * 4 + 1] = fb[i * 3 + 1];
                CONVERTED[i * 4 + 2] = fb[i * 3];
                CONVERTED[i * 4 + 3] = 255;
            }
        } else {
            for i in 0..pixels {
                CONVERTED[i * 4] = fb[i * 4 + 2];
                CONVERTED[i * 4 + 1] = fb[i * 4 + 1];
                CONVERTED[i * 4 + 2] = fb[i * 4];
                CONVERTED[i * 4 + 3] = fb[i * 4 + 3];
            }
        }

        InvalidateRect(WND, ptr::null(), 1);
        SendMessageA(WND, WM_PAINT, 0, 0);
        let mut msg: Msg = std::mem::zeroed();
        while PeekMessageA(&mut msg, WND, 0, 0, PM_REMOVE) != 0 {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        std::thread::yield_now();
        true
    }
}

pub fn zero_events(handler: Option<ZeroHandler>) {
    unsafe {
        HANDLER = handler;
    }
}

pub fn zero_close() {
    unsafe {
        if !WND.is_null() {
            if !HDC.is_null() {
                ReleaseDC(WND, HDC);
                HDC = ptr::null_mut();
            }
            DestroyWindow(WND);
            WND = ptr::null_mut();
        }
        CONVERTED = Vec::new();
        ACTIVE_PAL = None;
        MOUSE_INSIDE = false;
    }
}

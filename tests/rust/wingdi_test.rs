#![allow(static_mut_refs)]

#[path = "../../src/rust/wingdi/zero.rs"]
mod zero;

use std::ffi::{c_void, CString};

#[link(name = "user32")]
extern "system" {
    fn FindWindowA(class_name: *const i8, window_name: *const i8) -> *mut c_void;
    fn SendMessageA(hwnd: *mut c_void, msg: u32, w_param: usize, l_param: isize) -> isize;
    fn PostMessageA(hwnd: *mut c_void, msg: u32, w_param: usize, l_param: isize) -> i32;
}

#[link(name = "gdi32")]
extern "system" {
    fn GetDC(hwnd: *mut c_void) -> *mut c_void;
    fn ReleaseDC(hwnd: *mut c_void, hdc: *mut c_void) -> i32;
    fn GetPixel(hdc: *mut c_void, x: i32, y: i32) -> u32;
}

const WM_KEYDOWN: u32 = 0x0100;
const WM_KEYUP: u32 = 0x0101;
const WM_SIZE: u32 = 0x0005;
const WM_LBUTTONDOWN: u32 = 0x0201;
const WM_MOUSEMOVE: u32 = 0x0200;
const WM_MOUSELEAVE: u32 = 0x02A3;
const SIZE_RESTORED: usize = 0;

static mut EVENTS: Vec<(i32, i32, i32)> = Vec::new();

fn handler(t: i32, p1: i32, p2: i32) {
    unsafe {
        EVENTS.push((t, p1, p2));
    }
}

fn clear_events() {
    unsafe {
        EVENTS.clear();
    }
}

fn events() -> Vec<(i32, i32, i32)> {
    unsafe { EVENTS.clone() }
}

fn lparam(x: i32, y: i32) -> isize {
    (((y as usize) << 16) | ((x as usize) & 0xFFFF)) as isize
}

fn check(cond: bool, msg: &str, checks: &mut usize) {
    *checks += 1;
    assert!(cond, "{}", msg);
}

fn check_pixel(hdc: *mut c_void, x: i32, y: i32, r: u32, g: u32, b: u32, checks: &mut usize, msg: &str) {
    let expected = r | (g << 8) | (b << 16);
    let actual = unsafe { GetPixel(hdc, x, y) };
    *checks += 1;
    assert!(actual == expected, "{}: ({},{}) got {:#x} expected {:#x}", msg, x, y, actual, expected);
}

fn window_for(title: &CString) -> *mut c_void {
    unsafe { FindWindowA(title.as_ptr(), title.as_ptr()) }
}

fn main() {
    let mut checks = 0usize;

    // RGB depth 3 scale 2
    let fb3 = [
        255u8, 0, 0, 0, 255, 0,
        0, 0, 255, 255, 255, 255,
    ];
    let t3 = CString::new("RustZeroTest3").unwrap();
    zero::zero_open("RustZeroTest3", 2, 2, 3, 2);
    let wnd = window_for(&t3);
    check(!wnd.is_null(), "window created", &mut checks);
    check(zero::zero_update(&fb3, None), "RGB update", &mut checks);
    let hdc = unsafe { GetDC(wnd) };
    check_pixel(hdc, 0, 0, 255, 0, 0, &mut checks, "top-left red");
    check_pixel(hdc, 1, 1, 255, 0, 0, &mut checks, "scaled red");
    check_pixel(hdc, 2, 0, 0, 255, 0, &mut checks, "top-right green");
    check_pixel(hdc, 0, 2, 0, 0, 255, &mut checks, "bottom-left blue");
    check_pixel(hdc, 2, 2, 255, 255, 255, &mut checks, "bottom-right white");
    unsafe { ReleaseDC(wnd, hdc); }
    zero::zero_close();

    // RGBA depth 4
    let fb4 = [
        255u8, 0, 0, 255, 0, 255, 0, 128,
        0, 0, 255, 64, 255, 255, 0, 255,
    ];
    let t4 = CString::new("RustZeroTest4").unwrap();
    zero::zero_open("RustZeroTest4", 2, 2, 4, 1);
    let wnd = window_for(&t4);
    check(zero::zero_update(&fb4, None), "RGBA update", &mut checks);
    let hdc = unsafe { GetDC(wnd) };
    check_pixel(hdc, 0, 0, 255, 0, 0, &mut checks, "RGBA red");
    check_pixel(hdc, 1, 0, 0, 255, 0, &mut checks, "RGBA green");
    check_pixel(hdc, 0, 1, 0, 0, 255, &mut checks, "RGBA blue");
    check_pixel(hdc, 1, 1, 255, 255, 0, &mut checks, "RGBA yellow");
    unsafe { ReleaseDC(wnd, hdc); }
    zero::zero_close();

    // Indexed palette + reuse + guard
    let idx = [0u8, 1, 2, 3];
    let idx2 = [3u8, 2, 1, 0];
    let mut pal = vec![0u8; 256 * 3];
    pal[0..3].copy_from_slice(&[255, 0, 0]);
    pal[3..6].copy_from_slice(&[0, 255, 0]);
    pal[6..9].copy_from_slice(&[0, 0, 255]);
    pal[9..12].copy_from_slice(&[255, 255, 255]);
    let ti = CString::new("RustZeroTestI").unwrap();
    zero::zero_open("RustZeroTestI", 2, 2, 1, 1);
    let wnd = window_for(&ti);
    check(zero::zero_update(&idx, Some(&pal)), "indexed update", &mut checks);
    let hdc = unsafe { GetDC(wnd) };
    check_pixel(hdc, 0, 0, 255, 0, 0, &mut checks, "indexed red");
    check_pixel(hdc, 1, 0, 0, 255, 0, &mut checks, "indexed green");
    check_pixel(hdc, 0, 1, 0, 0, 255, &mut checks, "indexed blue");
    check_pixel(hdc, 1, 1, 255, 255, 255, &mut checks, "indexed white");
    check(zero::zero_update(&idx2, None), "palette reuse", &mut checks);
    check_pixel(hdc, 0, 0, 255, 255, 255, &mut checks, "reuse white");
    check_pixel(hdc, 1, 1, 255, 0, 0, &mut checks, "reuse red");
    unsafe { ReleaseDC(wnd, hdc); }
    zero::zero_close();

    let tig = CString::new("RustZeroTestGuard").unwrap();
    zero::zero_open("RustZeroTestGuard", 2, 2, 1, 1);
    check(!zero::zero_update(&idx, None), "indexed guard", &mut checks);
    let wndg = window_for(&tig);
    check(!wndg.is_null(), "guard window", &mut checks);
    zero::zero_close();

    // Events
    let te = CString::new("RustZeroTestE").unwrap();
    zero::zero_open("RustZeroTestE", 2, 2, 4, 2);
    let wnd = window_for(&te);
    let _ = zero::zero_update(&fb4, None); // drain startup messages
    zero::zero_events(Some(handler));
    clear_events();

    unsafe { SendMessageA(wnd, WM_KEYDOWN, 'A' as usize, 0); }
    let ev = events();
    check(ev.len() == 1 && ev[0].0 == zero::KEY_DOWN && ev[0].1 == 'A' as i32,
          "key down", &mut checks);
    unsafe { SendMessageA(wnd, WM_KEYUP, 'B' as usize, 0); }
    let ev = events();
    check(ev.len() == 2 && ev[1].0 == zero::KEY_UP && ev[1].1 == 'B' as i32,
          "key up", &mut checks);

    clear_events();
    unsafe { SendMessageA(wnd, WM_LBUTTONDOWN, (0x0004 | 0x0008) as usize, lparam(10, 6)); }
    let ev = events();
    check(ev.len() == 1 && ev[0].0 == zero::MOUSE_DOWN && ev[0].1 == zero::MOUSE_LEFT &&
          ev[0].2 == (zero::SHIFT | zero::CONTROL), "mouse down modifiers", &mut checks);

    clear_events();
    unsafe { SendMessageA(wnd, WM_MOUSEMOVE, 0, lparam(10, 6)); }
    let ev = events();
    check(ev.len() == 2 && ev[0].0 == zero::MOUSE_ENTER && ev[1].0 == zero::MOUSE_MOVE &&
          ev[1].1 == 5 && ev[1].2 == 3, "mouse move scaled + enter", &mut checks);
    clear_events();
    unsafe { SendMessageA(wnd, WM_MOUSELEAVE, 0, 0); }
    check(events() == vec![(zero::MOUSE_LEAVE, 0, 0)], "mouse leave", &mut checks);
    clear_events();
    unsafe { SendMessageA(wnd, WM_SIZE, SIZE_RESTORED, lparam(320, 240)); }
    check(events() == vec![(zero::RESIZE, 320, 240)], "resize", &mut checks);

    clear_events();
    unsafe { PostMessageA(wnd, WM_KEYDOWN, 'C' as usize, 0); }
    check(zero::zero_update(&fb4, None), "update pump", &mut checks);
    check(events().iter().any(|e| e.0 == zero::KEY_DOWN && e.1 == 'C' as i32), "posted key processed", &mut checks);

    zero::zero_events(None);
    clear_events();
    unsafe { SendMessageA(wnd, WM_KEYDOWN, 'D' as usize, 0); }
    check(events().is_empty(), "handler cleared", &mut checks);
    zero::zero_close();

    println!("rust/wingdi: {} checks, 0 failed", checks);
}

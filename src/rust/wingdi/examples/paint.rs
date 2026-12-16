#![allow(static_mut_refs)]

#[path = "../zero.rs"]
mod zero;

use std::sync::atomic::{AtomicBool, Ordering};

static RUN: AtomicBool = AtomicBool::new(true);
static DRAWING: AtomicBool = AtomicBool::new(false);

fn handler(event_type: i32, p1: i32, p2: i32) {
    match event_type {
        zero::KEY_DOWN => RUN.store(false, Ordering::Relaxed),
        zero::MOUSE_DOWN => DRAWING.store(true, Ordering::Relaxed),
        zero::MOUSE_UP => DRAWING.store(false, Ordering::Relaxed),
        zero::MOUSE_MOVE => {
            if DRAWING.load(Ordering::Relaxed) && p1 >= 0 && p1 < 256 && p2 >= 0 && p2 < 256 {
                let i = ((p2 * 256 + p1) * 4) as usize;
                unsafe {
                    for k in 0..4 {
                        FB[i + k] = 255;
                    }
                }
            }
        }
        _ => {}
    }
}

static mut FB: [u8; 256 * 256 * 4] = [0; 256 * 256 * 4];

fn main() {
    zero::zero_open("Zero Rust wingdi - Paint example", 256, 256, 4, 1);
    zero::zero_events(Some(handler));
    while RUN.load(Ordering::Relaxed) {
        let fb = unsafe { &FB };
        zero::zero_update(fb, None);
    }
    zero::zero_close();
}

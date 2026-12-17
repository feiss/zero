#[path = "zero.rs"]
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
    zero::zero_open("Zero SDL2 demo", w as i32, h as i32, 4, 2);
    zero::zero_events(Some(on_event));
    while RUNNING.load(Ordering::Relaxed) {
        if !zero::zero_update(&fb, None) {
            break;
        }
    }
    zero::zero_close();
}

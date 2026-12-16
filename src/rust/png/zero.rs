//! ZERO PNG backend - writes frames to PNG files using only the Rust standard library.

#![allow(dead_code)]

use std::fs::File;
use std::io::Write;
use std::sync::{Mutex, OnceLock};

pub const RESIZE: i32 = 1;
pub const KEY_DOWN: i32 = 2;
pub const KEY_UP: i32 = 3;
pub const MOUSE_DOWN: i32 = 4;
pub const MOUSE_UP: i32 = 5;
pub const MOUSE_MOVE: i32 = 6;
pub const MOUSE_ENTER: i32 = 7;
pub const MOUSE_LEAVE: i32 = 8;

struct State {
    width: usize,
    height: usize,
    depth: i32,
    scale: usize,
    filename: String,
    palette: Option<Vec<u8>>,
}

impl State {
    const fn new() -> Self {
        State {
            width: 1,
            height: 1,
            depth: 3,
            scale: 1,
            filename: String::new(),
            palette: None,
        }
    }
}

static STATE: OnceLock<Mutex<State>> = OnceLock::new();

fn state() -> &'static Mutex<State> {
    STATE.get_or_init(|| Mutex::new(State::new()))
}

fn crc32(data: &[u8]) -> u32 {
    let mut crc = 0xFFFF_FFFFu32;
    for &byte in data {
        crc ^= byte as u32;
        for _ in 0..8 {
            if crc & 1 != 0 {
                crc = (crc >> 1) ^ 0xEDB8_8320;
            } else {
                crc >>= 1;
            }
        }
    }
    !crc
}

fn adler32(data: &[u8]) -> u32 {
    let mut a: u32 = 1;
    let mut b: u32 = 0;
    for &byte in data {
        a = (a + byte as u32) % 65521;
        b = (b + a) % 65521;
    }
    (b << 16) | a
}

fn chunk(tag: &[u8; 4], data: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(data.len() + 12);
    out.extend_from_slice(&(data.len() as u32).to_be_bytes());
    out.extend_from_slice(tag);
    out.extend_from_slice(data);
    let mut check = Vec::with_capacity(tag.len() + data.len());
    check.extend_from_slice(tag);
    check.extend_from_slice(data);
    out.extend_from_slice(&crc32(&check).to_be_bytes());
    out
}

fn zlib_store(raw: &[u8]) -> Vec<u8> {
    let mut out = vec![0x78, 0x01];
    let mut offset = 0usize;
    loop {
        let remaining = raw.len() - offset;
        let len = remaining.min(65535);
        let is_final = offset + len == raw.len();
        out.push(if is_final { 1 } else { 0 });
        let len16 = len as u16;
        out.extend_from_slice(&len16.to_le_bytes());
        out.extend_from_slice(&(!len16).to_le_bytes());
        out.extend_from_slice(&raw[offset..offset + len]);
        offset += len;
        if is_final {
            break;
        }
    }
    out.extend_from_slice(&adler32(raw).to_be_bytes());
    out
}

fn write_png(filename: &str, width: usize, height: usize, channels: usize, pixels: &[u8]) -> bool {
    let color_type: u8 = if channels == 3 { 2 } else { 6 };
    let stride = width * channels;
    let mut raw = Vec::with_capacity(height * (stride + 1));
    for y in 0..height {
        raw.push(0);
        raw.extend_from_slice(&pixels[y * stride..(y + 1) * stride]);
    }

    let mut data = Vec::new();
    data.extend_from_slice(b"\x89PNG\r\n\x1a\n");
    let mut ihdr = Vec::with_capacity(13);
    ihdr.extend_from_slice(&(width as u32).to_be_bytes());
    ihdr.extend_from_slice(&(height as u32).to_be_bytes());
    ihdr.push(8);
    ihdr.push(color_type);
    ihdr.push(0);
    ihdr.push(0);
    ihdr.push(0);
    data.extend_from_slice(&chunk(b"IHDR", &ihdr));
    data.extend_from_slice(&chunk(b"IDAT", &zlib_store(&raw)));
    data.extend_from_slice(&chunk(b"IEND", &[]));

    match File::create(filename) {
        Ok(mut file) => file.write_all(&data).is_ok(),
        Err(_) => false,
    }
}

fn scale_pixels(pixels: &[u8], width: usize, height: usize, channels: usize, scale: usize) -> Vec<u8> {
    if scale <= 1 {
        return pixels.to_vec();
    }
    let dst_w = width * scale;
    let dst_h = height * scale;
    let mut out = vec![0u8; dst_w * dst_h * channels];
    for y in 0..dst_h {
        let sy = y / scale;
        for x in 0..dst_w {
            let sx = x / scale;
            let src = (sy * width + sx) * channels;
            let dst = (y * dst_w + x) * channels;
            out[dst..dst + channels].copy_from_slice(&pixels[src..src + channels]);
        }
    }
    out
}

pub fn zero_open(target: &str, width: i32, height: i32, depth: i32, scale: i32) {
    let mut st = state().lock().unwrap();
    st.width = if width <= 0 { 1 } else { width as usize };
    st.height = if height <= 0 { 1 } else { height as usize };
    st.depth = if depth == 1 { 1 } else if depth == 4 { 4 } else { 3 };
    st.scale = if scale <= 0 { 1 } else { scale as usize };
    st.filename = target.to_string();
    st.palette = None;
}

pub fn zero_update(framebuffer: &[u8], palette: Option<&[u8]>) -> bool {
    let mut st = state().lock().unwrap();
    if let Some(pal) = palette {
        st.palette = Some(pal.to_vec());
    }
    let width = st.width;
    let height = st.height;
    let depth = st.depth;
    let scale = st.scale;
    let filename = st.filename.clone();

    let (channels, pixels): (usize, Vec<u8>) = if depth == 1 {
        let pal = match &st.palette {
            Some(p) => p.clone(),
            None => return false,
        };
        let mut rgba = vec![0u8; width * height * 4];
        for i in 0..width * height {
            let idx = framebuffer[i] as usize;
            rgba[i * 4] = pal[idx * 3];
            rgba[i * 4 + 1] = pal[idx * 3 + 1];
            rgba[i * 4 + 2] = pal[idx * 3 + 2];
            rgba[i * 4 + 3] = 255;
        }
        (4, scale_pixels(&rgba, width, height, 4, scale))
    } else if depth == 3 {
        (3, scale_pixels(framebuffer, width, height, 3, scale))
    } else {
        (4, scale_pixels(framebuffer, width, height, 4, scale))
    };

    write_png(&filename, width * scale, height * scale, channels, &pixels)
}

pub fn zero_close() {
    state().lock().unwrap().palette = None;
}

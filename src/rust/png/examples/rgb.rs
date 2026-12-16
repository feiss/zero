#[path = "../zero.rs"]
mod zero;

fn main() {
    let w = 256usize;
    let h = 256usize;
    let mut fb = vec![0u8; w * h * 3];
    for y in 0..h {
        for x in 0..w {
            let i = (y * w + x) * 3;
            fb[i] = y as u8;
            fb[i + 1] = x as u8;
            fb[i + 2] = (255 - x) as u8;
        }
    }
    zero::zero_open("rgb.png", w as i32, h as i32, 3, 1);
    zero::zero_update(&fb, None);
}

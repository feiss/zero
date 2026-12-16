#[path = "../../src/rust/png/zero.rs"]
mod zero;

fn check(cond: bool, msg: &str, checks: &mut usize) {
    *checks += 1;
    assert!(cond, "{}", msg);
}

fn main() {
    let mut checks = 0usize;

    let fb_rgb = [
        255u8, 0, 0, 0, 255, 0,
        0, 0, 255, 10, 20, 30,
    ];
    zero::zero_open("rust_png_rgb.png", 2, 2, 3, 2);
    check(zero::zero_update(&fb_rgb, None), "RGB update", &mut checks);

    let fb_rgba = [
        100u8, 0, 0, 255, 0, 100, 0, 128,
        0, 0, 100, 64, 10, 20, 30, 200,
    ];
    zero::zero_open("rust_png_rgba.png", 2, 2, 4, 1);
    check(zero::zero_update(&fb_rgba, None), "RGBA update", &mut checks);

    let idx = [0u8, 1, 2, 3];
    let idx2 = [3u8, 2, 1, 0];
    let mut pal = vec![0u8; 256 * 3];
    pal[0..3].copy_from_slice(&[255, 0, 0]);
    pal[3..6].copy_from_slice(&[0, 255, 0]);
    pal[6..9].copy_from_slice(&[0, 0, 255]);
    pal[9..12].copy_from_slice(&[10, 20, 30]);
    zero::zero_open("rust_png_indexed.png", 2, 2, 1, 1);
    check(!zero::zero_update(&idx, None), "indexed without palette guard", &mut checks);
    check(zero::zero_update(&idx, Some(&pal)), "indexed with palette", &mut checks);
    check(zero::zero_update(&idx2, None), "indexed palette reuse", &mut checks);

    zero::zero_open("rust_png_guard.png", 2, 2, 1, 1);
    check(!zero::zero_update(&idx, None), "palette reset on open", &mut checks);
    zero::zero_close();

    println!("rust/png: {} checks, 0 failed", checks);
}

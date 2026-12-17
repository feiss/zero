#import "Basic";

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
}

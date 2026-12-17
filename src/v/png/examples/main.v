fn main() {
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
}

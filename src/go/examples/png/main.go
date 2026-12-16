package main

import (
	zero "github.com/feiss/zero/src/go/png"
)

func main() {
	const w, h = 256, 256
	fb := make([]byte, w*h*3)
	for y := 0; y < h; y++ {
		for x := 0; x < w; x++ {
			i := (y*w + x) * 3
			fb[i+0] = byte(y)
			fb[i+1] = byte(x)
			fb[i+2] = byte(255 - x)
		}
	}
	zero.Open("rgb.png", w, h, 3, 1)
	zero.Update(fb, nil)
	zero.Close()
}

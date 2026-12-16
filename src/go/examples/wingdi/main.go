//go:build windows

package main

import (
	zero "github.com/feiss/zero/src/go/wingdi"
)

func main() {
	const w, h = 256, 256
	run := true
	drawing := false
	fb := make([]byte, w*h*4)
	zero.Open("Zero Go wingdi - Paint example", w, h, 4, 1)
	zero.Events(func(t, p1, p2 int) {
		switch t {
		case zero.KeyDown:
			run = false
		case zero.MouseDown:
			drawing = true
		case zero.MouseUp:
			drawing = false
		case zero.MouseMove:
			if drawing && p1 >= 0 && p1 < w && p2 >= 0 && p2 < h {
				i := (p2*w + p1) * 4
				fb[i], fb[i+1], fb[i+2], fb[i+3] = 255, 255, 255, 255
			}
		}
	})
	for run {
		if !zero.Update(fb, nil) {
			break
		}
	}
	zero.Close()
}

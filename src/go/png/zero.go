// Package zero implements the ZERO API PNG backend using only the Go standard library.
package zero

import (
	"image"
	"image/png"
	"os"
	"sync"
)

const (
	Resize     = 1
	KeyDown    = 2
	KeyUp      = 3
	MouseDown  = 4
	MouseUp    = 5
	MouseMove  = 6
	MouseEnter = 7
	MouseLeave = 8
)

type state struct {
	width    int
	height   int
	depth    int
	scale    int
	filename string
	palette  []byte
}

var mu sync.Mutex
var st = state{scale: 1, depth: 3}

// Open configures a PNG output file.
func Open(target string, width, height, depth, scale int) {
	mu.Lock()
	defer mu.Unlock()
	if width < 1 {
		width = 1
	}
	if height < 1 {
		height = 1
	}
	if scale < 1 {
		scale = 1
	}
	if depth != 1 && depth != 4 {
		depth = 3
	}
	st = state{
		width:    width,
		height:   height,
		depth:    depth,
		scale:    scale,
		filename: target,
	}
}

// Update converts framebuffer (indexed, RGB or RGBA) and writes a PNG file.
// A nil palette reuses the last palette supplied for an indexed output.
func Update(framebuffer []byte, palette []byte) bool {
	mu.Lock()
	defer mu.Unlock()
	if palette != nil {
		st.palette = append([]byte(nil), palette...)
	}

	outW := st.width * st.scale
	outH := st.height * st.scale
	img := image.NewNRGBA(image.Rect(0, 0, outW, outH))

	for y := 0; y < outH; y++ {
		sy := y / st.scale
		for x := 0; x < outW; x++ {
			sx := x / st.scale
			var r, g, b, a byte = 0, 0, 0, 255
			switch st.depth {
			case 1:
				if st.palette == nil {
					return false
				}
				idx := int(framebuffer[sy*st.width+sx])
				r = st.palette[idx*3+0]
				g = st.palette[idx*3+1]
				b = st.palette[idx*3+2]
			case 3:
				i := (sy*st.width + sx) * 3
				r, g, b = framebuffer[i], framebuffer[i+1], framebuffer[i+2]
			default:
				i := (sy*st.width + sx) * 4
				r, g, b, a = framebuffer[i], framebuffer[i+1], framebuffer[i+2], framebuffer[i+3]
			}
			o := img.PixOffset(x, y)
			img.Pix[o+0] = r
			img.Pix[o+1] = g
			img.Pix[o+2] = b
			img.Pix[o+3] = a
		}
	}

	f, err := os.Create(st.filename)
	if err != nil {
		return false
	}
	defer f.Close()
	if err := png.Encode(f, img); err != nil {
		return false
	}
	return true
}

// Close releases the cached palette.
func Close() {
	mu.Lock()
	defer mu.Unlock()
	st.palette = nil
}

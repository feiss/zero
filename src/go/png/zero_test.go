package zero

import (
	"image"
	"image/color"
	_ "image/png"
	"os"
	"path/filepath"
	"testing"
)

func pixelAt(img image.Image, x, y int) color.NRGBA {
	return color.NRGBAModel.Convert(img.At(x, y)).(color.NRGBA)
}

func decode(t *testing.T, path string) image.Image {
	t.Helper()
	f, err := os.Open(path)
	if err != nil {
		t.Fatalf("open %s: %v", path, err)
	}
	defer f.Close()
	img, _, err := image.Decode(f)
	if err != nil {
		t.Fatalf("decode %s: %v", path, err)
	}
	return img
}

func TestPNG(t *testing.T) {
	dir := t.TempDir()
	rgbPath := filepath.Join(dir, "rgb.png")
	Open(rgbPath, 2, 2, 3, 2)
	fbRGB := []byte{
		255, 0, 0, 0, 255, 0,
		0, 0, 255, 10, 20, 30,
	}
	if !Update(fbRGB, nil) {
		t.Fatal("RGB update failed")
	}
	img := decode(t, rgbPath)
	if img.Bounds().Dx() != 4 || img.Bounds().Dy() != 4 {
		t.Fatalf("unexpected RGB size %v", img.Bounds())
	}
	if got := pixelAt(img, 0, 0); got != (color.NRGBA{255, 0, 0, 255}) {
		t.Fatalf("RGB top-left = %#v", got)
	}
	if got := pixelAt(img, 3, 3); got != (color.NRGBA{10, 20, 30, 255}) {
		t.Fatalf("RGB bottom-right = %#v", got)
	}

	rgbaPath := filepath.Join(dir, "rgba.png")
	Open(rgbaPath, 2, 2, 4, 1)
	fbRGBA := []byte{
		100, 0, 0, 255, 0, 100, 0, 128,
		0, 0, 100, 64, 10, 20, 30, 200,
	}
	if !Update(fbRGBA, nil) {
		t.Fatal("RGBA update failed")
	}
	img = decode(t, rgbaPath)
	if got := pixelAt(img, 1, 0); got != (color.NRGBA{0, 100, 0, 128}) {
		t.Fatalf("RGBA pixel = %#v", got)
	}

	pal := make([]byte, 256*3)
	copy(pal[0:3], []byte{255, 0, 0})
	copy(pal[3:6], []byte{0, 255, 0})
	copy(pal[6:9], []byte{0, 0, 255})
	copy(pal[9:12], []byte{10, 20, 30})
	idxPath := filepath.Join(dir, "indexed.png")
	Open(idxPath, 2, 2, 1, 1)
	if Update([]byte{0, 1, 2, 3}, nil) {
		t.Fatal("indexed update without palette should fail")
	}
	if !Update([]byte{0, 1, 2, 3}, pal) {
		t.Fatal("indexed update with palette failed")
	}
	if !Update([]byte{3, 2, 1, 0}, nil) {
		t.Fatal("indexed palette reuse failed")
	}
	img = decode(t, idxPath)
	if got := pixelAt(img, 0, 0); got != (color.NRGBA{10, 20, 30, 255}) {
		t.Fatalf("indexed pixel = %#v", got)
	}

	guardPath := filepath.Join(dir, "guard.png")
	Open(guardPath, 2, 2, 1, 1)
	if Update([]byte{0, 1, 2, 3}, nil) {
		t.Fatal("palette should reset on Open")
	}
	if _, err := os.Stat(guardPath); err == nil {
		t.Fatal("guard file should not exist")
	}
	Close()
}

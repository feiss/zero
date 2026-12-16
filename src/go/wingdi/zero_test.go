//go:build windows

package zero

import (
	"syscall"
	"testing"
)

type ev struct{ typ, p1, p2 int }

var captured []ev

func record(t, p1, p2 int) {
	captured = append(captured, ev{t, p1, p2})
}

func checkPixel(t *testing.T, hdc uintptr, x, y int, r, g, b uint32) {
	t.Helper()
	procGetPixel := gdi32.NewProc("GetPixel")
	got, _, _ := procGetPixel.Call(hdc, uintptr(x), uintptr(y))
	want := r | (g << 8) | (b << 16)
	if got != uintptr(want) {
		t.Fatalf("pixel (%d,%d) got %#x want %#x", x, y, got, want)
	}
}

func lparam(x, y int) uintptr {
	return uintptr((y&0xFFFF)<<16 | (x & 0xFFFF))
}

func TestWingdi(t *testing.T) {
	fb3 := []byte{
		255, 0, 0, 0, 255, 0,
		0, 0, 255, 255, 255, 255,
	}
	Open("GoZeroTest3", 2, 2, 3, 2)
	if hwnd == 0 {
		t.Fatal("window not created")
	}
	if !Update(fb3, nil) {
		t.Fatal("RGB update failed")
	}
	checkPixel(t, hdc, 0, 0, 255, 0, 0)
	checkPixel(t, hdc, 1, 1, 255, 0, 0)
	checkPixel(t, hdc, 2, 0, 0, 255, 0)
	checkPixel(t, hdc, 0, 2, 0, 0, 255)
	checkPixel(t, hdc, 2, 2, 255, 255, 255)
	Close()

	fb4 := []byte{
		255, 0, 0, 255, 0, 255, 0, 128,
		0, 0, 255, 64, 255, 255, 0, 255,
	}
	Open("GoZeroTest4", 2, 2, 4, 1)
	if !Update(fb4, nil) {
		t.Fatal("RGBA update failed")
	}
	checkPixel(t, hdc, 0, 0, 255, 0, 0)
	checkPixel(t, hdc, 1, 0, 0, 255, 0)
	checkPixel(t, hdc, 0, 1, 0, 0, 255)
	checkPixel(t, hdc, 1, 1, 255, 255, 0)
	Close()

	pal := make([]byte, 256*3)
	copy(pal[0:3], []byte{255, 0, 0})
	copy(pal[3:6], []byte{0, 255, 0})
	copy(pal[6:9], []byte{0, 0, 255})
	copy(pal[9:12], []byte{255, 255, 255})
	idx := []byte{0, 1, 2, 3}
	idx2 := []byte{3, 2, 1, 0}
	Open("GoZeroTestI", 2, 2, 1, 1)
	if !Update(idx, pal) {
		t.Fatal("indexed update failed")
	}
	checkPixel(t, hdc, 0, 0, 255, 0, 0)
	checkPixel(t, hdc, 1, 0, 0, 255, 0)
	checkPixel(t, hdc, 0, 1, 0, 0, 255)
	checkPixel(t, hdc, 1, 1, 255, 255, 255)
	if !Update(idx2, nil) {
		t.Fatal("palette reuse failed")
	}
	checkPixel(t, hdc, 0, 0, 255, 255, 255)
	checkPixel(t, hdc, 1, 1, 255, 0, 0)
	Close()

	Open("GoZeroTestGuard", 2, 2, 1, 1)
	if Update(idx, nil) {
		t.Fatal("indexed without palette should fail")
	}
	Close()

	Open("GoZeroTestE", 2, 2, 4, 2)
	h := hwnd
	_ = Update(fb4, nil) // drain startup messages
	captured = nil
	Events(record)

	procSendMessageA.Call(h, wmKeyDown, 'A', 0)
	if len(captured) != 1 || captured[0] != (ev{KeyDown, 'A', 0}) {
		t.Fatalf("key down events = %#v", captured)
	}
	captured = nil
	procSendMessageA.Call(h, wmLButtonDown, mkShift|mkControl, lparam(10, 6))
	if len(captured) != 1 || captured[0] != (ev{MouseDown, MouseLeft, Shift | Control}) {
		t.Fatalf("mouse down events = %#v", captured)
	}
	captured = nil
	procSendMessageA.Call(h, wmMouseMove, 0, lparam(10, 6))
	if len(captured) != 2 || captured[0].typ != MouseEnter ||
		captured[1] != (ev{MouseMove, 5, 3}) {
		t.Fatalf("mouse move events = %#v", captured)
	}
	captured = nil
	procSendMessageA.Call(h, wmMouseLeave, 0, 0)
	if len(captured) != 1 || captured[0] != (ev{MouseLeave, 0, 0}) {
		t.Fatalf("mouse leave events = %#v", captured)
	}
	captured = nil
	procSendMessageA.Call(h, wmSize, 0, lparam(320, 240))
	if len(captured) != 1 || captured[0] != (ev{Resize, 320, 240}) {
		t.Fatalf("resize events = %#v", captured)
	}

	captured = nil
	procPostMessageA := user32.NewProc("PostMessageA")
	procPostMessageA.Call(h, wmKeyDown, 'C', 0)
	if !Update(fb4, nil) {
		t.Fatal("pump update failed")
	}
	found := false
	for _, e := range captured {
		if e.typ == KeyDown && e.p1 == 'C' {
			found = true
		}
	}
	if !found {
		t.Fatalf("posted key not dispatched: %#v", captured)
	}

	Events(nil)
	captured = nil
	procSendMessageA.Call(h, wmKeyDown, 'D', 0)
	if len(captured) != 0 {
		t.Fatalf("handler not cleared: %#v", captured)
	}
	Close()
}

var _ = syscall.NewLazyDLL

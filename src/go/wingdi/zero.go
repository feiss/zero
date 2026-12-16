//go:build windows

// Package zero implements the ZERO API with Win32 GDI using only the Go standard library.
package zero

import (
	"os"
	"runtime"
	"syscall"
	"unsafe"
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

const (
	Shift   = 1
	Control = 2
	Alt     = 4
	Super   = 8
)

const (
	MouseLeft   = 0
	MouseRight  = 1
	MouseMiddle = 2
)

const (
	wmPaint       = 0x000F
	wmClose       = 0x0010
	wmSize        = 0x0005
	wmKeyDown     = 0x0100
	wmKeyUp       = 0x0101
	wmMouseMove   = 0x0200
	wmLButtonDown = 0x0201
	wmLButtonUp   = 0x0202
	wmRButtonDown = 0x0204
	wmRButtonUp   = 0x0205
	wmMButtonDown = 0x0207
	wmMButtonUp   = 0x0208
	wmMouseLeave  = 0x02A3

	mkShift     = 0x0004
	mkControl   = 0x0008
	vkShift     = 0x10
	vkControl   = 0x11
	vkMenu      = 0x12
	vkLWin      = 0x5B
	vkRWin      = 0x5C
	wsPopup     = 0x80000000
	wsCaption   = 0x00C00000
	wsSysMenu   = 0x00080000
	wsOverlap   = 0x00CF0000
	wsMaxBox    = 0x00010000
	wsThick     = 0x00040000
	swNormal    = 1
	smCXScreen  = 0
	smCYScreen  = 1
	tmeLeave    = 0x00000002
	hoverDef    = 0xFFFFFFFF
	sizeMin     = 1
	srccopy     = 0x00CC0020
	dibRGB      = 0
	biBitfields = 3
	pmRemove    = 1
)

type rect struct {
	left, top, right, bottom int32
}

type point struct {
	x, y int32
}

type msg struct {
	hwnd    uintptr
	message uint32
	wParam  uintptr
	lParam  uintptr
	time    uint32
	pt      point
}

type wndClassA struct {
	style         uint32
	lpfnWndProc   uintptr
	cbClsExtra    int32
	cbWndExtra    int32
	hInstance     uintptr
	hIcon         uintptr
	hCursor       uintptr
	hbrBackground uintptr
	lpszMenuName  uintptr
	lpszClassName uintptr
}

type trackMouseEvent struct {
	cbSize      uint32
	dwFlags     uint32
	hwndTrack   uintptr
	dwHoverTime uint32
}

type bitmapInfoHeader struct {
	biSize          uint32
	biWidth         int32
	biHeight        int32
	biPlanes        uint16
	biBitCount      uint16
	biCompression   uint32
	biSizeImage     uint32
	biXPelsPerMeter int32
	biYPelsPerMeter int32
	biClrUsed       uint32
	biClrImportant  uint32
}

type bitmapInfo struct {
	header bitmapInfoHeader
	masks  [3]uint32
}

var (
	user32 = syscall.NewLazyDLL("user32.dll")
	gdi32  = syscall.NewLazyDLL("gdi32.dll")

	procRegisterClassA        = user32.NewProc("RegisterClassA")
	procCreateWindowExA       = user32.NewProc("CreateWindowExA")
	procShowWindow            = user32.NewProc("ShowWindow")
	procDestroyWindow         = user32.NewProc("DestroyWindow")
	procDefWindowProcA        = user32.NewProc("DefWindowProcA")
	procGetDC                 = user32.NewProc("GetDC")
	procReleaseDC             = user32.NewProc("ReleaseDC")
	procLoadCursorA           = user32.NewProc("LoadCursorA")
	procGetSystemMetrics      = user32.NewProc("GetSystemMetrics")
	procAdjustWindowRect      = user32.NewProc("AdjustWindowRect")
	procInvalidateRect        = user32.NewProc("InvalidateRect")
	procSendMessageA          = user32.NewProc("SendMessageA")
	procPeekMessageA          = user32.NewProc("PeekMessageA")
	procTranslateMessage      = user32.NewProc("TranslateMessage")
	procDispatchMessageA      = user32.NewProc("DispatchMessageA")
	procGetKeyState           = user32.NewProc("GetKeyState")
	procTrackMouseEvent       = user32.NewProc("TrackMouseEvent")
	procValidateRect          = user32.NewProc("ValidateRect")
	procStretchDIBits         = gdi32.NewProc("StretchDIBits")
	wndProcCallback           = syscall.NewCallback(wndProc)
	width, height, depth, scale int
	hwnd, hdc                   uintptr
	bitmapHeader                bitmapInfo
	converted                   []byte
	activePalette               []byte
	handler                     func(int, int, int)
	mouseInside                 bool
)

func modifiers(wParam uintptr, isMouse bool) int {
	mods := 0
	if isMouse {
		if wParam&mkShift != 0 {
			mods |= Shift
		}
		if wParam&mkControl != 0 {
			mods |= Control
		}
	} else {
		if state, _, _ := procGetKeyState.Call(uintptr(vkShift)); state&0x8000 != 0 {
			mods |= Shift
		}
		if state, _, _ := procGetKeyState.Call(uintptr(vkControl)); state&0x8000 != 0 {
			mods |= Control
		}
	}
	if state, _, _ := procGetKeyState.Call(uintptr(vkMenu)); state&0x8000 != 0 {
		mods |= Alt
	}
	l, _, _ := procGetKeyState.Call(uintptr(vkLWin))
	r, _, _ := procGetKeyState.Call(uintptr(vkRWin))
	if (l|r)&0x8000 != 0 {
		mods |= Super
	}
	return mods
}

func emit(eventType, p1, p2 int) {
	if handler != nil {
		handler(eventType, p1, p2)
	}
}

func wndProc(hwnd uintptr, message uint32, wParam, lParam uintptr) uintptr {
	switch message {
	case wmPaint:
		if len(converted) > 0 {
			procStretchDIBits.Call(
				hdc, 0, 0,
				uintptr(width*scale), uintptr(height*scale),
				0, 0, uintptr(width), uintptr(height),
				uintptr(unsafe.Pointer(&converted[0])),
				uintptr(unsafe.Pointer(&bitmapHeader)),
				dibRGB, srccopy,
			)
		}
		procValidateRect.Call(hwnd, 0)
		return 0
	case wmKeyDown, wmKeyUp:
		typeCode := KeyUp
		if message == wmKeyDown {
			typeCode = KeyDown
		}
		emit(typeCode, int(wParam), modifiers(0, false))
		return 0
	case wmLButtonDown, wmLButtonUp, wmRButtonDown, wmRButtonUp, wmMButtonDown, wmMButtonUp:
		down := message == wmLButtonDown || message == wmRButtonDown || message == wmMButtonDown
		button := MouseMiddle
		if message == wmLButtonDown || message == wmLButtonUp {
			button = MouseLeft
		} else if message == wmRButtonDown || message == wmRButtonUp {
			button = MouseRight
		}
		typeCode := MouseUp
		if down {
			typeCode = MouseDown
		}
		emit(typeCode, button, modifiers(wParam, true))
		return 0
	case wmMouseMove:
		if handler != nil {
			if !mouseInside {
				mouseInside = true
				emit(MouseEnter, 0, 0)
			}
			tme := trackMouseEvent{
				cbSize:      uint32(unsafe.Sizeof(trackMouseEvent{})),
				dwFlags:     tmeLeave,
				hwndTrack:   hwnd,
				dwHoverTime: hoverDef,
			}
			procTrackMouseEvent.Call(uintptr(unsafe.Pointer(&tme)))
			s := scale
			if s < 1 {
				s = 1
			}
			x := int(int16(uint16(lParam&0xFFFF))) / s
			y := int(int16(uint16((lParam>>16)&0xFFFF))) / s
			emit(MouseMove, x, y)
		}
		return 0
	case wmMouseLeave:
		if handler != nil && mouseInside {
			mouseInside = false
			emit(MouseLeave, 0, 0)
		}
		return 0
	case wmSize:
		if handler != nil && wParam != sizeMin {
			emit(Resize, int(uint16(lParam&0xFFFF)), int(uint16((lParam>>16)&0xFFFF)))
		}
		return 0
	case wmClose:
		Close()
		os.Exit(0)
	}
	ret, _, _ := procDefWindowProcA.Call(hwnd, uintptr(message), wParam, lParam)
	return ret
}

// Open creates a Win32 window and prepares rendering for 1/3/4-byte pixels.
func Open(title string, w, h, d, s int) {
	if hwnd != 0 {
		Close()
	}
	width, height = w, h
	if d == 1 {
		depth = 1
	} else if d == 3 {
		depth = 3
	} else {
		depth = 4
	}
	if s < 1 {
		scale = 1
	} else {
		scale = s
	}
	activePalette = nil
	mouseInside = false

	classPtr, _ := syscall.BytePtrFromString(title)
	titlePtr, _ := syscall.BytePtrFromString(title)
	cursor, _, _ := procLoadCursorA.Call(0, 32512)
	wc := wndClassA{
		style:         0x0002 | 0x0001 | 0x0020,
		lpfnWndProc:   wndProcCallback,
		hCursor:       cursor,
		lpszClassName: uintptr(unsafe.Pointer(classPtr)),
	}
	procRegisterClassA.Call(uintptr(unsafe.Pointer(&wc)))

	rect := rect{0, 0, int32(width * scale), int32(height * scale)}
	procAdjustWindowRect.Call(uintptr(unsafe.Pointer(&rect)), wsPopup|wsSysMenu|wsCaption, 0)
	rw := rect.right - rect.left
	rh := rect.bottom - rect.top
	cx, _, _ := procGetSystemMetrics.Call(smCXScreen)
	cy, _, _ := procGetSystemMetrics.Call(smCYScreen)
	posx := (int(int32(cx)) - int(rw)) / 2
	posy := (int(int32(cy)) - int(rh)) / 2
	style := uintptr(wsOverlap &^ wsMaxBox &^ wsThick)
	created, _, _ := procCreateWindowExA.Call(
		0, uintptr(unsafe.Pointer(classPtr)), uintptr(unsafe.Pointer(titlePtr)),
		style, uintptr(posx), uintptr(posy), uintptr(rw), uintptr(rh),
		0, 0, 0, 0,
	)
	hwnd = created
	runtime.KeepAlive(classPtr)
	runtime.KeepAlive(titlePtr)
	procShowWindow.Call(hwnd, swNormal)

	bitmapHeader = bitmapInfo{
		header: bitmapInfoHeader{
			biSize:        uint32(unsafe.Sizeof(bitmapInfoHeader{})),
			biWidth:       int32(width),
			biHeight:      -int32(height),
			biPlanes:      1,
			biBitCount:    32,
			biCompression: biBitfields,
		},
		masks: [3]uint32{0x00FF0000, 0x0000FF00, 0x000000FF},
	}
	converted = make([]byte, width*height*4)
	dc, _, _ := procGetDC.Call(hwnd)
	hdc = dc
}

// Update converts the framebuffer to BGRA, paints the window and pumps messages.
func Update(framebuffer []byte, palette []byte) bool {
	if hwnd == 0 || len(converted) == 0 {
		return false
	}
	if palette != nil {
		activePalette = append([]byte(nil), palette...)
	}
	pixels := width * height
	if depth == 1 {
		if activePalette == nil {
			return false
		}
		for i := 0; i < pixels; i++ {
			idx := int(framebuffer[i])
			converted[i*4+0] = activePalette[idx*3+2]
			converted[i*4+1] = activePalette[idx*3+1]
			converted[i*4+2] = activePalette[idx*3+0]
			converted[i*4+3] = 255
		}
	} else if depth == 3 {
		for i := 0; i < pixels; i++ {
			converted[i*4+0] = framebuffer[i*3+2]
			converted[i*4+1] = framebuffer[i*3+1]
			converted[i*4+2] = framebuffer[i*3+0]
			converted[i*4+3] = 255
		}
	} else {
		for i := 0; i < pixels; i++ {
			converted[i*4+0] = framebuffer[i*4+2]
			converted[i*4+1] = framebuffer[i*4+1]
			converted[i*4+2] = framebuffer[i*4+0]
			converted[i*4+3] = framebuffer[i*4+3]
		}
	}

	procInvalidateRect.Call(hwnd, 0, 1)
	procSendMessageA.Call(hwnd, wmPaint, 0, 0)
	var m msg
	for {
		ret, _, _ := procPeekMessageA.Call(uintptr(unsafe.Pointer(&m)), hwnd, 0, 0, pmRemove)
		if ret == 0 {
			break
		}
		procTranslateMessage.Call(uintptr(unsafe.Pointer(&m)))
		procDispatchMessageA.Call(uintptr(unsafe.Pointer(&m)))
	}
	runtime.Gosched()
	return true
}

// Events registers or clears the event callback.
func Events(h func(int, int, int)) {
	handler = h
}

// Close destroys the window and frees resources.
func Close() {
	if hwnd != 0 {
		if hdc != 0 {
			procReleaseDC.Call(hwnd, hdc)
			hdc = 0
		}
		procDestroyWindow.Call(hwnd)
		hwnd = 0
	}
	converted = nil
	activePalette = nil
	mouseInside = false
}

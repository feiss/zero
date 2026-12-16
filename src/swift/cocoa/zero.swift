// ZERO macOS backend - single-file Swift / Cocoa implementation.
// Compile together with your application: swiftc zero.swift main.swift -o app

import AppKit
import CoreGraphics
import Foundation

@MainActor
public final class Zero {
    public static let RESIZE = 1
    public static let KEY_DOWN = 2
    public static let KEY_UP = 3
    public static let MOUSE_DOWN = 4
    public static let MOUSE_UP = 5
    public static let MOUSE_MOVE = 6
    public static let MOUSE_ENTER = 7
    public static let MOUSE_LEAVE = 8

    public static let SHIFT = 1
    public static let CONTROL = 2
    public static let ALT = 4
    public static let SUPER = 8

    public static let MOUSE_LEFT = 0
    public static let MOUSE_RIGHT = 1
    public static let MOUSE_MIDDLE = 2

    private static var window: NSWindow?
    private static var view: ZeroView?
    private static var rgba: [UInt8] = []
    private static var activePalette: [UInt8]?
    private static var width = 1
    private static var height = 1
    private static var depth = 3
    private static var scale = 1
    fileprivate static var closed = false
    private static var launched = false
    private static var handler: ((Int, Int, Int) -> Void)?

    fileprivate static func emit(_ type: Int, _ param1: Int, _ param2: Int) {
        if let handler = handler {
            handler(type, param1, param2)
        }
    }

    fileprivate static func modifiers(_ flags: NSEvent.ModifierFlags) -> Int {
        var mods = 0
        if flags.contains(.shift) { mods |= SHIFT }
        if flags.contains(.control) { mods |= CONTROL }
        if flags.contains(.option) { mods |= ALT }
        if flags.contains(.command) { mods |= SUPER }
        return mods
    }

    public static func open(_ target: String, _ width: Int, _ height: Int,
                            _ depth: Int, _ scale: Int = 1) {
        if window != nil {
            close()
        }

        let w = max(1, width)
        let h = max(1, height)
        let s = max(1, scale)
        Self.width = w
        Self.height = h
        Self.depth = depth == 1 ? 1 : (depth == 3 ? 3 : 4)
        Self.scale = s
        Self.closed = false
        Self.activePalette = nil
        Self.rgba = [UInt8](repeating: 0, count: w * h * 4)

        let app = NSApplication.shared
        _ = app.setActivationPolicy(.regular)
        if !launched {
            launched = true
            app.finishLaunching()
        }

        let rect = NSRect(x: 0, y: 0, width: w * s, height: h * s)
        let style: NSWindow.StyleMask = [.titled, .closable, .miniaturizable]
        let win = NSWindow(contentRect: rect, styleMask: style,
                           backing: .buffered, defer: false)
        win.title = target
        win.isReleasedWhenClosed = false

        let view = ZeroView(frame: rect)
        view.fbWidth = w
        view.fbHeight = h
        view.fbScale = s
        win.contentView = view
        win.delegate = view
        win.acceptsMouseMovedEvents = true
        win.center()
        win.makeKeyAndOrderFront(nil)
        win.makeFirstResponder(view)
        Self.window = win
        Self.view = view
        _ = app.activate(ignoringOtherApps: true)
    }

    @discardableResult
    public static func update(_ framebuffer: [UInt8], _ palette: [UInt8]? = nil) -> Bool {
        guard let window = window, !closed, !rgba.isEmpty else {
            return false
        }

        if depth == 1 {
            if let palette = palette {
                activePalette = palette
            }
            guard let palette = activePalette, palette.count >= 256 * 3 else {
                return false
            }
            let pixels = width * height
            for i in 0..<pixels {
                let idx = Int(framebuffer[i]) * 3
                rgba[i * 4 + 0] = palette[idx + 0]
                rgba[i * 4 + 1] = palette[idx + 1]
                rgba[i * 4 + 2] = palette[idx + 2]
                rgba[i * 4 + 3] = 255
            }
        } else if depth == 3 {
            let pixels = width * height
            for i in 0..<pixels {
                rgba[i * 4 + 0] = framebuffer[i * 3 + 0]
                rgba[i * 4 + 1] = framebuffer[i * 3 + 1]
                rgba[i * 4 + 2] = framebuffer[i * 3 + 2]
                rgba[i * 4 + 3] = 255
            }
        } else {
            let pixels = width * height
            for i in 0..<pixels {
                let a = Int(framebuffer[i * 4 + 3])
                rgba[i * 4 + 0] = UInt8((Int(framebuffer[i * 4 + 0]) * a + 127) / 255)
                rgba[i * 4 + 1] = UInt8((Int(framebuffer[i * 4 + 1]) * a + 127) / 255)
                rgba[i * 4 + 2] = UInt8((Int(framebuffer[i * 4 + 2]) * a + 127) / 255)
                rgba[i * 4 + 3] = UInt8(a)
            }
        }

        guard let provider = CGDataProvider(data: Data(rgba) as CFData) else {
            return false
        }
        let colorSpace = CGColorSpaceCreateDeviceRGB()
        let bitmapInfo = CGBitmapInfo(
            rawValue: CGImageAlphaInfo.premultipliedLast.rawValue |
                      CGBitmapInfo.byteOrder32Big.rawValue)
        guard let image = CGImage(
            width: width,
            height: height,
            bitsPerComponent: 8,
            bitsPerPixel: 32,
            bytesPerRow: width * 4,
            space: colorSpace,
            bitmapInfo: bitmapInfo,
            provider: provider,
            decode: nil,
            shouldInterpolate: false,
            intent: .defaultIntent
        ) else {
            return false
        }

        view?.setImage(image)
        view?.needsDisplay = true
        view?.display()

        let app = NSApplication.shared
        while let event = app.nextEvent(matching: .any, until: Date.distantPast,
                                        inMode: .default, dequeue: true) {
            app.sendEvent(event)
        }
        app.updateWindows()
        return !closed
    }

    public static func events(_ handler: ((Int, Int, Int) -> Void)?) {
        Self.handler = handler
    }

    public static func close() {
        if let window = window {
            window.delegate = nil
            window.close()
        }
        window = nil
        view = nil
        rgba = []
        activePalette = nil
        closed = false
        handler = nil
    }
}

@MainActor
fileprivate final class ZeroView: NSView, NSWindowDelegate {
    var fbWidth = 1
    var fbHeight = 1
    var fbScale = 1
    private var cgImage: CGImage?
    private var trackingArea: NSTrackingArea?

    override var acceptsFirstResponder: Bool { true }

    func setImage(_ image: CGImage?) {
        cgImage = image
        needsDisplay = true
    }

    override func updateTrackingAreas() {
        super.updateTrackingAreas()
        if let trackingArea = trackingArea {
            removeTrackingArea(trackingArea)
        }
        let options: NSTrackingArea.Options = [
            .mouseEnteredAndExited, .mouseMoved,
            .activeInKeyWindow, .inVisibleRect
        ]
        let area = NSTrackingArea(rect: bounds, options: options,
                                  owner: self, userInfo: nil)
        addTrackingArea(area)
        trackingArea = area
    }

    override func draw(_ dirtyRect: NSRect) {
        guard let image = cgImage,
              let ctx = NSGraphicsContext.current?.cgContext else {
            return
        }
        ctx.interpolationQuality = .none
        ctx.draw(image, in: bounds)
    }

    private func emitMouseMove(_ event: NSEvent) {
        let p = convert(event.locationInWindow, from: nil)
        let s = max(1, fbScale)
        var x = Int(p.x / CGFloat(s))
        var y = Int((bounds.height - p.y) / CGFloat(s))
        x = min(max(x, 0), max(0, fbWidth - 1))
        y = min(max(y, 0), max(0, fbHeight - 1))
        Zero.emit(Zero.MOUSE_MOVE, x, y)
    }

    override func mouseDown(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_DOWN, Zero.MOUSE_LEFT,
                  Zero.modifiers(event.modifierFlags))
    }

    override func mouseUp(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_UP, Zero.MOUSE_LEFT,
                  Zero.modifiers(event.modifierFlags))
    }

    override func rightMouseDown(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_DOWN, Zero.MOUSE_RIGHT,
                  Zero.modifiers(event.modifierFlags))
    }

    override func rightMouseUp(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_UP, Zero.MOUSE_RIGHT,
                  Zero.modifiers(event.modifierFlags))
    }

    override func otherMouseDown(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_DOWN, Zero.MOUSE_MIDDLE,
                  Zero.modifiers(event.modifierFlags))
    }

    override func otherMouseUp(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_UP, Zero.MOUSE_MIDDLE,
                  Zero.modifiers(event.modifierFlags))
    }

    override func mouseMoved(with event: NSEvent) {
        emitMouseMove(event)
    }

    override func mouseDragged(with event: NSEvent) {
        emitMouseMove(event)
    }

    override func mouseEntered(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_ENTER, 0, 0)
    }

    override func mouseExited(with event: NSEvent) {
        Zero.emit(Zero.MOUSE_LEAVE, 0, 0)
    }

    override func keyDown(with event: NSEvent) {
        Zero.emit(Zero.KEY_DOWN, Int(event.keyCode),
                  Zero.modifiers(event.modifierFlags))
    }

    override func keyUp(with event: NSEvent) {
        Zero.emit(Zero.KEY_UP, Int(event.keyCode),
                  Zero.modifiers(event.modifierFlags))
    }

    func windowDidResize(_ notification: Notification) {
        Zero.emit(Zero.RESIZE, Int(bounds.width), Int(bounds.height))
    }

    func windowWillClose(_ notification: Notification) {
        Zero.closed = true
    }
}

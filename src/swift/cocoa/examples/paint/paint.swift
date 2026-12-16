import Foundation

final class PaintState {
    var running = true
    var drawing = false
}

@main
struct PaintExample {
    @MainActor
    static func main() {
        let w = 256
        let h = 256
        var fb = [UInt8](repeating: 0, count: w * h * 4)
        let state = PaintState()

        Zero.open("Zero Swift Cocoa - Paint example", w, h, 4, 1)
        Zero.events { type, p1, p2 in
            switch type {
            case Zero.KEY_DOWN:
                state.running = false
            case Zero.MOUSE_DOWN:
                state.drawing = true
            case Zero.MOUSE_UP:
                state.drawing = false
            case Zero.MOUSE_MOVE:
                if state.drawing && p1 >= 0 && p1 < w && p2 >= 0 && p2 < h {
                    let i = (p2 * w + p1) * 4
                    fb[i] = 255
                    fb[i + 1] = 255
                    fb[i + 2] = 255
                    fb[i + 3] = 255
                }
            default:
                break
            }
        }
        while state.running {
            if !Zero.update(fb) { break }
        }
        Zero.close()
    }
}

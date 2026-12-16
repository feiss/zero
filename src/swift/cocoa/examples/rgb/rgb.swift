import Foundation

final class RunState {
    var running = true
}

@main
struct RGBExample {
    @MainActor
    static func main() {
        let w = 256
        let h = 256
        var fb = [UInt8](repeating: 0, count: w * h * 3)
        for y in 0..<h {
            for x in 0..<w {
                let i = (y * w + x) * 3
                fb[i + 0] = UInt8(y)
                fb[i + 1] = UInt8(x)
                fb[i + 2] = UInt8(255 - x)
            }
        }

        let state = RunState()
        Zero.open("Zero Swift Cocoa - RGB example", w, h, 3, 2)
        Zero.events { type, _, _ in
            if type == Zero.KEY_DOWN || type == Zero.MOUSE_UP {
                state.running = false
            }
        }
        while state.running {
            if !Zero.update(fb) { break }
        }
        Zero.close()
    }
}

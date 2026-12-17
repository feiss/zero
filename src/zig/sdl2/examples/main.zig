const std = @import("std");
const zero = @import("zero.zig");

var running: bool = true;

fn on_event(event_type: i32, _p1: i32, _p2: i32) void {
    if (event_type == zero.KEY_DOWN or event_type == zero.MOUSE_UP) {
        running = false;
    }
}

pub fn main() !void {
    const allocator = std.heap.page_allocator;
    const w: usize = 320;
    const h: usize = 200;
    const fb = try allocator.alloc(u8, w * h * 4);
    defer allocator.free(fb);
    for (0..h) |y| {
        for (0..w) |x| {
            const i = (y * w + x) * 4;
            fb[i + 0] = @intCast((x * 255) / (w - 1));
            fb[i + 1] = @intCast((y * 255) / (h - 1));
            fb[i + 2] = 64;
            fb[i + 3] = 255;
        }
    }
    zero.zero_open("Zero demo", @intCast(w), @intCast(h), 4, 2);
    zero.zero_events(on_event);
    while (running) {
        if (!zero.zero_update(fb, null)) break;
    }
    zero.zero_close();
}

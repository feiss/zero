const std = @import("std");
const zero = @import("zero.zig");

pub fn main() !void {
    const allocator = std.heap.page_allocator;
    const w: usize = 320;
    const h: usize = 200;
    const fb = try allocator.alloc(u8, w * h * 3);
    defer allocator.free(fb);
    for (0..h) |y| {
        for (0..w) |x| {
            const i = (y * w + x) * 3;
            fb[i + 0] = @intCast((x * 255) / (w - 1));
            fb[i + 1] = @intCast((y * 255) / (h - 1));
            fb[i + 2] = 64;
        }
    }
    zero.zero_open("gradient.png", @intCast(w), @intCast(h), 3, 1);
    _ = zero.zero_update(fb, null);
    zero.zero_close();
}

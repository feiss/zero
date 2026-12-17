// ZERO Zig PNG backend - writes PNG files using only the Zig standard library.

const std = @import("std");

pub const RESIZE: i32 = 1;
pub const KEY_DOWN: i32 = 2;
pub const KEY_UP: i32 = 3;
pub const MOUSE_DOWN: i32 = 4;
pub const MOUSE_UP: i32 = 5;
pub const MOUSE_MOVE: i32 = 6;
pub const MOUSE_ENTER: i32 = 7;
pub const MOUSE_LEAVE: i32 = 8;

var width: usize = 1;
var height: usize = 1;
var depth: i32 = 3;
var scale: usize = 1;
var filename_buf: [1024]u8 = undefined;
var filename_len: usize = 0;
var palette: [256 * 3]u8 = [_]u8{0} ** (256 * 3);
var has_palette: bool = false;

pub fn zero_open(title: []const u8, w: i32, h: i32, d: i32, s: i32) void {
    width = if (w > 0) @as(usize, @intCast(w)) else 1;
    height = if (h > 0) @as(usize, @intCast(h)) else 1;
    depth = if (d == 1) 1 else if (d == 4) 4 else 3;
    scale = if (s > 0) @as(usize, @intCast(s)) else 1;
    filename_len = if (title.len < filename_buf.len) title.len else filename_buf.len;
    @memcpy(filename_buf[0..filename_len], title[0..filename_len]);
    has_palette = false;
}

pub fn zero_close() void {
    has_palette = false;
}

fn crcUpdate(initial: u32, data: []const u8) u32 {
    var crc = initial;
    for (data) |byte| {
        crc ^= @as(u32, byte);
        var k: u8 = 0;
        while (k < 8) : (k += 1) {
            if ((crc & 1) != 0) {
                crc = (crc >> 1) ^ 0xEDB88320;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

fn adler32(data: []const u8) u32 {
    var a: u32 = 1;
    var b: u32 = 0;
    for (data) |byte| {
        a = (a + @as(u32, byte)) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

fn appendU32(out: *std.ArrayList(u8), value: u32) !void {
    try out.append(@intCast((value >> 24) & 0xFF));
    try out.append(@intCast((value >> 16) & 0xFF));
    try out.append(@intCast((value >> 8) & 0xFF));
    try out.append(@intCast(value & 0xFF));
}

fn appendChunk(out: *std.ArrayList(u8), tag: []const u8, data: []const u8) !void {
    try appendU32(out, @as(u32, @intCast(data.len)));
    try out.appendSlice(tag);
    try out.appendSlice(data);
    var crc = crcUpdate(0xFFFFFFFF, tag);
    crc = crcUpdate(crc, data);
    try appendU32(out, crc ^ 0xFFFFFFFF);
}

pub fn zero_update(fb: []const u8, pal: ?[]const u8) bool {
    if (pal) |p| {
        if (p.len < palette.len) return false;
        @memcpy(palette[0..palette.len], p[0..palette.len]);
        has_palette = true;
    }
    if (depth == 1 and !has_palette) return false;

    const allocator = std.heap.page_allocator;
    const out_w = width * scale;
    const out_h = height * scale;
    const channels: usize = if (depth == 3) 3 else 4;
    const stride = out_w * channels;

    const pixels = allocator.alloc(u8, out_w * out_h * channels) catch return false;
    defer allocator.free(pixels);

    var y: usize = 0;
    while (y < out_h) : (y += 1) {
        const sy = y / scale;
        var x: usize = 0;
        while (x < out_w) : (x += 1) {
            const sx = x / scale;
            const dst = (y * out_w + x) * channels;
            if (depth == 1) {
                const idx = fb[sy * width + sx];
                pixels[dst + 0] = palette[@as(usize, idx) * 3 + 0];
                pixels[dst + 1] = palette[@as(usize, idx) * 3 + 1];
                pixels[dst + 2] = palette[@as(usize, idx) * 3 + 2];
                pixels[dst + 3] = 255;
            } else if (depth == 3) {
                const src = (sy * width + sx) * 3;
                pixels[dst + 0] = fb[src + 0];
                pixels[dst + 1] = fb[src + 1];
                pixels[dst + 2] = fb[src + 2];
            } else {
                const src = (sy * width + sx) * 4;
                pixels[dst + 0] = fb[src + 0];
                pixels[dst + 1] = fb[src + 1];
                pixels[dst + 2] = fb[src + 2];
                pixels[dst + 3] = fb[src + 3];
            }
        }
    }

    const raw = allocator.alloc(u8, out_h * (stride + 1)) catch return false;
    defer allocator.free(raw);
    y = 0;
    while (y < out_h) : (y += 1) {
        const row = y * (stride + 1);
        raw[row] = 0;
        @memcpy(raw[row + 1 .. row + 1 + stride], pixels[y * stride .. (y + 1) * stride]);
    }

    var idat = std.ArrayList(u8).init(allocator);
    defer idat.deinit();
    idat.append(0x78) catch return false;
    idat.append(0x01) catch return false;
    var offset: usize = 0;
    while (true) {
        const remaining = raw.len - offset;
        const len: usize = if (remaining > 65535) 65535 else remaining;
        const last: u8 = if (offset + len == raw.len) 1 else 0;
        idat.append(last) catch return false;
        const l16: u16 = @intCast(len);
        idat.append(@intCast(l16 & 0xFF)) catch return false;
        idat.append(@intCast(l16 >> 8)) catch return false;
        const inv: u16 = ~l16;
        idat.append(@intCast(inv & 0xFF)) catch return false;
        idat.append(@intCast(inv >> 8)) catch return false;
        idat.appendSlice(raw[offset .. offset + len]) catch return false;
        offset += len;
        if (offset >= raw.len) break;
    }
    appendU32(&idat, adler32(raw)) catch return false;

    var png = std.ArrayList(u8).init(allocator);
    defer png.deinit();
    png.appendSlice(&[_]u8{ 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A }) catch return false;

    var ihdr = [_]u8{0} ** 13;
    const ow: u32 = @intCast(out_w);
    const oh: u32 = @intCast(out_h);
    ihdr[0] = @intCast((ow >> 24) & 0xFF);
    ihdr[1] = @intCast((ow >> 16) & 0xFF);
    ihdr[2] = @intCast((ow >> 8) & 0xFF);
    ihdr[3] = @intCast(ow & 0xFF);
    ihdr[4] = @intCast((oh >> 24) & 0xFF);
    ihdr[5] = @intCast((oh >> 16) & 0xFF);
    ihdr[6] = @intCast((oh >> 8) & 0xFF);
    ihdr[7] = @intCast(oh & 0xFF);
    ihdr[8] = 8;
    ihdr[9] = if (channels == 3) 2 else 6;
    ihdr[10] = 0;
    ihdr[11] = 0;
    ihdr[12] = 0;

    appendChunk(&png, "IHDR", ihdr[0..]) catch return false;
    appendChunk(&png, "IDAT", idat.items) catch return false;
    appendChunk(&png, "IEND", &[_]u8{}) catch return false;

    var file = std.fs.cwd().createFile(filename_buf[0..filename_len], .{}) catch return false;
    defer file.close();
    file.writeAll(png.items) catch return false;
    return true;
}

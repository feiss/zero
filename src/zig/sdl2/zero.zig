// ZERO Zig SDL2 backend - requires SDL2 development libraries.

const std = @import("std");
const c = @cImport({
    @cInclude("SDL2/SDL.h");
});

pub const RESIZE: i32 = 1;
pub const KEY_DOWN: i32 = 2;
pub const KEY_UP: i32 = 3;
pub const MOUSE_DOWN: i32 = 4;
pub const MOUSE_UP: i32 = 5;
pub const MOUSE_MOVE: i32 = 6;
pub const MOUSE_ENTER: i32 = 7;
pub const MOUSE_LEAVE: i32 = 8;

pub const SHIFT: i32 = 1;
pub const CONTROL: i32 = 2;
pub const ALT: i32 = 4;
pub const SUPER: i32 = 8;

pub const MOUSE_LEFT: i32 = 0;
pub const MOUSE_RIGHT: i32 = 1;
pub const MOUSE_MIDDLE: i32 = 2;

pub const Handler = *const fn (i32, i32, i32) void;

const State = struct {
    window: ?*c.SDL_Window = null,
    renderer: ?*c.SDL_Renderer = null,
    texture: ?*c.SDL_Texture = null,
    width: usize = 1,
    height: usize = 1,
    depth: i32 = 3,
    scale: usize = 1,
    converted: []u8 = &[_]u8{},
    palette: [256 * 3]u8 = [_]u8{0} ** (256 * 3),
    has_palette: bool = false,
    handler: ?Handler = null,
};

var state: State = .{};

fn emit(t: i32, p1: i32, p2: i32) void {
    if (state.handler) |handler| {
        handler(t, p1, p2);
    }
}

fn modifiers(mod: c.SDL_Keymod) i32 {
    var out: i32 = 0;
    if ((mod & c.KMOD_SHIFT) != 0) out |= SHIFT;
    if ((mod & c.KMOD_CTRL) != 0) out |= CONTROL;
    if ((mod & c.KMOD_ALT) != 0) out |= ALT;
    if ((mod & c.KMOD_GUI) != 0) out |= SUPER;
    return out;
}

fn button(b: u8) i32 {
    return switch (b) {
        c.SDL_BUTTON_LEFT => MOUSE_LEFT,
        c.SDL_BUTTON_RIGHT => MOUSE_RIGHT,
        c.SDL_BUTTON_MIDDLE => MOUSE_MIDDLE,
        else => -1,
    };
}

fn destroy() void {
    if (state.texture) |texture| c.SDL_DestroyTexture(texture);
    if (state.renderer) |renderer| c.SDL_DestroyRenderer(renderer);
    if (state.window) |window| c.SDL_DestroyWindow(window);
    c.SDL_Quit();
    if (state.converted.len > 0) {
        std.heap.page_allocator.free(state.converted);
    }
    state.converted = &[_]u8{};
    state.texture = null;
    state.renderer = null;
    state.window = null;
    state.has_palette = false;
}

pub fn zero_open(title: [:0]const u8, w: i32, h: i32, d: i32, s: i32) void {
    if (state.window != null) zero_close();

    state.width = if (w > 0) @as(usize, @intCast(w)) else 1;
    state.height = if (h > 0) @as(usize, @intCast(h)) else 1;
    state.depth = if (d == 1) 1 else if (d == 3) 3 else 4;
    state.scale = if (s > 0) @as(usize, @intCast(s)) else 1;
    state.has_palette = false;

    if (c.SDL_Init(c.SDL_INIT_VIDEO) != 0) return;
    state.window = c.SDL_CreateWindow(
        title.ptr,
        c.SDL_WINDOWPOS_CENTERED,
        c.SDL_WINDOWPOS_CENTERED,
        @intCast(state.width * state.scale),
        @intCast(state.height * state.scale),
        c.SDL_WINDOW_SHOWN,
    );
    if (state.window == null) return;

    state.renderer = c.SDL_CreateRenderer(state.window, -1, c.SDL_RENDERER_ACCELERATED);
    if (state.renderer == null) state.renderer = c.SDL_CreateRenderer(state.window, -1, 0);
    if (state.renderer == null) return;

    state.texture = c.SDL_CreateTexture(
        state.renderer,
        c.SDL_PIXELFORMAT_RGBA32,
        c.SDL_TEXTUREACCESS_STREAMING,
        @intCast(state.width),
        @intCast(state.height),
    );
    if (state.texture == null) return;
    _ = c.SDL_SetTextureBlendMode(state.texture, c.SDL_BLENDMODE_NONE);
    state.converted = std.heap.page_allocator.alloc(u8, state.width * state.height * 4) catch return;
}

pub fn zero_update(fb: []const u8, pal: ?[]const u8) bool {
    if (state.window == null or state.renderer == null or state.texture == null or state.converted.len == 0) {
        return false;
    }
    if (pal) |p| {
        if (p.len < state.palette.len) return false;
        @memcpy(state.palette[0..], p[0..state.palette.len]);
        state.has_palette = true;
    }
    if (state.depth == 1 and !state.has_palette) return false;

    const pixels = state.width * state.height;
    var i: usize = 0;
    while (i < pixels) : (i += 1) {
        const dst = i * 4;
        if (state.depth == 1) {
            const idx = fb[i];
            state.converted[dst + 0] = state.palette[@as(usize, idx) * 3 + 0];
            state.converted[dst + 1] = state.palette[@as(usize, idx) * 3 + 1];
            state.converted[dst + 2] = state.palette[@as(usize, idx) * 3 + 2];
            state.converted[dst + 3] = 255;
        } else if (state.depth == 3) {
            state.converted[dst + 0] = fb[i * 3 + 0];
            state.converted[dst + 1] = fb[i * 3 + 1];
            state.converted[dst + 2] = fb[i * 3 + 2];
            state.converted[dst + 3] = 255;
        } else {
            state.converted[dst + 0] = fb[dst + 0];
            state.converted[dst + 1] = fb[dst + 1];
            state.converted[dst + 2] = fb[dst + 2];
            state.converted[dst + 3] = fb[dst + 3];
        }
    }

    _ = c.SDL_UpdateTexture(state.texture, null, state.converted.ptr, @intCast(state.width * 4));
    _ = c.SDL_RenderClear(state.renderer);
    var dst_rect = c.SDL_Rect{
        .x = 0,
        .y = 0,
        .w = @intCast(state.width * state.scale),
        .h = @intCast(state.height * state.scale),
    };
    _ = c.SDL_RenderCopy(state.renderer, state.texture, null, &dst_rect);
    c.SDL_RenderPresent(state.renderer);

    var alive = true;
    var event: c.SDL_Event = undefined;
    while (c.SDL_PollEvent(&event) != 0) {
        const etype: c_int = @intCast(event.type);
        if (etype == c.SDL_QUIT) {
            alive = false;
        } else if (etype == c.SDL_KEYDOWN or etype == c.SDL_KEYUP) {
            emit(
                if (etype == c.SDL_KEYDOWN) KEY_DOWN else KEY_UP,
                @intCast(event.key.keysym.sym),
                modifiers(event.key.keysym.mod),
            );
        } else if (etype == c.SDL_MOUSEBUTTONDOWN or etype == c.SDL_MOUSEBUTTONUP) {
            const mapped = button(event.button.button);
            if (mapped >= 0) {
                emit(
                    if (etype == c.SDL_MOUSEBUTTONDOWN) MOUSE_DOWN else MOUSE_UP,
                    mapped,
                    modifiers(c.SDL_GetModState()),
                );
            }
        } else if (etype == c.SDL_MOUSEMOTION) {
            emit(
                MOUSE_MOVE,
                @divTrunc(event.motion.x, @as(c_int, @intCast(state.scale))),
                @divTrunc(event.motion.y, @as(c_int, @intCast(state.scale))),
            );
        } else if (etype == c.SDL_WINDOWEVENT) {
            const wevent: c_int = @intCast(event.window.event);
            if (wevent == c.SDL_WINDOWEVENT_ENTER) {
                emit(MOUSE_ENTER, 0, 0);
            } else if (wevent == c.SDL_WINDOWEVENT_LEAVE) {
                emit(MOUSE_LEAVE, 0, 0);
            } else if (wevent == c.SDL_WINDOWEVENT_RESIZED or wevent == c.SDL_WINDOWEVENT_SIZE_CHANGED) {
                emit(RESIZE, event.window.data1, event.window.data2);
            }
        }
    }
    return alive;
}

pub fn zero_events(handler: ?Handler) void {
    state.handler = handler;
}

pub fn zero_close() void {
    destroy();
    state.handler = null;
}

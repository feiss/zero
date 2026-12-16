"""ZERO PNG backend - writes frames to PNG files using only the standard library."""

import struct
import zlib

_state = {
    "width": 0,
    "height": 0,
    "depth": 0,
    "scale": 1,
    "filename": "",
    "palette": None,
}


def _chunk(tag, data):
    return (
        struct.pack(">I", len(data))
        + tag
        + data
        + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    )


def _write_png(filename, width, height, channels, pixels):
    color_type = 2 if channels == 3 else 6
    stride = width * channels
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        raw.extend(pixels[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", width, height, 8, color_type, 0, 0, 0)
    with open(filename, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(_chunk(b"IHDR", ihdr))
        f.write(_chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(_chunk(b"IEND", b""))


def _as_bytes(values):
    if values is None:
        return None
    if isinstance(values, (bytes, bytearray, memoryview)):
        return bytes(values)
    return bytes(values)


def _scale_pixels(pixels, width, height, channels, scale):
    if scale <= 1:
        return pixels
    dst_w = width * scale
    dst_h = height * scale
    out = bytearray(dst_w * dst_h * channels)
    for y in range(dst_h):
        sy = y // scale
        for x in range(dst_w):
            sx = x // scale
            src = (sy * width + sx) * channels
            dst = (y * dst_w + x) * channels
            out[dst:dst + channels] = pixels[src:src + channels]
    return out


def zero_open(target, width, height, depth, scale=1):
    _state["width"] = max(1, int(width))
    _state["height"] = max(1, int(height))
    _state["depth"] = 1 if depth == 1 else (4 if depth == 4 else 3)
    _state["scale"] = max(1, int(scale))
    _state["filename"] = str(target)
    _state["palette"] = None


def zero_update(framebuffer, palette=None):
    width = _state["width"]
    height = _state["height"]
    depth = _state["depth"]
    scale = _state["scale"]
    fb = _as_bytes(framebuffer)
    pal = _as_bytes(palette)

    if depth == 1:
        if pal is not None:
            _state["palette"] = pal
        if _state["palette"] is None:
            return False
        palette = _state["palette"]
        rgba = bytearray(width * height * 4)
        for i in range(width * height):
            idx = fb[i]
            rgba[i * 4 + 0] = palette[idx * 3 + 0]
            rgba[i * 4 + 1] = palette[idx * 3 + 1]
            rgba[i * 4 + 2] = palette[idx * 3 + 2]
            rgba[i * 4 + 3] = 255
        pixels = _scale_pixels(rgba, width, height, 4, scale)
        channels = 4
    elif depth == 3:
        pixels = _scale_pixels(fb, width, height, 3, scale)
        channels = 3
    else:
        pixels = _scale_pixels(fb, width, height, 4, scale)
        channels = 4

    out_w = width * scale
    out_h = height * scale
    try:
        _write_png(_state["filename"], out_w, out_h, channels, pixels)
    except OSError:
        return False
    return True


def zero_close():
    _state["palette"] = None

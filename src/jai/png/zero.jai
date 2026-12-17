// ZERO Jai PNG backend - single file, standard library only.
// Note: Jai is in closed beta; this implementation targets the public Jai syntax.

#import "Basic";

RESIZE :: 1;
KEY_DOWN :: 2;
KEY_UP :: 3;
MOUSE_DOWN :: 4;
MOUSE_UP :: 5;
MOUSE_MOVE :: 6;
MOUSE_ENTER :: 7;
MOUSE_LEAVE :: 8;

z_width: int = 1;
z_height: int = 1;
z_depth: int = 3;
z_scale: int = 1;
z_filename: string;
z_palette: [768] u8;
z_has_palette: bool;

zero_open :: (title: string, w: int, h: int, d: int, s: int) {
    z_width = if w > 0 then w else 1;
    z_height = if h > 0 then h else 1;
    z_depth = if d == 1 then 1 else if d == 4 then 4 else 3;
    z_scale = if s > 0 then s else 1;
    z_filename = title;
    z_has_palette = false;
}

zero_close :: () {
    z_has_palette = false;
}

put_u32 :: (out: *[..] u8, value: u32) {
    array_add(out, cast(u8) ((value >> 24) & 0xFF));
    array_add(out, cast(u8) ((value >> 16) & 0xFF));
    array_add(out, cast(u8) ((value >> 8) & 0xFF));
    array_add(out, cast(u8) (value & 0xFF));
}

crc_update :: (initial: u32, data: [] u8) -> u32 {
    crc := initial;
    for byte in data {
        crc ~= cast(u32) byte;
        for k: 0..7 {
            if (crc & 1) != 0 then crc = (crc >> 1) ~ 0xEDB88320;
            else crc >>= 1;
        }
    }
    return crc;
}

adler32 :: (data: [] u8) -> u32 {
    a := cast(u32) 1;
    b := cast(u32) 0;
    for byte in data {
        a = (a + cast(u32) byte) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

append_chunk :: (out: *[..] u8, tag: string, data: [] u8) {
    put_u32(out, cast(u32) data.count);
    tag_bytes: [..] u8;
    for i: 0..3 {
        array_add(*tag_bytes, tag.data[i]);
        array_add(out, tag.data[i]);
    }
    for byte in data {
        array_add(out, byte);
    }
    crc := crc_update(0xFFFFFFFF, tag_bytes) ~ 0xFFFFFFFF;
    crc = crc_update(crc, data) ~ 0xFFFFFFFF;
    put_u32(out, crc);
}

zero_update :: (fb: [] u8, pal: [] u8) -> bool {
    if pal.count >= 768 {
        for i: 0..767 {
            z_palette[i] = pal[i];
        }
        z_has_palette = true;
    }
    if z_depth == 1 && !z_has_palette then return false;

    out_w := z_width * z_scale;
    out_h := z_height * z_scale;
    channels := if z_depth == 3 then 3 else 4;
    stride := out_w * channels;

    pixels: [..] u8;
    array_reserve(*pixels, out_w * out_h * channels);
    for i: 0..out_w * out_h * channels - 1 {
        array_add(*pixels, cast(u8) 0);
    }
    for y: 0..out_h - 1 {
        sy := y / z_scale;
        for x: 0..out_w - 1 {
            sx := x / z_scale;
            dst := (y * out_w + x) * channels;
            if z_depth == 1 {
                idx := cast(int) fb[sy * z_width + sx];
                pixels[dst + 0] = z_palette[idx * 3 + 0];
                pixels[dst + 1] = z_palette[idx * 3 + 1];
                pixels[dst + 2] = z_palette[idx * 3 + 2];
                pixels[dst + 3] = 255;
            } else if z_depth == 3 {
                src := (sy * z_width + sx) * 3;
                pixels[dst + 0] = fb[src + 0];
                pixels[dst + 1] = fb[src + 1];
                pixels[dst + 2] = fb[src + 2];
            } else {
                src := (sy * z_width + sx) * 4;
                pixels[dst + 0] = fb[src + 0];
                pixels[dst + 1] = fb[src + 1];
                pixels[dst + 2] = fb[src + 2];
                pixels[dst + 3] = fb[src + 3];
            }
        }
    }

    raw: [..] u8;
    for y: 0..out_h - 1 {
        array_add(*raw, cast(u8) 0);
        for x: 0..stride - 1 {
            array_add(*raw, pixels[y * stride + x]);
        }
    }

    idat: [..] u8;
    array_add(*idat, 0x78);
    array_add(*idat, 0x01);
    offset := 0;
    while offset < raw.count {
        remaining := raw.count - offset;
        length := min(remaining, 65535);
        array_add(*idat, if offset + length == raw.count then cast(u8) 1 else cast(u8) 0);
        l16 := cast(u16) length;
        array_add(*idat, cast(u8) (l16 & 0xFF));
        array_add(*idat, cast(u8) (l16 >> 8));
        inv := ~l16;
        array_add(*idat, cast(u8) (inv & 0xFF));
        array_add(*idat, cast(u8) (inv >> 8));
        for i: 0..length - 1 {
            array_add(*idat, raw[offset + i]);
        }
        offset += length;
    }
    put_u32(*idat, adler32(raw));

    png: [..] u8;
    signature := u8.[0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A];
    array_add(*png, signature);
    ihdr: [13] u8;
    ihdr[0] = cast(u8) ((cast(u32) out_w >> 24) & 0xFF);
    ihdr[1] = cast(u8) ((cast(u32) out_w >> 16) & 0xFF);
    ihdr[2] = cast(u8) ((cast(u32) out_w >> 8) & 0xFF);
    ihdr[3] = cast(u8) (cast(u32) out_w & 0xFF);
    ihdr[4] = cast(u8) ((cast(u32) out_h >> 24) & 0xFF);
    ihdr[5] = cast(u8) ((cast(u32) out_h >> 16) & 0xFF);
    ihdr[6] = cast(u8) ((cast(u32) out_h >> 8) & 0xFF);
    ihdr[7] = cast(u8) (cast(u32) out_h & 0xFF);
    ihdr[8] = 8;
    ihdr[9] = if channels == 3 then 2 else 6;
    ihdr[10] = 0;
    ihdr[11] = 0;
    ihdr[12] = 0;
    append_chunk(*png, "IHDR", ihdr);
    append_chunk(*png, "IDAT", idat);
    append_chunk(*png, "IEND", .[] u8);
    return write_entire_file(z_filename, png);
}

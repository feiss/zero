// ZERO V PNG backend - writes PNG files using only the V standard library.

import os

__global (
	z_width  int
	z_height int
	z_depth  int
	z_scale  int
	z_filename string
	z_palette [768]u8
	z_has_palette bool
)

pub fn zero_open(title string, w int, h int, d int, s int) {
	z_width = if w > 0 { w } else { 1 }
	z_height = if h > 0 { h } else { 1 }
	z_depth = if d == 1 { 1 } else if d == 4 { 4 } else { 3 }
	z_scale = if s > 0 { s } else { 1 }
	z_filename = title
	z_has_palette = false
}

pub fn zero_close() {
	z_has_palette = false
}

fn put_u32(mut out []u8, value u32) {
	out << u8((value >> 24) & 0xFF)
	out << u8((value >> 16) & 0xFF)
	out << u8((value >> 8) & 0xFF)
	out << u8(value & 0xFF)
}

fn crc_update(initial u32, data []u8) u32 {
	mut crc := initial
	for byte in data {
		crc ^= u32(byte)
		for _ in 0 .. 8 {
			if (crc & 1) != 0 {
				crc = (crc >> 1) ^ 0xEDB88320
			} else {
				crc >>= 1
			}
		}
	}
	return crc
}

fn adler32(data []u8) u32 {
	mut a := u32(1)
	mut b := u32(0)
	for byte in data {
		a = (a + u32(byte)) % 65521
		b = (b + a) % 65521
	}
	return (b << 16) | a
}

fn append_chunk(mut out []u8, tag string, data []u8) {
	put_u32(mut out, u32(data.len))
	mut tag_bytes := []u8{}
	for i in 0 .. 4 {
		tag_bytes << tag[i]
		out << tag[i]
	}
	for byte in data {
		out << byte
	}
	mut crc := crc_update(0xFFFFFFFF, tag_bytes)
	crc = crc_update(crc, data) ^ 0xFFFFFFFF
	put_u32(mut out, crc)
}

pub fn zero_update(fb []u8, pal []u8) bool {
	if pal.len > 0 {
		if pal.len < 768 {
			return false
		}
		for i in 0 .. 768 {
			z_palette[i] = pal[i]
		}
		z_has_palette = true
	}
	if z_depth == 1 && !z_has_palette {
		return false
	}

	out_w := z_width * z_scale
	out_h := z_height * z_scale
	channels := if z_depth == 3 { 3 } else { 4 }
	stride := out_w * channels

	mut pixels := []u8{len: out_w * out_h * channels, init: 0}
	for y := 0; y < out_h; y++ {
		sy := y / z_scale
		for x := 0; x < out_w; x++ {
			sx := x / z_scale
			dst := (y * out_w + x) * channels
			if z_depth == 1 {
				idx := int(fb[sy * z_width + sx])
				pixels[dst + 0] = z_palette[idx * 3 + 0]
				pixels[dst + 1] = z_palette[idx * 3 + 1]
				pixels[dst + 2] = z_palette[idx * 3 + 2]
				pixels[dst + 3] = 255
			} else if z_depth == 3 {
				src := (sy * z_width + sx) * 3
				pixels[dst + 0] = fb[src + 0]
				pixels[dst + 1] = fb[src + 1]
				pixels[dst + 2] = fb[src + 2]
			} else {
				src := (sy * z_width + sx) * 4
				pixels[dst + 0] = fb[src + 0]
				pixels[dst + 1] = fb[src + 1]
				pixels[dst + 2] = fb[src + 2]
				pixels[dst + 3] = fb[src + 3]
			}
		}
	}

	mut raw := []u8{len: out_h * (stride + 1), init: 0}
	for y := 0; y < out_h; y++ {
		row := y * (stride + 1)
		for x := 0; x < stride; x++ {
			raw[row + 1 + x] = pixels[y * stride + x]
		}
	}

	mut idat := []u8{}
	idat << u8(0x78)
	idat << u8(0x01)
	mut offset := 0
	for {
		remaining := raw.len - offset
		length := if remaining > 65535 { 65535 } else { remaining }
		last := if offset + length == raw.len { u8(1) } else { u8(0) }
		idat << last
		l16 := u16(length)
		idat << u8(l16 & 0xFF)
		idat << u8(l16 >> 8)
		inv := u16(0xFFFF) ^ l16
		idat << u8(inv & 0xFF)
		idat << u8(inv >> 8)
		for i in 0 .. length {
			idat << raw[offset + i]
		}
		offset += length
		if offset >= raw.len {
			break
		}
	}
	put_u32(mut idat, adler32(raw))

	mut png := []u8{}
	signature := [u8(0x89), u8(0x50), u8(0x4E), u8(0x47), u8(0x0D), u8(0x0A), u8(0x1A), u8(0x0A)]
	for byte in signature {
		png << byte
	}
	mut ihdr := []u8{len: 13, init: 0}
	ihdr[0] = u8((u32(out_w) >> 24) & 0xFF)
	ihdr[1] = u8((u32(out_w) >> 16) & 0xFF)
	ihdr[2] = u8((u32(out_w) >> 8) & 0xFF)
	ihdr[3] = u8(u32(out_w) & 0xFF)
	ihdr[4] = u8((u32(out_h) >> 24) & 0xFF)
	ihdr[5] = u8((u32(out_h) >> 16) & 0xFF)
	ihdr[6] = u8((u32(out_h) >> 8) & 0xFF)
	ihdr[7] = u8(u32(out_h) & 0xFF)
	ihdr[8] = 8
	ihdr[9] = if channels == 3 { u8(2) } else { u8(6) }
	ihdr[10] = 0
	ihdr[11] = 0
	ihdr[12] = 0
	append_chunk(mut png, 'IHDR', ihdr)
	append_chunk(mut png, 'IDAT', idat)
	append_chunk(mut png, 'IEND', []u8{})

	os.write_file(z_filename, png) or {
		return false
	}
	return true
}

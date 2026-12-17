// ZERO TypeScript PNG backend - writes PNG files using Node.js only.

declare const require: any;
const fs = require("fs");

export const RESIZE = 1;
export const KEY_DOWN = 2;
export const KEY_UP = 3;
export const MOUSE_DOWN = 4;
export const MOUSE_UP = 5;
export const MOUSE_MOVE = 6;
export const MOUSE_ENTER = 7;
export const MOUSE_LEAVE = 8;

let width = 1;
let height = 1;
let depth = 3;
let scale = 1;
let filename = "";
let palette: Uint8Array | null = null;

function crc32(bytes: Uint8Array): number {
  let crc = 0xFFFFFFFF;
  for (let i = 0; i < bytes.length; i++) {
    crc ^= bytes[i];
    for (let k = 0; k < 8; k++) {
      crc = (crc & 1) ? (0xEDB88320 ^ (crc >>> 1)) : (crc >>> 1);
    }
  }
  return (crc ^ 0xFFFFFFFF) >>> 0;
}

function adler32(bytes: Uint8Array): number {
  let a = 1;
  let b = 0;
  for (let i = 0; i < bytes.length; i++) {
    a = (a + bytes[i]) % 65521;
    b = (b + a) % 65521;
  }
  return ((b << 16) | a) >>> 0;
}

function putU32(out: number[], value: number): void {
  out.push((value >>> 24) & 0xFF);
  out.push((value >>> 16) & 0xFF);
  out.push((value >>> 8) & 0xFF);
  out.push(value & 0xFF);
}

function chunk(tag: string, data: Uint8Array): Uint8Array {
  const type: number[] = [];
  for (let i = 0; i < 4; i++) type.push(tag.charCodeAt(i));
  const body: number[] = type.slice();
  for (let i = 0; i < data.length; i++) body.push(data[i]);
  const crc = crc32(new Uint8Array(body));
  const out: number[] = [];
  putU32(out, data.length);
  for (let i = 0; i < type.length; i++) out.push(type[i]);
  for (let i = 0; i < data.length; i++) out.push(data[i]);
  putU32(out, crc);
  return new Uint8Array(out);
}

function zlibStore(raw: Uint8Array): Uint8Array {
  const out: number[] = [0x78, 0x01];
  let offset = 0;
  do {
    const remaining = raw.length - offset;
    const len = Math.min(65535, remaining);
    const last = offset + len === raw.length;
    out.push(last ? 1 : 0);
    out.push(len & 0xFF);
    out.push((len >>> 8) & 0xFF);
    const inv = (~len) & 0xFFFF;
    out.push(inv & 0xFF);
    out.push((inv >>> 8) & 0xFF);
    for (let i = 0; i < len; i++) out.push(raw[offset + i]);
    offset += len;
  } while (offset < raw.length);
  putU32(out, adler32(raw));
  return new Uint8Array(out);
}

function writePng(name: string, w: number, h: number, channels: number,
                  pixels: Uint8Array): boolean {
  const stride = w * channels;
  const raw = new Uint8Array(h * (stride + 1));
  for (let y = 0; y < h; y++) {
    const row = y * (stride + 1);
    raw[row] = 0;
    raw.set(pixels.subarray(y * stride, (y + 1) * stride), row + 1);
  }
  const idat = zlibStore(raw);
  const ihdr = new Uint8Array(13);
  ihdr[0] = (w >>> 24) & 0xFF;
  ihdr[1] = (w >>> 16) & 0xFF;
  ihdr[2] = (w >>> 8) & 0xFF;
  ihdr[3] = w & 0xFF;
  ihdr[4] = (h >>> 24) & 0xFF;
  ihdr[5] = (h >>> 16) & 0xFF;
  ihdr[6] = (h >>> 8) & 0xFF;
  ihdr[7] = h & 0xFF;
  ihdr[8] = 8;
  ihdr[9] = channels === 3 ? 2 : 6;
  ihdr[10] = 0;
  ihdr[11] = 0;
  ihdr[12] = 0;

  const parts = [
    new Uint8Array([0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A]),
    chunk("IHDR", ihdr),
    chunk("IDAT", idat),
    chunk("IEND", new Uint8Array(0))
  ];
  let total = 0;
  for (const part of parts) total += part.length;
  const png = new Uint8Array(total);
  let pos = 0;
  for (const part of parts) {
    png.set(part, pos);
    pos += part.length;
  }
  try {
    fs.writeFileSync(name, png);
    return true;
  } catch (err) {
    return false;
  }
}

export function zero_open(target: string, w: number, h: number, d: number, s: number): void {
  width = w > 0 ? Math.floor(w) : 1;
  height = h > 0 ? Math.floor(h) : 1;
  depth = d === 1 ? 1 : (d === 4 ? 4 : 3);
  scale = s > 0 ? Math.floor(s) : 1;
  filename = target;
  palette = null;
}

export function zero_update(fb: Uint8Array | number[], pal?: Uint8Array | number[] | null): boolean {
  if (pal !== null && pal !== undefined) {
    palette = new Uint8Array(pal);
  }
  if (depth === 1 && (!palette || palette.length < 256 * 3)) return false;
  const source = fb instanceof Uint8Array ? fb : new Uint8Array(fb);
  const outW = width * scale;
  const outH = height * scale;
  const channels = depth === 3 ? 3 : 4;
  const pixels = new Uint8Array(outW * outH * channels);

  for (let y = 0; y < outH; y++) {
    const sy = Math.floor(y / scale);
    for (let x = 0; x < outW; x++) {
      const sx = Math.floor(x / scale);
      const dst = (y * outW + x) * channels;
      if (depth === 1) {
        const idx = source[sy * width + sx];
        pixels[dst + 0] = palette![idx * 3 + 0];
        pixels[dst + 1] = palette![idx * 3 + 1];
        pixels[dst + 2] = palette![idx * 3 + 2];
        pixels[dst + 3] = 255;
      } else if (depth === 3) {
        const src = (sy * width + sx) * 3;
        pixels[dst + 0] = source[src + 0];
        pixels[dst + 1] = source[src + 1];
        pixels[dst + 2] = source[src + 2];
      } else {
        const src = (sy * width + sx) * 4;
        pixels[dst + 0] = source[src + 0];
        pixels[dst + 1] = source[src + 1];
        pixels[dst + 2] = source[src + 2];
        pixels[dst + 3] = source[src + 3];
      }
    }
  }
  return writePng(filename, outW, outH, channels, pixels);
}

export function zero_close(): void {
  palette = null;
}

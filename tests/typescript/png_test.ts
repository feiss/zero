import * as zero from "./zero";

let checks = 0;
function check(cond: boolean, msg: string): void {
  checks++;
  if (!cond) throw new Error("FAIL: " + msg);
}

const fbRgb = new Uint8Array([
  255, 0, 0, 0, 255, 0,
  0, 0, 255, 10, 20, 30
]);
zero.zero_open("ts_png_rgb.png", 2, 2, 3, 2);
check(zero.zero_update(fbRgb), "RGB update");

const fbRgba = new Uint8Array([
  100, 0, 0, 255, 0, 100, 0, 128,
  0, 0, 100, 64, 10, 20, 30, 200
]);
zero.zero_open("ts_png_rgba.png", 2, 2, 4, 1);
check(zero.zero_update(fbRgba), "RGBA update");

const pal = new Uint8Array(256 * 3);
pal[0] = 255;
pal[4] = 255;
pal[8] = 255;
pal[9] = 10; pal[10] = 20; pal[11] = 30;
const idx = new Uint8Array([0, 1, 2, 3]);
const idx2 = new Uint8Array([3, 2, 1, 0]);
zero.zero_open("ts_png_indexed.png", 2, 2, 1, 1);
check(!zero.zero_update(idx), "indexed guard");
check(zero.zero_update(idx, pal), "indexed palette");
check(zero.zero_update(idx2), "indexed palette reuse");

zero.zero_open("ts_png_guard.png", 2, 2, 1, 1);
check(!zero.zero_update(idx), "palette reset on open");
zero.zero_close();

console.log("typescript/png: " + checks + " checks, 0 failed");

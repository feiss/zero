import * as zero from "./zero";

const w = 320;
const h = 200;
const fb = new Uint8Array(w * h * 3);
for (let y = 0; y < h; y++) {
  for (let x = 0; x < w; x++) {
    const i = (y * w + x) * 3;
    fb[i + 0] = Math.floor(x * 255 / (w - 1));
    fb[i + 1] = Math.floor(y * 255 / (h - 1));
    fb[i + 2] = 64;
  }
}

zero.zero_open("gradient.png", w, h, 3, 1);
zero.zero_update(fb);
zero.zero_close();

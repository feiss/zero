#pragma once
// ZERO C++ PNG backend - single header, no external dependencies.

#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#define MAKE_RGB(r,g,b) (((r)) | ((g)<<8) | ((b)<<16))
#define MAKE_RGBA(r,g,b,a) (((r)) | ((g)<<8) | ((b)<<16) | ((a)<<24))

namespace zero_detail {

struct State {
  int width = 1;
  int height = 1;
  int depth = 3;
  int scale = 1;
  std::string filename;
  std::vector<uint8_t> palette;
};

inline State& state() {
  static State s;
  return s;
}

inline uint32_t crc32(const uint8_t *data, size_t len) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int k = 0; k < 8; k++) {
      crc = (crc & 1u) ? (0xEDB88320u ^ (crc >> 1)) : (crc >> 1);
    }
  }
  return crc ^ 0xFFFFFFFFu;
}

inline uint32_t adler32(const uint8_t *data, size_t len) {
  uint32_t a = 1, b = 0;
  for (size_t i = 0; i < len; i++) {
    a = (a + data[i]) % 65521u;
    b = (b + a) % 65521u;
  }
  return (b << 16) | a;
}

inline void put_u32(std::vector<uint8_t>& out, uint32_t value) {
  out.push_back((uint8_t)(value >> 24));
  out.push_back((uint8_t)(value >> 16));
  out.push_back((uint8_t)(value >> 8));
  out.push_back((uint8_t)value);
}

inline void append_chunk(std::vector<uint8_t>& out, const char tag[4],
                         const uint8_t *data, size_t len) {
  put_u32(out, (uint32_t)len);
  size_t tag_start = out.size();
  out.insert(out.end(), tag, tag + 4);
  if (len) out.insert(out.end(), data, data + len);
  uint32_t crc = crc32(out.data() + tag_start, 4 + len);
  put_u32(out, crc);
}

inline void append_stored_zlib(std::vector<uint8_t>& out, const std::vector<uint8_t>& raw) {
  out.push_back(0x78);
  out.push_back(0x01);
  size_t offset = 0;
  do {
    size_t remaining = raw.size() - offset;
    size_t len = remaining > 65535 ? 65535 : remaining;
    bool last = offset + len == raw.size();
    out.push_back(last ? 1 : 0);
    uint16_t l = (uint16_t)len;
    uint16_t nl = (uint16_t)~l;
    out.push_back((uint8_t)(l & 0xFF));
    out.push_back((uint8_t)(l >> 8));
    out.push_back((uint8_t)(nl & 0xFF));
    out.push_back((uint8_t)(nl >> 8));
    if (len) out.insert(out.end(), raw.begin() + offset, raw.begin() + offset + len);
    offset += len;
  } while (offset < raw.size());
  put_u32(out, adler32(raw.data(), raw.size()));
}

inline bool write_png(const std::string& filename, int width, int height,
                      int channels, const std::vector<uint8_t>& pixels) {
  size_t stride = (size_t)width * channels;
  std::vector<uint8_t> raw;
  raw.reserve(((size_t)height) * (stride + 1));
  for (int y = 0; y < height; y++) {
    raw.push_back(0);
    raw.insert(raw.end(), pixels.begin() + y * stride,
               pixels.begin() + (y + 1) * stride);
  }
  std::vector<uint8_t> idat;
  append_stored_zlib(idat, raw);

  std::vector<uint8_t> png;
  const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  png.insert(png.end(), sig, sig + 8);
  std::vector<uint8_t> ihdr;
  put_u32(ihdr, (uint32_t)width);
  put_u32(ihdr, (uint32_t)height);
  ihdr.push_back(8);
  ihdr.push_back(channels == 3 ? 2 : 6);
  ihdr.push_back(0);
  ihdr.push_back(0);
  ihdr.push_back(0);
  append_chunk(png, "IHDR", ihdr.data(), ihdr.size());
  append_chunk(png, "IDAT", idat.data(), idat.size());
  append_chunk(png, "IEND", nullptr, 0);

  std::ofstream file(filename, std::ios::binary);
  if (!file) return false;
  file.write((const char *)png.data(), (std::streamsize)png.size());
  return file.good();
}

} // namespace zero_detail

inline void zero_open(const char *title, int w, int h, int d, int s) {
  auto& st = zero_detail::state();
  st.width = w > 0 ? w : 1;
  st.height = h > 0 ? h : 1;
  st.depth = d == 1 ? 1 : (d == 4 ? 4 : 3);
  st.scale = s > 0 ? s : 1;
  st.filename = title ? title : "";
  st.palette.clear();
}

inline int zero_update(void *fb, void *pal = nullptr) {
  auto& st = zero_detail::state();
  if (pal) {
    st.palette.resize(256 * 3);
    std::memcpy(st.palette.data(), pal, 256 * 3);
  }
  if (st.depth == 1 && st.palette.size() < 256 * 3) return 0;

  const uint8_t *in = (const uint8_t *)fb;
  int out_w = st.width * st.scale;
  int out_h = st.height * st.scale;
  int channels = st.depth == 3 ? 3 : 4;
  std::vector<uint8_t> pixels((size_t)out_w * out_h * channels);

  for (int y = 0; y < out_h; y++) {
    int sy = y / st.scale;
    for (int x = 0; x < out_w; x++) {
      int sx = x / st.scale;
      size_t dst = ((size_t)y * out_w + x) * channels;
      if (st.depth == 1) {
        uint8_t idx = in[sy * st.width + sx];
        pixels[dst + 0] = st.palette[idx * 3 + 0];
        pixels[dst + 1] = st.palette[idx * 3 + 1];
        pixels[dst + 2] = st.palette[idx * 3 + 2];
        pixels[dst + 3] = 255;
      } else if (st.depth == 3) {
        size_t src = ((size_t)sy * st.width + sx) * 3;
        pixels[dst + 0] = in[src + 0];
        pixels[dst + 1] = in[src + 1];
        pixels[dst + 2] = in[src + 2];
      } else {
        size_t src = ((size_t)sy * st.width + sx) * 4;
        pixels[dst + 0] = in[src + 0];
        pixels[dst + 1] = in[src + 1];
        pixels[dst + 2] = in[src + 2];
        pixels[dst + 3] = in[src + 3];
      }
    }
  }
  return zero_detail::write_png(st.filename, out_w, out_h, channels, pixels) ? 1 : 0;
}

inline void zero_close() {
  zero_detail::state().palette.clear();
}

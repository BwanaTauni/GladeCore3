// png_io.cpp — экспорт внутреннего кадра 640x360 в PNG (свой кодировщик, zlib store).
#include "canvas_state.hpp"

#include <cstdio>
#include <vector>

namespace gfx {

namespace {

unsigned crc32(const unsigned char* data, std::size_t n) {
  unsigned c = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < n; ++i) {
    c ^= data[i];
    for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return c ^ 0xFFFFFFFFu;
}

void put32(std::vector<unsigned char>& out, unsigned v) {
  out.push_back(static_cast<unsigned char>(v >> 24));
  out.push_back(static_cast<unsigned char>(v >> 16));
  out.push_back(static_cast<unsigned char>(v >> 8));
  out.push_back(static_cast<unsigned char>(v));
}

void chunk(std::vector<unsigned char>& out, const char* tag,
           const std::vector<unsigned char>& data) {
  put32(out, static_cast<unsigned>(data.size()));
  std::vector<unsigned char> body;
  body.insert(body.end(), tag, tag + 4);
  body.insert(body.end(), data.begin(), data.end());
  out.insert(out.end(), body.begin(), body.end());
  put32(out, crc32(body.data(), body.size()));
}

std::vector<unsigned char> zlibStore(const std::vector<unsigned char>& raw) {
  std::vector<unsigned char> z;
  z.push_back(0x78);
  z.push_back(0x01);
  std::size_t pos = 0;
  while (pos < raw.size()) {
    std::size_t n = raw.size() - pos;
    if (n > 65535) n = 65535;
    bool last = pos + n == raw.size();
    z.push_back(last ? 1 : 0);
    unsigned len = static_cast<unsigned>(n);
    z.push_back(static_cast<unsigned char>(len & 0xFF));
    z.push_back(static_cast<unsigned char>(len >> 8));
    unsigned inv = (~len) & 0xFFFFu;
    z.push_back(static_cast<unsigned char>(inv & 0xFF));
    z.push_back(static_cast<unsigned char>(inv >> 8));
    z.insert(z.end(), raw.begin() + static_cast<long>(pos),
             raw.begin() + static_cast<long>(pos + n));
    pos += n;
  }
  unsigned a = 1, b = 0;
  for (unsigned char c : raw) {
    a = (a + c) % 65521u;
    b = (b + a) % 65521u;
  }
  put32(z, (b << 16) | a);
  return z;
}

std::vector<unsigned char> rawRgba(const Image& img) {
  std::vector<unsigned char> raw;
  raw.reserve(static_cast<std::size_t>(img.h) *
              static_cast<std::size_t>(img.w * 4 + 1));
  for (int y = 0; y < img.h; ++y) {
    raw.push_back(0);
    for (int x = 0; x < img.w; ++x) {
      Col c = img.at(x, y);
      raw.push_back(c.r);
      raw.push_back(c.g);
      raw.push_back(c.b);
      raw.push_back(255);
    }
  }
  return raw;
}

}  // namespace

bool exportPng(const std::string& path) {
  const Image& img = cv::state().fb;
  std::vector<unsigned char> out{0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  std::vector<unsigned char> ihdr;
  put32(ihdr, static_cast<unsigned>(img.w));
  put32(ihdr, static_cast<unsigned>(img.h));
  ihdr.push_back(8);
  ihdr.push_back(6);
  ihdr.push_back(0);
  ihdr.push_back(0);
  ihdr.push_back(0);
  chunk(out, "IHDR", ihdr);
  chunk(out, "IDAT", zlibStore(rawRgba(img)));
  chunk(out, "IEND", {});
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  std::fwrite(out.data(), 1, out.size(), f);
  std::fclose(f);
  return true;
}

}  // namespace gfx end

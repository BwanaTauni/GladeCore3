// png_io.cpp — экспорт кадра буфера (FHD 1920x1080) в PNG: свой кодировщик,
// deflate с фиксированным Хаффманом и LZ77-совпадениями по хеш-таблице.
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
  std::vector<unsigned char> body(tag, tag + 4);
  body.insert(body.end(), data.begin(), data.end());
  out.insert(out.end(), body.begin(), body.end());
  put32(out, crc32(body.data(), body.size()));
}

// Писатель бит: deflate копит биты младшими вперёд.
struct BitOut {
  std::vector<unsigned char> z;
  unsigned long long buf = 0;
  int nbits = 0;
  void bits(unsigned v, int n) {
    buf |= static_cast<unsigned long long>(v) << nbits;
    nbits += n;
    while (nbits >= 8) {
      z.push_back(static_cast<unsigned char>(buf & 0xFFu));
      buf >>= 8;
      nbits -= 8;
    }
  }
  // Код Хаффмана: в поток пишется старшим битом вперёд.
  void huff(unsigned code, int n) {
    unsigned r = 0;
    for (int i = 0; i < n; ++i) r = (r << 1) | ((code >> i) & 1u);
    bits(r, n);
  }
  void flush() {
    if (nbits > 0) z.push_back(static_cast<unsigned char>(buf & 0xFFu));
    buf = 0;
    nbits = 0;
  }
};

void fixedLit(BitOut& b, int sym) {
  if (sym < 144) b.huff(0x30u + static_cast<unsigned>(sym), 8);
  else if (sym < 256) b.huff(0x190u + static_cast<unsigned>(sym - 144), 9);
  else if (sym < 280) b.huff(static_cast<unsigned>(sym - 256), 7);
  else b.huff(0xC0u + static_cast<unsigned>(sym - 280), 8);
}

const int kLenBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23,
                          27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163,
                          195, 227, 258};
const int kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                           2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const int kDistBase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97,
                           129, 193, 257, 385, 513, 769, 1025, 1537, 2049,
                           3073, 4097, 6145, 8193, 12289, 16385, 24577};
const int kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6,
                            6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12,
                            13, 13};

void emitMatch(BitOut& b, int len, int dist) {
  int li = 28;
  while (li > 0 && len < kLenBase[li]) --li;
  fixedLit(b, 257 + li);
  if (kLenExtra[li] > 0) b.bits(static_cast<unsigned>(len - kLenBase[li]),
                                kLenExtra[li]);
  int di = 29;
  while (di > 0 && dist < kDistBase[di]) --di;
  b.huff(static_cast<unsigned>(di), 5);
  if (kDistExtra[di] > 0) b.bits(static_cast<unsigned>(dist - kDistBase[di]),
                                 kDistExtra[di]);
}

// Хеш трёх байт позиции p (для таблицы совпадений LZ77).
int hash3(const std::vector<unsigned char>& raw, std::size_t p) {
  unsigned h = (static_cast<unsigned>(raw[p]) << 10) ^
               (static_cast<unsigned>(raw[p + 1]) << 5) ^
               static_cast<unsigned>(raw[p + 2]);
  return static_cast<int>(h & 32767u);
}

// Лучшее совпадение в позиции pos: (длина, дистанция); длина 0 — нет.
void bestMatch(const std::vector<unsigned char>& raw, std::size_t pos,
               int cand, int& bestLen, int& bestDist) {
  bestLen = 0;
  bestDist = 0;
  if (pos + 3 > raw.size() || cand < 0) return;
  int d = static_cast<int>(pos) - cand;
  if (d <= 0 || d > 32768) return;
  int maxL = static_cast<int>(raw.size() - pos < 258 ? raw.size() - pos : 258);
  int l = 0;
  while (l < maxL &&
         raw[static_cast<std::size_t>(cand + l)] == raw[pos + static_cast<std::size_t>(l)])
    ++l;
  if (l >= 3) {
    bestLen = l;
    bestDist = d;
  }
}

// Занести позиции совпадения в хеш-таблицу, чтобы следующие искали по ним.
void pushHashes(const std::vector<unsigned char>& raw, std::size_t from,
                std::size_t to, std::vector<int>& head) {
  std::size_t last = raw.size() >= 2 ? raw.size() - 2 : raw.size();
  if (to > last) to = last;
  for (std::size_t p = from; p < to; ++p)
    head[static_cast<std::size_t>(hash3(raw, p))] = static_cast<int>(p);
}

std::vector<unsigned char> deflateFixed(const std::vector<unsigned char>& raw) {
  std::vector<int> head(32768, -1);
  BitOut b;
  b.z.push_back(0x78);
  b.z.push_back(0x01);
  b.bits(1, 1);  // BFINAL
  b.bits(1, 2);  // BTYPE = фиксированный Хаффман
  const std::size_t n = raw.size();
  std::size_t pos = 0;
  while (pos < n) {
    int bestLen = 0, bestDist = 0;
    if (pos + 3 <= n) {
      int h = hash3(raw, pos);
      int cand = head[static_cast<std::size_t>(h)];
      head[static_cast<std::size_t>(h)] = static_cast<int>(pos);
      bestMatch(raw, pos, cand, bestLen, bestDist);
    }
    if (bestLen >= 3) {
      emitMatch(b, bestLen, bestDist);
      pushHashes(raw, pos + 1, pos + 1 + static_cast<std::size_t>(bestLen), head);
      pos += static_cast<std::size_t>(bestLen);
    } else {
      fixedLit(b, raw[pos]);
      ++pos;
    }
  }
  fixedLit(b, 256);
  b.flush();
  unsigned a = 1, s = 0;
  for (unsigned char c : raw) {
    a = (a + c) % 65521u;
    s = (s + a) % 65521u;
  }
  put32(b.z, (s << 16) | a);
  return b.z;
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
  chunk(out, "IDAT", deflateFixed(rawRgba(img)));
  chunk(out, "IEND", {});
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  std::fwrite(out.data(), 1, out.size(), f);
  std::fclose(f);
  return true;
}

}  // namespace gfx end

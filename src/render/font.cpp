// font.cpp — загрузка JSON-шрифта 5x7 и отрисовка строк с переносом по словам.
#include "font.hpp"

#include <cstdio>

#include "../core/json.hpp"

namespace rnd {

using gfx::Col;

unsigned int utf8Next(const std::string& s, std::size_t& i) {
  unsigned char c = static_cast<unsigned char>(s[i]);
  if (c < 0x80) {
    ++i;
    return c;
  }
  int extra = 0;
  unsigned int cp = 0;
  if ((c & 0xE0) == 0xC0) {
    extra = 1;
    cp = c & 0x1F;
  } else if ((c & 0xF0) == 0xE0) {
    extra = 2;
    cp = c & 0x0F;
  } else if ((c & 0xF8) == 0xF0) {
    extra = 3;
    cp = c & 0x07;
  } else {
    ++i;
    return '?';
  }
  if (i + static_cast<std::size_t>(extra) >= s.size()) {
    ++i;
    return '?';
  }
  for (int k = 1; k <= extra; ++k) {
    unsigned char cc = static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]);
    if ((cc & 0xC0) != 0x80) {
      ++i;
      return '?';
    }
    cp = (cp << 6) | (cc & 0x3F);
  }
  i += static_cast<std::size_t>(extra + 1);
  return cp;
}

unsigned int fontFold(unsigned int cp) {
  if (cp >= 0x0430 && cp <= 0x044F) cp -= 0x20;  // а-я -> А-Я
  if (cp == 0x0451) cp = 0x0401;                 // ё -> Ё
  return cp;
}

namespace {

// Разбор строки вида "01110/10001/...": 7 строк по w бит (старший бит слева).
Glyph parseRows(const std::string& bits, int w) {
  Glyph g{};
  g.w = static_cast<unsigned char>(w);
  int row = 0;
  int col = 0;
  for (char ch : bits) {
    if (ch == '/') {
      ++row;
      col = 0;
      if (row >= 7) break;
      continue;
    }
    if (row >= 7 || col >= w) continue;
    if (ch == '1') g.rows[row] |= static_cast<unsigned char>(1u << (w - 1 - col));
    ++col;
  }
  return g;
}

}  // namespace

bool BitmapFont::load(const std::string& path) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  std::string text;
  char buf[4096];
  std::size_t n = 0;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
  std::fclose(f);
  core::JsonError err;
  core::JVal root = core::parseJson(text, err);
  if (!err.ok) return false;
  const core::JVal* met = root.find("metrics");
  int gw = advance - 1;
  if (met) {
    height = met->find("h") ? met->find("h")->asInt(7) : 7;
    advance = met->find("adv") ? met->find("adv")->asInt(6) : 6;
    spaceAdv = met->find("space") ? met->find("space")->asInt(advance - 2)
                                  : advance - 2;
    gw = met->find("w") ? met->find("w")->asInt(advance - 1) : advance - 1;
    if (spaceAdv < 1) spaceAdv = 1;
  }
  const core::JVal* gl = root.find("glyphs");
  if (!gl || !gl->isObj()) return false;
  for (const auto& kv : gl->obj) {
    if (kv.first.empty()) continue;
    std::size_t pos = 0;
    unsigned int code = utf8Next(kv.first, pos);
    glyphs[fontFold(code)] = parseRows(kv.second.asStr(), gw);
  }
  loaded = !glyphs.empty();
  return loaded;
}

int BitmapFont::width(const std::string& s) const {
  int w = 0;
  std::size_t i = 0;
  while (i < s.size()) {
    unsigned int c = utf8Next(s, i);
    w += (c == ' ') ? spaceAdv : advance;
  }
  return w;
}

void BitmapFont::draw(int x, int y, const std::string& s, Col c) const {
  int cx = x;
  std::size_t i = 0;
  while (i < s.size()) {
    unsigned int ch = utf8Next(s, i);
    if (ch == ' ') {
      cx += spaceAdv;
      continue;
    }
    auto it = glyphs.find(fontFold(ch));
    if (it == glyphs.end()) {
      cx += advance;
      continue;
    }
    const Glyph& g = it->second;
    for (int r = 0; r < 7; ++r)
      for (int col = 0; col < g.w; ++col)
        if (g.rows[r] & (1u << (g.w - 1 - col))) gfx::px(cx + col, y + r, c);
    cx += advance;
  }
}

void BitmapFont::drawShade(int x, int y, const std::string& s, Col c,
                           Col shade) const {
  draw(x + 1, y + 1, s, shade);
  draw(x, y, s, c);
}

std::vector<std::string> BitmapFont::wrapLines(int maxW,
                                               const std::string& s) const {
  std::vector<std::string> out;
  std::string line;
  std::string word;
  auto flushWord = [&]() {
    if (word.empty()) return;
    std::string probe = line.empty() ? word : line + " " + word;
    if (width(probe) > maxW && !line.empty()) {
      out.push_back(line);
      line = word;
    } else {
      line = probe;
    }
    word.clear();
  };
  for (std::size_t i = 0; i < s.size();) {
    if (s[i] == '\n') {
      flushWord();
      out.push_back(line);
      line.clear();
      ++i;
      continue;
    }
    std::size_t start = i;
    unsigned int c = utf8Next(s, i);
    std::string chunk = s.substr(start, i - start);
    if (c == ' ') flushWord();
    else word += chunk;
  }
  flushWord();
  if (!line.empty()) out.push_back(line);
  return out;
}

void BitmapFont::drawWrapped(int x, int y, int maxW, const std::string& s,
                             Col c, int lineGap) const {
  auto lines = wrapLines(maxW, s);
  int cy = y;
  for (const auto& ln : lines) {
    draw(x, cy, ln, c);
    cy += height + lineGap;
  }
}

int BitmapFont::wrapHeight(int maxW, const std::string& s, int lineGap) const {
  auto lines = wrapLines(maxW, s);
  if (lines.empty()) return 0;
  return static_cast<int>(lines.size()) * (height + lineGap) - lineGap;
}

}  // namespace rnd end

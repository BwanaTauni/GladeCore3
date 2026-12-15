#pragma once
// font.hpp — растровый шрифт 5x7 из data/font_cyr5x7.json (кириллица и цифры).
// Коды символов — полные коды Юникода; строчные буквы рисуются заглавными.
#include <string>
#include <unordered_map>
#include <vector>

#include "../core/math2d.hpp"
#include "gfx.hpp"
#include "palette.hpp"

namespace rnd {

struct Glyph {
  unsigned char rows[7];
  unsigned char w;
};

struct BitmapFont {
  std::unordered_map<unsigned int, Glyph> glyphs;
  int height = 7;
  int advance = 6;
  int spaceAdv = 4;
  bool loaded = false;

  bool load(const std::string& path);
  int width(const std::string& s) const;
  void draw(int x, int y, const std::string& s, gfx::Col c) const;
  void drawShade(int x, int y, const std::string& s, gfx::Col c,
                 gfx::Col shade) const;
  void drawWrapped(int x, int y, int maxW, const std::string& s, gfx::Col c,
                   int lineGap = 2) const;
  int wrapHeight(int maxW, const std::string& s, int lineGap = 2) const;
  std::vector<std::string> wrapLines(int maxW, const std::string& s) const;
};

// Декодировать один символ UTF-8 из позиции i (i сдвигается вперёд).
unsigned int utf8Next(const std::string& s, std::size_t& i);

// Привести символ к тому виду, в котором он есть в шрифте (заглавные).
unsigned int fontFold(unsigned int cp);

}  // namespace rnd // end

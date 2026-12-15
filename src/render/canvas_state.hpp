#pragma once
// canvas_state.hpp — общее состояние растрового холста для canvas.cpp и png_io.cpp.
#include "gfx.hpp"

namespace gfx {
namespace cv {

struct Canvas {
  Image fb;
  RectF clip{0.f, 0.f, 640.f, 360.f};
  bool hasClip = false;
  bool additive = false;
};

Canvas& state();
void ensureCanvas(int w, int h);
inline unsigned char addClamp(unsigned char a, unsigned char b) {
  int v = static_cast<int>(a) + static_cast<int>(b);
  return static_cast<unsigned char>(v > 255 ? 255 : v);
}

void blendPx(int x, int y, Col c);

}  // namespace cv
}  // namespace gfx

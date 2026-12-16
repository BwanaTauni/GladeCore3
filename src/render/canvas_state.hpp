#pragma once
// canvas_state.hpp — общее состояние растрового холста для canvas.cpp и png_io.cpp.
// Буфер кадра хранится в физических пикселях (FHD 1920x1080); сцены и интерфейс
// рисуют в логических координатах 640x360, которые зум и поля переводят в буфер.
#include "gfx.hpp"

namespace gfx {
namespace cv {

struct Canvas {
  Image fb;
  RectF clip{0.f, 0.f, 1920.f, 1080.f};  // обрезка в физ. пикселях буфера
  bool hasClip = false;
  bool additive = false;
  float zoom = 3.f;   // логический пиксель -> пиксели буфера
  int offX = 0;       // поля слева/сверху, если буфер не кратен 640x360
  int offY = 0;
  bool phys = false;  // прямой режим: координаты уже в пикселях буфера (герой)
};

Canvas& state();
void ensureCanvas(int w, int h);
void configureCanvas(int w, int h);  // размер буфера, зум 640x360 и поля
inline unsigned char addClamp(unsigned char a, unsigned char b) {
  int v = static_cast<int>(a) + static_cast<int>(b);
  return static_cast<unsigned char>(v > 255 ? 255 : v);
}

void blendPx(int x, int y, Col c);

}  // namespace cv
}  // namespace gfx

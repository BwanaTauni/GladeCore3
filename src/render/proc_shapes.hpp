#pragma once
// proc_shapes.hpp — процедурные фигуры и иконки: рисуются кодом из пикселей.
#include "../core/math2d.hpp"
#include "gfx.hpp"
#include "palette.hpp"

namespace rnd {

// Иконка предмета 16x16 по форме из data (shape): рисуется в точку (x,y).
void drawItemIcon(const std::string& shape, int x, int y);

// Процедурная иконка солнца/луны по часу суток (16x16 в точке x,y).
void drawSkyIcon(float hour, int x, int y);

// Зерно/шум по хешу — стабильные значения для рисунка травы, коры, земли.
float hash01(int x, int y, int seed);

// Треугольная/ромбовидная фигуры для кроны и теней.
void drawBlob(int cx, int cy, int r, gfx::Col c, int seed, bool speckle);
void drawShadowEllipse(int cx, int cy, int rx, int ry, gfx::Col shadow, float strength);

}  // namespace rnd // end

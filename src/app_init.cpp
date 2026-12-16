// app_init.cpp — запуск приложения GladeCore: аргументы, данные, мир, камера.
#include "app.hpp"

#include <cstdio>
#include <cstring>

#include "render/font.hpp"
#include "render/gfx.hpp"

namespace app {

namespace {

const std::string kUsage =
    "GladeCore: поляна. Запуск: game [--data-dir DIR] [--scenario NAME]\n"
    "  [--out-dir DIR] [--no-audio] [--list-scenarios]\n"
    "Сценарии снимков: shot_glade shot_chop shot_fall shot_inventory\n"
    "  shot_workbench shot_night\n";

bool takeArg(int argc, char** argv, int& i, const char* key,
             std::string& out) {
  if (std::strcmp(argv[i], key) != 0) return false;
  if (i + 1 >= argc) return false;
  out = argv[++i];
  return true;
}

// Разбор командной строки; false — выход без запуска (справка/список).
bool parseArgs(App& a, int argc, char** argv, std::string& err) {
  for (int i = 1; i < argc; ++i) {
    if (takeArg(argc, argv, i, "--data-dir", a.dataDir)) continue;
    if (takeArg(argc, argv, i, "--out-dir", a.outDir)) continue;
    if (takeArg(argc, argv, i, "--scenario", a.scenario)) continue;
    if (std::strcmp(argv[i], "--no-audio") == 0) {
      a.audioOn = false;
      continue;
    }
    if (std::strcmp(argv[i], "--list-scenarios") == 0) {
      std::fputs("shot_glade shot_chop shot_fall shot_inventory "
                 "shot_workbench shot_night\n", stdout);
      return false;
    }
    if (std::strcmp(argv[i], "--help") == 0 ||
        std::strcmp(argv[i], "-h") == 0) {
      std::fputs(kUsage.c_str(), stdout);
      return false;
    }
    err = std::string("неизвестный аргумент: ") + argv[i];
    return false;
  }
  return true;
}

}  // namespace

bool init(App& a, int argc, char** argv, std::string& err) {
  if (!parseArgs(a, argc, argv, err)) return false;
  core::Status st = a.ses.loadData(a.dataDir);
  if (!st.ok) {
    err = "данные не загружены: " + st.msg;
    return false;
  }
  if (!a.font.load(a.dataDir + "/font_cyr5x7.json")) {
    err = "не загружен шрифт data/font_cyr5x7.json";
    return false;
  }
  a.ui.font = &a.font;
  a.ses.newGame(20261215u);
  int grassCount = a.ses.tun.grassCount;
  if (grassCount < 0) grassCount = 0;
  a.fx.grass.init(424242u, a.ses.world.boundsW, a.ses.world.boundsH, grassCount);
  a.fx.fxSeed = 777001ull;
  a.fx.wind.time = 12.5f;
  a.fx.wind.update(0.016f);
  // Буфер кадра FHD из tuning; сцены и интерфейс рисуют в логических 640x360,
  // поэтому камера держит ровно логический кадр (его зум растягивает в буфер).
  gfx::configureCanvas(a.ses.tun.internalW, a.ses.tun.internalH);
  a.cam.halfW = static_cast<float>(gfx::kLogicalW) * 0.5f;
  a.cam.halfH = static_cast<float>(gfx::kLogicalH) * 0.5f;
  a.cam.snapTo(a.ses.player.pos, a.ses.world.boundsW, a.ses.world.boundsH);
  a.playTime = 0.f;
  a.hintTimer = 0.f;
  a.hoverId = -1;
  a.aim = a.ses.player.pos + core::Vec2{0.f, -30.f};
  return true;
}

void shutdown(App& a) {
  a.audio.shutdown();
  a.fx.grass.stems.clear();
  a.fx.particles.clear();
  a.fx.sway.clear();
}

}  // namespace app end

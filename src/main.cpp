// main.cpp — точка входа GladeCore: окно игры или сценарий снимка FHD 1920x1080.
#include <cstdio>
#include <string>

#include "app.hpp"
#include "render/gfx.hpp"

int main(int argc, char** argv) {
  app::App a;
  std::string err;
  // Сначала узнаём режим: сценарий снимка идёт без окна (программный холст).
  bool scenarioMode = false;
  for (int i = 1; i < argc; ++i)
    if (std::string(argv[i]) == "--scenario") scenarioMode = true;
  gfx::useSoftWindow(scenarioMode);
  if (!app::init(a, argc, argv, err)) {
    if (!err.empty()) std::fprintf(stderr, "ОШИБКА: %s\n", err.c_str());
    return 1;
  }
  if (!scenarioMode) {
    if (!gfx::init("GladeCore: поляна", a.ses.tun.windowW, a.ses.tun.windowH)) {
      std::fprintf(stderr, "ОШИБКА: окно не открылось (нет видеокарты или "
                           "сборка без raylib)\n");
      std::fprintf(stderr, "подсказка: используйте --scenario shot_glade\n");
      app::shutdown(a);
      return 1;
    }
    if (a.audioOn) a.audio.init();
  }
  int code = 0;
  if (!a.scenario.empty()) {
    code = app::runScenario(a, a.scenario);
  } else {
    code = app::runGame(a);
  }
  if (!scenarioMode) gfx::shutdown();
  app::shutdown(a);
  return code;
}

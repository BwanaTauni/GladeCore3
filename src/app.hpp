#pragma once
// app.hpp — общее состояние приложения GladeCore: сессия, физика, камера, интерфейс.
#include <string>

#include "audio/audio_out.hpp"
#include "core/session.hpp"
#include "physics/fx_bindings.hpp"
#include "render/camera.hpp"
#include "render/font.hpp"
#include "render/ui.hpp"
#include "render/world_draw.hpp"

namespace app {

struct App {
  core::GameSession ses;
  phys::FxSystems fx;
  rnd::Camera3Q cam;
  rnd::BitmapFont font;
  rnd::UiState ui;
  snd::AudioOut audio;

  std::string dataDir = "data";
  std::string outDir = "detprof/reports/previews";
  std::string scenario;
  bool running = true;
  bool audioOn = true;
  bool buildMode = false;
  bool hintDone = false;

  // Прицел и призрак постройки.
  int hoverId = -1;
  core::Vec2 aim{640.f, 460.f};
  core::Vec2 ghostCorner{0.f, 0.f};
  bool ghostOk = false;

  // Таймеры интерфейса.
  float stepTimer = 0.f;
  float hintTimer = 0.f;
  float playTime = 0.f;

  // Всплывающие подсказки текущего кадра.
  std::string lastMsg;
};

// Инициализация: данные, шрифт, мир, трава, камера. Возвращает false при ошибке.
bool init(App& a, int argc, char** argv, std::string& err);

// Завершение: выгрузка ресурсов.
void shutdown(App& a);

// Ввод игрока за кадр: клавиши/мышь -> команда симуляции и действия UI.
void handleInput(App& a, core::Command& cmd);

// Шаг симуляции и физики на dt секунд.
void update(App& a, const core::Command& cmd, float dt);

// Кадр: мир + интерфейс (пишет во внутренний буфер 640x360).
void render(App& a);

// Сценарии превью: --scenario shot_glade и т.п. Возвращает код выхода.
int runScenario(App& a, const std::string& name);

// Запуск цикла игры (окно).
int runGame(App& a);

// Вспомогательные действия (используются вводом и сценариями).
void doChopSwing(App& a, const core::Command& cmd);
void doUseStation(App& a);
void doBuildAtCursor(App& a);
void computeGhost(App& a);
void syncFxFromEvents(App& a);
void updateUiState(App& a);
void pushMsg(App& a, const std::string& m, float t = 2.0f);
core::Vec2 aimWorld(App& a);
void updateHover(App& a);

}  // namespace app

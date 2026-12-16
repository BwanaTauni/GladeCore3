#pragma once
// sandbox_export.hpp — выгрузка состояния песочницы в JSON (для движков
// отрисовки, WASM-обёрток и сверки детерминизма C++ <-> JS).
#include <string>

#include "sandbox_scene.hpp"

namespace phys {

// Полный снимок сцены: герой, атомы, трава, дерево, монстр.
std::string exportSceneJson(const SandboxScene& sc);

}  // namespace phys // end

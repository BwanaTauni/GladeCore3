#pragma once
// save.hpp — сохранение и загрузка сессии (версия 1), с понятными ошибками.
#include <string>

#include "session.hpp"

namespace core {

constexpr int kSaveVersion = 1;

Status saveSession(const GameSession& s, const std::string& path);
Status loadSession(GameSession& s, const std::string& path);

}  // namespace core // end

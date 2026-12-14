#pragma once
// registry.hpp — справочники контента из data/: предметы, слоты, рецепты, объекты.
#include <string>
#include <utility>
#include <vector>

#include "math2d.hpp"
#include "status.hpp"

namespace core {

struct CostPart {
  std::string id;
  int count = 0;
};

struct ItemDef {
  std::string id;
  std::string name;
  std::string kind;
  std::vector<std::string> slots;
  int maxStack = 1;
  std::vector<std::pair<std::string, double>> mods;
  std::string shape;
  bool hidden = false;
  double mod(const std::string& key) const;
};

struct SlotDef {
  std::string id;
  std::string name;
};

struct RecipeDef {
  std::string id;
  std::string outId;
  int outCount = 1;
  std::vector<CostPart> needs;
  std::string station;
};

struct ObjDef {
  std::string type;
  int hp = 0;
  float radius = 0.f;
  std::string dropItem;
  int dropMin = 0;
  int dropMax = 0;
  int fallMs = 0;
  float swayImpulse = 0.f;
  int crownW = 0;
  int crownH = 0;
  int footprint = 0;
  std::vector<CostPart> buildCost;
  float interactRadius = 0.f;
  float lampRadius = 0.f;
  std::string lampColor;
  float lampFlicker = 0.f;
};

struct Layout {
  float boundsW = 0.f;
  float boundsH = 0.f;
  Vec2 start;
  std::vector<Vec2> trees;
};

class Registry {
 public:
  Status load(const std::string& dataDir);
  const ItemDef* item(const std::string& id) const;
  const RecipeDef* recipe(const std::string& id) const;
  const ObjDef* object(const std::string& type) const;
  const SlotDef* slot(const std::string& id) const;
  const std::string& error() const { return error_; }

  std::vector<ItemDef> items;
  std::vector<SlotDef> slots;
  std::vector<RecipeDef> recipes;
  std::vector<ObjDef> objects;
  Layout layout;

 private:
  std::string error_;
};

// Проверка ссылочной целостности справочников: все ссылки существуют, числа > 0.
Status validateRegistry(const Registry& reg);

}  // namespace core // end

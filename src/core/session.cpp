// session.cpp — тик симуляции: движение, замах, рубка, падение, дропы, часы.
#include "session.hpp"

#include <cmath>
#include <cstdio>

#include "chop.hpp"

namespace core {

Status GameSession::loadData(const std::string& dataDir) {
  Status s = reg.load(dataDir);
  if (!s.ok) return s;
  s = tun.load(dataDir + "/tuning.json");
  if (!s.ok) return s;
  return Status::Ok();
}

void GameSession::newGame(unsigned int sd) {
  seed = sd;
  rng = Rng(sd ? static_cast<std::uint64_t>(sd) * 2654435761ull + 12345ull
               : 88172645463325252ull);
  world.clear();
  world.boundsW = reg.layout.boundsW > 0.f ? reg.layout.boundsW : 1400.f;
  world.boundsH = reg.layout.boundsH > 0.f ? reg.layout.boundsH : 900.f;
  player.reset();
  player.pos = reg.layout.start;
  player.radius = tun.playerRadius;
  inv.init(tun.totalSlots());
  equip.clear();
  events.clear();
  clock = (tun.startHour - 6.f) * 10.f;
  if (clock < 0.f) clock += 240.f;
  day = 1;
  tickNo = 0;
  const ObjDef* treeDef = reg.object("tree");
  float hp = treeDef ? static_cast<float>(treeDef->hp) : 24.f;
  float rad = treeDef ? treeDef->radius : 6.f;
  for (const auto& p : reg.layout.trees) {
    Entity e;
    e.type = ObjType::TREE;
    e.state = EntState::STANDING;
    e.pos = p;
    e.radius = rad;
    e.hp = hp;
    world.addEntity(e);
  }
  world.nextId = world.nextId < 1 ? 1 : world.nextId;
}

float GameSession::hourOfDay() const {
  float h = 6.f + clock / (tun.dayLengthS > 0.f ? tun.dayLengthS : 240.f) * 24.f;
  while (h >= 24.f) h -= 24.f;
  while (h < 0.f) h += 24.f;
  return h;
}

void GameSession::clockText(char* buf, int n) const {
  float h = hourOfDay();
  int hh = static_cast<int>(h);
  int mm = static_cast<int>((h - hh) * 60.f);
  if (mm >= 60) mm = 59;
  std::snprintf(buf, static_cast<std::size_t>(n), "ДЕНЬ %d  %02d:%02d", day, hh,
                mm);
}

Stats GameSession::stats() const { return computeStats(reg, equip); }

int GameSession::activeDropCount() const { return countDrops(world); }

void GameSession::pickHotbar(int idx) {
  if (idx < 0 || idx >= tun.hotbar) return;
  inv.selected = idx;
}

int GameSession::workbenchInAura(Vec2 pos) const {
  const ObjDef* wb = reg.object("workbench");
  float r = wb ? wb->interactRadius : 34.f;
  int best = -1;
  float bestD = 0.f;
  for (const auto& e : world.entities) {
    if (e.type != ObjType::WORKBENCH) continue;
    float d = dist(pos, e.pos);
    if (d <= r && (best < 0 || d < bestD)) {
      best = e.id;
      bestD = d;
    }
  }
  return best;
}

namespace {

void startSwing(GameSession& s, const Stats& st) {
  s.player.swinging = true;
  s.player.swingT = 0.f;
  s.player.swingDur = static_cast<float>(s.tun.swingMs);
  s.player.swingApplied = false;
  s.player.swingCd = 0.f;
  s.player.swingTargetId =
      s.world.findChopTarget(s.player.pos, s.player.facing, s.tun.reachCenter);
  s.events.push(Ev::SWING_START, s.player.pos.x, s.player.pos.y,
                static_cast<float>(st.treeDamage), s.player.swingTargetId);
}

void stepSwing(GameSession& s, const Stats& st, float dt) {
  Player& p = s.player;
  if (p.swingCd > 0.f) {
    p.swingCd -= dt * 1000.f;
    if (p.swingCd < 0.f) p.swingCd = 0.f;
  }
  if (!p.swinging) return;
  p.swingT += dt * 1000.f;
  float hitAt = p.swingDur * s.tun.swingFrac;
  if (!p.swingApplied && p.swingT >= hitAt) {
    p.swingApplied = true;
    if (p.swingTargetId >= 0) {
      DropCtx c{&s.reg, &s.tun, &s.rng, &s.events};
      applyChopHit(s.world, p.swingTargetId, st.treeDamage, p.pos, c);
    }
  }
  if (p.swingT >= p.swingDur) {
    p.swinging = false;
    float cd = static_cast<float>(st.chopIntervalMs) - p.swingDur;
    p.swingCd = cd > 0.f ? cd : 0.f;
  }
}

void stepClock(GameSession& s, float dt) {
  float len = s.tun.dayLengthS > 0.f ? s.tun.dayLengthS : 240.f;
  s.clock += dt;
  while (s.clock >= len) {
    s.clock -= len;
    ++s.day;
  }
}

}  // namespace

EventQueue& GameSession::tick(const Command& cmd) {
  events.clear();
  ++tickNo;
  const float dt = 1.f / 60.f;
  if (paused) return events;
  Stats st = stats();
  Vec2 wish{cmd.mx, cmd.my};
  if (!finite2(wish)) wish = Vec2{0.f, 0.f};
  movePlayer(player, wish, dt, world, st.moveSpeed);
  if (player.hitFlash > 0.f) player.hitFlash -= dt;
  player.breathT += dt;
  bool wantSwing = (cmd.chopHeld || cmd.chopPressed) && !player.swinging &&
                   player.swingCd <= 0.f;
  if (wantSwing) startSwing(*this, st);
  stepSwing(*this, st, dt);
  DropCtx c{&reg, &tun, &rng, &events};
  tickFalling(world, dt, c);
  tickDrops(world, player, inv, dt, c);
  stepClock(*this, dt);
  return events;
}

}  // namespace core end

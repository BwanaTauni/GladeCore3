#pragma once
// backends.hpp — контракт двух бэкендов окна: gfx_rl (raylib) и gfx_soft (без окна).
#include "gfx.hpp"

namespace gfx_rl {
bool init(const char* title, int winW, int winH);
void shutdown();
bool windowAlive();
bool shouldClose();
void toggleFullscreen();
void setVsync(bool on);
void pollInput();
float frameTime();
void present();
bool keyDown(int k);
bool keyPressed(int k);
bool mouseDown(int button);
bool mousePressed(int button);
void mousePos(float& x, float& y);
}  // namespace gfx_rl

namespace gfx_soft {
bool init(const char* title, int winW, int winH);
void shutdown();
bool windowAlive();
bool shouldClose();
void toggleFullscreen();
void setVsync(bool on);
void pollInput();
float frameTime();
void present();
bool keyDown(int k);
bool keyPressed(int k);
bool mouseDown(int button);
bool mousePressed(int button);
void mousePos(float& x, float& y);
void setMousePos(float x, float y);
}  // namespace gfx_soft

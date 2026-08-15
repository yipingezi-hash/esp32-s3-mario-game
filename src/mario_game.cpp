#include "mario_game.h"
#include "game.h"
#include "input.h"
#include "config.h"

static Game g_mario;
static U8G2* g_disp = nullptr;
static uint32_t g_nextFrameMs = 0;
static bool g_wantsExit = false;

void marioGameBegin(U8G2& display) {
  g_disp = &display;
  g_wantsExit = false;
  g_mario.begin(display);
  g_nextFrameMs = millis();
  // Draw title immediately so user isn't staring at a blank/stale frame
  g_mario.render();
}

void marioGameTick() {
  if (!g_disp) return;

  const InputState& in = inputGet();
  if (in.backPressed) {
    g_wantsExit = true;
    return;
  }

  // Edge flags (start/jump/...) live only until the next inputUpdate().
  // If we skip update() while waiting for FRAME_MS, those presses are lost.
  const bool hasEdge = in.startPressed || in.jumpPressed || in.pausePressed ||
                       in.restartPressed || in.spacePressed;

  const uint32_t now = millis();
  const bool frameDue = (int32_t)(now - g_nextFrameMs) >= 0;
  if (!frameDue && !hasEdge) {
    return;
  }
  if (frameDue) {
    g_nextFrameMs = now + FRAME_MS;
  }

  g_mario.update();
  g_mario.render();
}

bool marioGameWantsExit() { return g_wantsExit; }

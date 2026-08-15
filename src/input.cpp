#include "input.h"
#include "config.h"

static InputState g_in{};
static uint32_t g_lastLeft = 0;
static uint32_t g_lastRight = 0;
static uint32_t g_lastJump = 0;
static bool g_jumpWasDown = false;

void inputBegin() {
  g_in = {};
  g_jumpWasDown = false;
}

void inputUpdate() {
  const uint32_t now = millis();
  g_in.jumpPressed = false;
  g_in.spacePressed = false;
  g_in.pausePressed = false;
  g_in.restartPressed = false;
  g_in.startPressed = false;
  g_in.menu1Pressed = false;
  g_in.menu2Pressed = false;
  g_in.backPressed = false;

  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c < 0) break;
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';

    switch (c) {
      case 'a':
        g_lastLeft = now;
        break;
      case 'd':
        g_lastRight = now;
        break;
      case 'w':
      case 'j':
        g_lastJump = now;
        break;
      case ' ':
        g_lastJump = now;
        g_in.spacePressed = true;
        break;
      case 'p':
        g_in.pausePressed = true;
        break;
      case 'r':
        g_in.restartPressed = true;
        break;
      case 's':
      case '\n':
      case '\r':
        g_in.startPressed = true;
        break;
      case '1':
        g_in.menu1Pressed = true;
        break;
      case '2':
        g_in.menu2Pressed = true;
        break;
      case '0':
      case 'q':
        g_in.backPressed = true;
        break;
      default:
        break;
    }
  }

  g_in.left = (now - g_lastLeft) <= KEY_HOLD_MS && g_lastLeft != 0;
  g_in.right = (now - g_lastRight) <= KEY_HOLD_MS && g_lastRight != 0;
  const bool jumpDown = (now - g_lastJump) <= KEY_HOLD_MS && g_lastJump != 0;
  g_in.jump = jumpDown;
  if (jumpDown && !g_jumpWasDown) {
    g_in.jumpPressed = true;
  }
  g_jumpWasDown = jumpDown;
}

const InputState& inputGet() { return g_in; }

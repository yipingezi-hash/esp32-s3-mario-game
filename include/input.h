#pragma once
#include <Arduino.h>

struct InputState {
  bool left;
  bool right;
  bool jump;         // held (with timeout)
  bool jumpPressed;  // edge this frame (w/space/j)
  bool spacePressed; // edge: space only (dance hit)
  bool pausePressed;
  bool restartPressed;
  bool startPressed;
  bool menu1Pressed; // '1'
  bool menu2Pressed; // '2'
  bool backPressed;  // '0' / 'q'
};

void inputBegin();
void inputUpdate();
const InputState& inputGet();

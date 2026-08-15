#pragma once
#include <Arduino.h>

struct InputState {
  bool left;
  bool right;
  bool jump;       // held (with timeout)
  bool jumpPressed; // edge this frame
  bool pausePressed;
  bool restartPressed;
  bool startPressed;
};

void inputBegin();
void inputUpdate();
const InputState& inputGet();

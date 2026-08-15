#pragma once
#include <Arduino.h>
#include "config.h"
#include "level.h"
#include "input.h"

struct Player {
  float x, y;
  float vx, vy;
  bool onGround;
  bool facingRight;
  bool alive;
  uint8_t anim;
  int invulnFrames; // flash after hit
};

struct Enemy {
  float x, y;
  float vx;
  bool alive;
  bool flat;
  int flatTimer;
};

struct Coin {
  float x, y;
  bool alive;
  bool popping; // from q-block
  float popVy;
};

struct World {
  Player player;
  Enemy enemies[MAX_ENEMIES];
  uint8_t enemyCount;
  Coin coins[MAX_COINS];
  uint8_t coinCount;
  int cameraX;
  const LevelDef* level;
};

void worldLoad(World& w, const LevelDef& lvl);
void worldUpdate(World& w, const InputState& in, int& lives, int& coins, int& score,
                 bool& died, bool& cleared, bool& coinFromBlock);
void worldRender(class Adafruit_SSD1306& d, const World& w);

#pragma once
#include <Arduino.h>
#include "config.h"

enum Tile : uint8_t {
  T_EMPTY = 0,
  T_GROUND = 1,
  T_BRICK = 2,
  T_QBLOCK = 3,
  T_USED = 4,
  T_PIPE = 5,
  T_FLAG = 6
};

struct EnemySpawn {
  int16_t x;
  int16_t y;
};

struct CoinSpawn {
  int16_t x;
  int16_t y;
};

struct LevelDef {
  uint8_t index;
  uint8_t w;          // tiles wide
  uint8_t h;          // tiles high (usually 8)
  const char* map;    // row-major, length w*h
  int16_t spawnX;
  int16_t spawnY;
  const EnemySpawn* enemies;
  uint8_t enemyCount;
  const CoinSpawn* coins;
  uint8_t coinCount;
};

const LevelDef& levelGet(uint8_t index);
uint8_t levelCount();

Tile levelTileAt(const LevelDef& lvl, int tx, int ty);
bool levelSolid(Tile t);
bool levelIsGoal(Tile t);

// Mutable q-block state: packed bit per cell for current level
void levelResetRuntime(const LevelDef& lvl);
Tile levelTileRuntime(const LevelDef& lvl, int tx, int ty);
void levelBumpQBlock(const LevelDef& lvl, int tx, int ty);

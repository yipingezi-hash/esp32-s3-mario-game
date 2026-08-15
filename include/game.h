#pragma once
#include <U8g2lib.h>
#include "entities.h"

enum class GameState : uint8_t {
  Title,
  Play,
  Pause,
  Dead,
  Clear,
  GameOver,
  AllClear
};

class Game {
 public:
  void begin(U8G2& display);
  void update();
  void render();

 private:
  void startGame();
  void loadLevel(uint8_t idx);
  void onPlayerDied();

  U8G2* _d = nullptr;
  GameState _state = GameState::Title;
  World _world{};
  uint8_t _levelIndex = 0;
  int _lives = START_LIVES;
  int _coins = 0;
  int _score = 0;
  int _stateTimer = 0;
};

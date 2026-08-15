#pragma once
#include <Adafruit_SSD1306.h>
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
  void begin(Adafruit_SSD1306& display);
  void update();
  void render();

 private:
  void startGame();
  void loadLevel(uint8_t idx);
  void onPlayerDied();

  Adafruit_SSD1306* _d = nullptr;
  GameState _state = GameState::Title;
  World _world{};
  uint8_t _levelIndex = 0;
  int _lives = START_LIVES;
  int _coins = 0;
  int _score = 0;
  int _stateTimer = 0;
};

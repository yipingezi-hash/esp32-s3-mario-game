#include "game.h"
#include "input.h"
#include "display_ui.h"
#include "level.h"
#include <stdio.h>

void Game::begin(U8G2& display) {
  _d = &display;
  _state = GameState::Title;
  _lives = START_LIVES;
  _coins = 0;
  _score = 0;
  _levelIndex = 0;
  _stateTimer = 0;
}

void Game::startGame() {
  _lives = START_LIVES;
  _coins = 0;
  _score = 0;
  _levelIndex = 0;
  loadLevel(0);
  _state = GameState::Play;
}

void Game::loadLevel(uint8_t idx) {
  _levelIndex = idx;
  worldLoad(_world, levelGet(idx));
}

void Game::onPlayerDied() {
  _lives--;
  _state = GameState::Dead;
  _stateTimer = TARGET_FPS; // ~1s
  _world.player.alive = false;
}

void Game::update() {
  const InputState& in = inputGet();

  switch (_state) {
    case GameState::Title:
      if (in.startPressed || in.jumpPressed) {
        startGame();
      }
      break;

    case GameState::Play: {
      if (in.pausePressed) {
        _state = GameState::Pause;
        break;
      }
      if (in.restartPressed) {
        loadLevel(_levelIndex);
        break;
      }

      bool died = false;
      bool cleared = false;
      bool coinBlock = false;
      worldUpdate(_world, in, _lives, _coins, _score, died, cleared, coinBlock);
      (void)coinBlock;

      if (died) {
        onPlayerDied();
      } else if (cleared) {
        _state = GameState::Clear;
        _stateTimer = TARGET_FPS * 2;
      }
      break;
    }

    case GameState::Pause:
      if (in.pausePressed || in.startPressed) {
        _state = GameState::Play;
      }
      if (in.restartPressed) {
        loadLevel(_levelIndex);
        _state = GameState::Play;
      }
      break;

    case GameState::Dead:
      if (--_stateTimer <= 0) {
        if (_lives <= 0) {
          _state = GameState::GameOver;
          _stateTimer = TARGET_FPS * 3;
        } else {
          loadLevel(_levelIndex);
          _world.player.invulnFrames = TARGET_FPS;
          _state = GameState::Play;
        }
      }
      break;

    case GameState::Clear:
      if (--_stateTimer <= 0 || in.startPressed || in.jumpPressed) {
        if (_levelIndex + 1 >= levelCount()) {
          _state = GameState::AllClear;
          _stateTimer = TARGET_FPS * 4;
        } else {
          loadLevel(_levelIndex + 1);
          _state = GameState::Play;
        }
      }
      break;

    case GameState::GameOver:
    case GameState::AllClear:
      if (--_stateTimer <= 0 || in.startPressed || in.jumpPressed) {
        _state = GameState::Title;
      }
      break;
  }
}

void Game::render() {
  U8G2& d = *_d;
  d.clearBuffer();
  d.setDrawColor(1);

  char scoreBuf[24];

  switch (_state) {
    case GameState::Title:
      drawCenteredText(d, 8, "PIXEL MARIO", 2);
      drawCenteredText(d, 28, "ESP32-S3 OLED", 1);
      drawCenteredText(d, 42, "S/Enter: Start", 1);
      drawCenteredText(d, 52, "A D W/Space", 1);
      break;

    case GameState::Play:
    case GameState::Pause:
    case GameState::Dead:
      worldRender(d, _world);
      drawHud(d, _lives, _coins, _score, _levelIndex + 1);
      if (_state == GameState::Pause) {
        drawPanel(d, 28, 24, 72, 16);
        drawCenteredText(d, 28, "PAUSE", 1);
      }
      if (_state == GameState::Dead) {
        drawCenteredText(d, 28, "OUCH!", 1);
      }
      break;

    case GameState::Clear:
      worldRender(d, _world);
      drawHud(d, _lives, _coins, _score, _levelIndex + 1);
      drawPanel(d, 20, 20, 88, 24);
      drawCenteredText(d, 24, "STAGE CLEAR", 1);
      drawCenteredText(d, 34, "NICE!", 1);
      break;

    case GameState::GameOver:
      drawCenteredText(d, 16, "GAME OVER", 2);
      snprintf(scoreBuf, sizeof(scoreBuf), "SCORE %05d", _score % 100000);
      drawCenteredText(d, 36, scoreBuf, 1);
      drawCenteredText(d, 52, "S: TITLE", 1);
      break;

    case GameState::AllClear:
      drawCenteredText(d, 12, "ALL CLEAR!", 2);
      snprintf(scoreBuf, sizeof(scoreBuf), "SCORE %05d", _score % 100000);
      drawCenteredText(d, 32, scoreBuf, 1);
      drawCenteredText(d, 48, "S: TITLE", 1);
      break;
  }

  d.sendBuffer();
}

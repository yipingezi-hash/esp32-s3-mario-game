#pragma once

// Pins & display — SH1106 128x64 via U8g2 (SDA=8, SCL=9)
static const int PIN_SDA = 8;
static const int PIN_SCL = 9;
static const uint8_t OLED_I2C_ADDR = 0x3C;
static const int SCREEN_W = 128;
static const int SCREEN_H = 64;

static const int TILE = 8;
static const int HUD_H = 8;
static const int PLAY_TOP = HUD_H;

static const int TARGET_FPS = 25;
static const int FRAME_MS = 1000 / TARGET_FPS;

// Physics (tuned for ~25 FPS)
static const float PLAYER_SPEED = 1.45f;
static const float GRAVITY = 0.28f;
static const float JUMP_VEL = -3.55f;
static const float MAX_FALL = 3.5f;

static const int PLAYER_W = 8;
static const int PLAYER_H = 12;
static const int ENEMY_W = 8;
static const int ENEMY_H = 8;
static const int COIN_W = 6;
static const int COIN_H = 8;

static const int START_LIVES = 3;
static const int SCORE_COIN = 100;
static const int SCORE_STOMP = 200;
static const int SCORE_CLEAR = 1000;

// Serial key hold timeout (ms) — no reliable key-up over Serial
static const uint32_t KEY_HOLD_MS = 120;

static const int MAX_ENEMIES = 12;
static const int MAX_COINS = 24;
static const int MAX_LEVELS = 3;

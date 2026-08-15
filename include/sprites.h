#pragma once
#include <Arduino.h>

// 1-bit bitmaps, MSB left. Width must be multiple of 8 for drawBitmap.

// Mario 8x12 — stand
static const uint8_t PROGMEM SPR_MARIO_STAND[] = {
  0b00111100,
  0b01111110,
  0b01011010,
  0b01111110,
  0b00111100,
  0b00011000,
  0b01111110,
  0b11011011,
  0b11011011,
  0b00111100,
  0b00100100,
  0b01100110
};

// Mario 8x12 — run frame A
static const uint8_t PROGMEM SPR_MARIO_RUN0[] = {
  0b00111100,
  0b01111110,
  0b01011010,
  0b01111110,
  0b00111100,
  0b00011000,
  0b01111110,
  0b11011011,
  0b01111010,
  0b00111100,
  0b00100100,
  0b01100000
};

// Mario 8x12 — run frame B
static const uint8_t PROGMEM SPR_MARIO_RUN1[] = {
  0b00111100,
  0b01111110,
  0b01011010,
  0b01111110,
  0b00111100,
  0b00011000,
  0b01111110,
  0b11011011,
  0b01011110,
  0b00111100,
  0b00100100,
  0b00000110
};

// Mario 8x12 — jump
static const uint8_t PROGMEM SPR_MARIO_JUMP[] = {
  0b00111100,
  0b01111110,
  0b01011010,
  0b01111110,
  0b00111100,
  0b10011001,
  0b01111110,
  0b11011011,
  0b00111100,
  0b01100110,
  0b11000011,
  0b00000000
};

// Goomba 8x8
static const uint8_t PROGMEM SPR_GOOMBA[] = {
  0b00111100,
  0b01111110,
  0b11011011,
  0b11111111,
  0b01111110,
  0b00100100,
  0b01100110,
  0b00000000
};

// Goomba squashed 8x8
static const uint8_t PROGMEM SPR_GOOMBA_FLAT[] = {
  0b00000000,
  0b00000000,
  0b00000000,
  0b01111110,
  0b11111111,
  0b01111110,
  0b00000000,
  0b00000000
};

// Coin 8x8 (drawn with 6px visual width in mind)
static const uint8_t PROGMEM SPR_COIN[] = {
  0b00111100,
  0b01100110,
  0b11011011,
  0b11011011,
  0b11011011,
  0b01100110,
  0b00111100,
  0b00000000
};

// Solid brick 8x8
static const uint8_t PROGMEM SPR_BRICK[] = {
  0b11111111,
  0b10000001,
  0b10111101,
  0b10111101,
  0b10000001,
  0b10111101,
  0b10111101,
  0b11111111
};

// Ground block 8x8
static const uint8_t PROGMEM SPR_GROUND[] = {
  0b11111111,
  0b11101101,
  0b11010111,
  0b11111111,
  0b10111011,
  0b11101101,
  0b11011110,
  0b11111111
};

// Question block 8x8
static const uint8_t PROGMEM SPR_QBLOCK[] = {
  0b01111110,
  0b10000001,
  0b10011001,
  0b10000101,
  0b10001001,
  0b10000001,
  0b10011001,
  0b01111110
};

// Used block 8x8
static const uint8_t PROGMEM SPR_USED[] = {
  0b01111110,
  0b10000001,
  0b10000001,
  0b10000001,
  0b10000001,
  0b10000001,
  0b10000001,
  0b01111110
};

// Pipe top 8x8
static const uint8_t PROGMEM SPR_PIPE[] = {
  0b11111111,
  0b10000001,
  0b10000001,
  0b11111111,
  0b01111110,
  0b01000010,
  0b01000010,
  0b01000010
};

// Flag 8x8
static const uint8_t PROGMEM SPR_FLAG[] = {
  0b10000000,
  0b11110000,
  0b11111100,
  0b11110000,
  0b10000000,
  0b10000000,
  0b10000000,
  0b11000000
};

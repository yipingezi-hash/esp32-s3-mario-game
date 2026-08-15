#include "display_ui.h"
#include <string.h>
#include <stdio.h>

bool displayBegin(U8G2& d) {
  d.setI2CAddress(OLED_I2C_ADDR << 1); // U8g2 expects 8-bit address
  if (!d.begin()) {
    return false;
  }
  d.setBusClock(800000);
  d.setContrast(255);
  d.setFont(u8g2_font_5x7_tf);
  d.setFontPosTop();
  d.clearBuffer();
  d.sendBuffer();
  return true;
}

void drawSprite(U8G2& d, int x, int y, int w, int h, const uint8_t* bmp) {
  // U8g2 drawBitmap: cnt = width in bytes, MSB-left (same as our sprites)
  d.drawBitmap(x, y, (u8g2_uint_t)(w / 8), (u8g2_uint_t)h, bmp);
}

void drawPanel(U8G2& d, int x, int y, int w, int h) {
  d.setDrawColor(0);
  d.drawBox(x, y, w, h);
  d.setDrawColor(1);
  d.drawFrame(x, y, w, h);
}

void drawHud(U8G2& d, int lives, int coins, int score, int level) {
  char buf[32];
  snprintf(buf, sizeof(buf), "M%d C%d %05d L%d", lives, coins, score % 100000, level);
  d.setDrawColor(0);
  d.drawBox(0, 0, SCREEN_W, HUD_H);
  d.setDrawColor(1);
  d.setFont(u8g2_font_5x7_tf);
  d.setFontPosTop();
  d.drawStr(0, 0, buf);
  d.drawHLine(0, HUD_H - 1, SCREEN_W);
}

void drawCenteredText(U8G2& d, int y, const char* text, int size) {
  d.setDrawColor(1);
  if (size >= 2) {
    d.setFont(u8g2_font_7x13_tf);
  } else {
    d.setFont(u8g2_font_5x7_tf);
  }
  d.setFontPosTop();
  const int tw = d.getStrWidth(text);
  int x = (SCREEN_W - tw) / 2;
  if (x < 0) x = 0;
  d.drawStr(x, y, text);
}

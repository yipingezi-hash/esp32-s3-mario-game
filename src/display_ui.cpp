#include "display_ui.h"
#include <Wire.h>
#include <string.h>

bool displayBegin(Adafruit_SSD1306& d) {
  Wire.begin(PIN_SDA, PIN_SCL);
  if (!d.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    return false;
  }
  d.clearDisplay();
  d.setTextColor(SSD1306_WHITE);
  d.setTextSize(1);
  d.display();
  return true;
}

void drawHud(Adafruit_SSD1306& d, int lives, int coins, int score, int level) {
  d.fillRect(0, 0, SCREEN_W, HUD_H, SSD1306_BLACK);
  d.setTextSize(1);
  d.setCursor(0, 0);
  d.printf("M%d C%d %05d L%d", lives, coins, score % 100000, level);
  d.drawFastHLine(0, HUD_H - 1, SCREEN_W, SSD1306_WHITE);
}

void drawCenteredText(Adafruit_SSD1306& d, int y, const char* text, int size) {
  d.setTextSize(size);
  const int16_t tw = strlen(text) * 6 * size;
  const int16_t x = (SCREEN_W - tw) / 2;
  d.setCursor(x < 0 ? 0 : x, y);
  d.print(text);
}

#pragma once
#include <Adafruit_SSD1306.h>
#include "config.h"

bool displayBegin(Adafruit_SSD1306& d);
void drawHud(Adafruit_SSD1306& d, int lives, int coins, int score, int level);
void drawCenteredText(Adafruit_SSD1306& d, int y, const char* text, int size = 1);

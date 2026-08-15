#pragma once
#include <U8g2lib.h>
#include "config.h"

bool displayBegin(U8G2& d);
void drawHud(U8G2& d, int lives, int coins, int score, int level);
void drawCenteredText(U8G2& d, int y, const char* text, int size = 1);
void drawSprite(U8G2& d, int x, int y, int w, int h, const uint8_t* bmp);
void drawPanel(U8G2& d, int x, int y, int w, int h);

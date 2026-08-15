#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"
#include "input.h"
#include "display_ui.h"
#include "game.h"

static Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
static Game game;
static uint32_t nextFrameMs = 0;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("PIXEL MARIO — Serial keys: A/D move, W/Space jump, S start, P pause, R restart"));

  if (!displayBegin(display)) {
    Serial.println(F("SSD1306 init failed. Check wiring SDA=8 SCL=9 and address 0x3C."));
    while (true) {
      delay(1000);
    }
  }

  inputBegin();
  game.begin(display);
  nextFrameMs = millis();
}

void loop() {
  const uint32_t now = millis();
  if ((int32_t)(now - nextFrameMs) < 0) {
    delay(1);
    return;
  }
  nextFrameMs = now + FRAME_MS;

  inputUpdate();
  game.update();
  game.render();
}

#include <Arduino.h>
#include <U8g2lib.h>

#include "config.h"
#include "input.h"
#include "display_ui.h"
#include "mario_game.h"
#include "dance_game.h"

enum AppState : uint8_t {
  STATE_MENU = 0,
  STATE_MARIO,
  STATE_DANCE
};

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(
    U8G2_R0, /* reset=*/U8X8_PIN_NONE, /* clock=*/PIN_SCL, /* data=*/PIN_SDA);

static AppState g_state = STATE_MENU;
static uint32_t g_menuNextMs = 0;
static bool g_menuDirty = true;

static void renderMenu() {
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  drawCenteredText(u8g2, 6, "SELECT GAME", 2);
  drawCenteredText(u8g2, 28, "1. Mario", 1);
  drawCenteredText(u8g2, 40, "2. Dance", 1);
  drawCenteredText(u8g2, 54, "0/Q exit game", 1);
  u8g2.sendBuffer();
  g_menuDirty = false;
}

static void enterMenu() {
  g_state = STATE_MENU;
  g_menuDirty = true;
  u8g2.setBusClock(400000);
  Serial.println(F("[MENU] 1=Mario  2=Dance"));
}

static void enterMario() {
  g_state = STATE_MARIO;
  marioGameBegin(u8g2);
  Serial.println(F("[MARIO] A/D move W/Space jump | 0/Q menu"));
}

static void enterDance() {
  g_state = STATE_DANCE;
  danceGameBegin(u8g2);
  Serial.println(F("[DANCE] Space=beat | 0/Q menu"));
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("ESP32-S3 Dual Game — SH1106/U8g2"));
  Serial.println(F("Menu: 1=Mario  2=Dance"));

  if (!displayBegin(u8g2)) {
    Serial.println(F("SH1106 init failed. Check SDA=8 SCL=9 addr=0x3C"));
    while (true) delay(1000);
  }
  Serial.println(F("Display OK"));

  inputBegin();
  enterMenu();
  g_menuNextMs = millis();
}

void loop() {
  inputUpdate();
  const InputState& in = inputGet();

  switch (g_state) {
    case STATE_MENU: {
      if (in.menu1Pressed) {
        enterMario();
        break;
      }
      if (in.menu2Pressed) {
        enterDance();
        break;
      }
      const uint32_t now = millis();
      if (g_menuDirty || (int32_t)(now - g_menuNextMs) >= 0) {
        g_menuNextMs = now + 200;
        renderMenu();
      }
      break;
    }

    case STATE_MARIO:
      marioGameTick();
      if (marioGameWantsExit()) {
        enterMenu();
      }
      break;

    case STATE_DANCE:
      danceGameTick();
      if (danceGameWantsExit()) {
        enterMenu();
      }
      break;
  }
}

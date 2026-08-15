#include "dance_game.h"
#include "input.h"
#include "display_ui.h"
#include "config.h"
#include "frames_data3.h"

#include <stdio.h>

// frames_data3.h: FRAME_DELAY=16 (source). OLED I2C full-frame needs ~53ms (see design doc).
static const uint32_t DANCE_FRAME_MS = 53;
static const int BEAT_EVERY_FRAMES = 20;
static const int PERFECT_FRAMES = 1;
static const int GREAT_FRAMES = 2;
static const int DANCE_START_LIVES = 5;
static const int SCORE_PERFECT = 100;
static const int SCORE_GREAT = 50;
static const uint32_t JUDGE_SHOW_MS = 450;

enum class DancePhase : uint8_t { Playing, Finished, GameOver };

static U8G2* g_d = nullptr;
static DancePhase g_phase = DancePhase::Playing;
static uint16_t g_frame = 0;
static uint32_t g_lastFrameMs = 0;
static int g_score = 0;
static int g_lives = DANCE_START_LIVES;
static bool g_hitThisBeat = false;
static bool g_wantsExit = false;
static bool g_needRedraw = true;

static const char* g_judgeText = nullptr;
static uint32_t g_judgeUntil = 0;

static int framesToNextBeat(uint16_t frame) {
  const int mod = (int)(frame % BEAT_EVERY_FRAMES);
  if (mod == 0) return 0;
  return BEAT_EVERY_FRAMES - mod;
}

static int distToNearestBeat(uint16_t frame) {
  const int mod = (int)(frame % BEAT_EVERY_FRAMES);
  const int forward = (mod == 0) ? 0 : (BEAT_EVERY_FRAMES - mod);
  const int back = mod;
  return forward < back ? forward : back;
}

static void setJudge(const char* text) {
  g_judgeText = text;
  g_judgeUntil = millis() + JUDGE_SHOW_MS;
}

static void applyMiss() {
  g_lives--;
  setJudge("MISS");
  if (g_lives <= 0) {
    g_phase = DancePhase::GameOver;
  }
}

static void onBeatReached() {
  // Previous beat window closed without a hit
  if (!g_hitThisBeat && g_frame > 0) {
    applyMiss();
  }
  g_hitThisBeat = false;
}

static void tryHit() {
  if (g_phase != DancePhase::Playing) return;

  const int dist = distToNearestBeat(g_frame);
  if (dist <= PERFECT_FRAMES) {
    if (!g_hitThisBeat) {
      g_score += SCORE_PERFECT;
      g_hitThisBeat = true;
      setJudge("PERFECT");
    }
  } else if (dist <= GREAT_FRAMES) {
    if (!g_hitThisBeat) {
      g_score += SCORE_GREAT;
      g_hitThisBeat = true;
      setJudge("GREAT");
    }
  } else {
    // Too early / off-beat: punish and consume this beat (avoid double Miss)
    applyMiss();
    g_hitThisBeat = true;
  }
  g_needRedraw = true;
}

static void drawOverlay() {
  U8G2& d = *g_d;
  char buf[24];

  d.setDrawColor(0);
  d.drawBox(0, 0, 56, 8);
  d.drawBox(88, 0, 40, 8);
  d.setDrawColor(1);
  d.setFont(u8g2_font_5x7_tf);
  d.setFontPosTop();
  snprintf(buf, sizeof(buf), "SC:%05d", g_score % 100000);
  d.drawStr(0, 0, buf);
  snprintf(buf, sizeof(buf), "HP:%d", g_lives < 0 ? 0 : g_lives);
  d.drawStr(96, 0, buf);

  // Bottom beat bar + crosshair
  const int barY = 58;
  const int barX = 8;
  const int barW = 112;
  d.setDrawColor(0);
  d.drawBox(0, barY - 2, SCREEN_W, 10);
  d.setDrawColor(1);
  d.drawHLine(barX, barY + 3, barW);
  d.drawVLine(barX + barW / 2, barY, 7); // center = beat target

  // Marker: 0 at center when on beat; moves from right toward center as beat approaches
  int toBeat = framesToNextBeat(g_frame);
  // Map: toBeat==0 -> center; toBeat==BEAT_EVERY-1 -> near right edge of approach
  int markerX = barX + barW / 2;
  if (toBeat > 0) {
    markerX = barX + barW / 2 + (toBeat * (barW / 2)) / BEAT_EVERY_FRAMES;
  }
  d.drawBox(markerX - 2, barY, 5, 7);

  if (g_judgeText && (int32_t)(millis() - g_judgeUntil) < 0) {
    drawCenteredText(d, 24, g_judgeText, 2);
  } else {
    g_judgeText = nullptr;
  }
}

static void drawPlayingFrame() {
  U8G2& d = *g_d;
  d.clearBuffer();
  d.setDrawColor(1);
  // frames[] is PROGMEM; U8g2 reads via pgm on ESP32
  d.drawBitmap(0, 0, 16, 64, frames[g_frame]);
  drawOverlay();
  d.sendBuffer();
  g_needRedraw = false;
}

static void drawEndScreen(const char* title) {
  U8G2& d = *g_d;
  d.clearBuffer();
  d.setDrawColor(1);
  drawCenteredText(d, 10, title, 2);
  char buf[24];
  snprintf(buf, sizeof(buf), "SCORE %05d", g_score % 100000);
  drawCenteredText(d, 32, buf, 1);
  drawCenteredText(d, 46, "S:Retry 0:Menu", 1);
  d.sendBuffer();
}

void danceGameBegin(U8G2& display) {
  g_d = &display;
  g_d->setBusClock(800000);
  g_phase = DancePhase::Playing;
  g_frame = 0;
  g_lastFrameMs = millis();
  g_score = 0;
  g_lives = DANCE_START_LIVES;
  g_hitThisBeat = true; // don't miss at frame 0 beat
  g_wantsExit = false;
  g_judgeText = nullptr;
  g_needRedraw = true;
  drawPlayingFrame();
}

void danceGameTick() {
  if (!g_d) return;

  const InputState& in = inputGet();
  if (in.backPressed) {
    g_wantsExit = true;
    return;
  }

  if (g_phase == DancePhase::Finished || g_phase == DancePhase::GameOver) {
    if (in.startPressed || in.jumpPressed || in.spacePressed) {
      danceGameBegin(*g_d);
    }
    return;
  }

  if (in.spacePressed) {
    tryHit();
  }

  const uint32_t now = millis();
  // Non-blocking frame advance (may catch up one frame per tick)
  if ((now - g_lastFrameMs) >= DANCE_FRAME_MS) {
    g_lastFrameMs += DANCE_FRAME_MS;
    // Avoid spiral of death if stalled
    if ((now - g_lastFrameMs) > DANCE_FRAME_MS * 3) {
      g_lastFrameMs = now;
    }

    g_frame++;
    if (g_frame >= NUM_FRAMES) {
      g_phase = DancePhase::Finished;
      drawEndScreen("CLEAR!");
      return;
    }

    if ((g_frame % BEAT_EVERY_FRAMES) == 0) {
      onBeatReached();
      if (g_phase != DancePhase::Playing) {
        drawEndScreen("DANCE OVER");
        return;
      }
    }

    g_needRedraw = true;
  }

  if (g_needRedraw || (g_judgeText && (int32_t)(millis() - g_judgeUntil) >= 0)) {
    if (g_judgeText && (int32_t)(millis() - g_judgeUntil) >= 0) {
      g_judgeText = nullptr;
      g_needRedraw = true;
    }
    if (g_phase == DancePhase::Playing && g_needRedraw) {
      drawPlayingFrame();
    }
  }
}

bool danceGameWantsExit() { return g_wantsExit; }

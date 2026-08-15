#include "entities.h"
#include "sprites.h"
#include "display_ui.h"
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <string.h>

static bool aabb(float ax, float ay, float aw, float ah,
                 float bx, float by, float bw, float bh) {
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static Tile solidAt(const LevelDef& lvl, float px, float py) {
  const int tx = (int)floorf(px / TILE);
  const int ty = (int)floorf(py / TILE);
  return levelTileRuntime(lvl, tx, ty);
}

static bool rectHitsSolid(const LevelDef& lvl, float x, float y, float w, float h) {
  const int x0 = (int)floorf(x / TILE);
  const int y0 = (int)floorf(y / TILE);
  const int x1 = (int)floorf((x + w - 0.01f) / TILE);
  const int y1 = (int)floorf((y + h - 0.01f) / TILE);
  for (int ty = y0; ty <= y1; ++ty) {
    for (int tx = x0; tx <= x1; ++tx) {
      if (levelSolid(levelTileRuntime(lvl, tx, ty))) return true;
    }
  }
  return false;
}

static void spawnPopCoin(World& w, float x, float y) {
  if (w.coinCount >= MAX_COINS) return;
  Coin& c = w.coins[w.coinCount++];
  c.x = x;
  c.y = y;
  c.alive = true;
  c.popping = true;
  c.popVy = -2.2f;
}

void worldLoad(World& w, const LevelDef& lvl) {
  memset(&w, 0, sizeof(w));
  w.level = &lvl;
  levelResetRuntime(lvl);

  w.player.x = (float)lvl.spawnX;
  w.player.y = (float)lvl.spawnY;
  w.player.vx = 0;
  w.player.vy = 0;
  w.player.onGround = false;
  w.player.facingRight = true;
  w.player.alive = true;
  w.player.anim = 0;
  w.player.invulnFrames = 0;

  w.enemyCount = lvl.enemyCount;
  if (w.enemyCount > MAX_ENEMIES) w.enemyCount = MAX_ENEMIES;
  for (uint8_t i = 0; i < w.enemyCount; ++i) {
    w.enemies[i].x = (float)lvl.enemies[i].x;
    w.enemies[i].y = (float)lvl.enemies[i].y;
    w.enemies[i].vx = -0.55f;
    w.enemies[i].alive = true;
    w.enemies[i].flat = false;
    w.enemies[i].flatTimer = 0;
  }

  w.coinCount = lvl.coinCount;
  if (w.coinCount > MAX_COINS) w.coinCount = MAX_COINS;
  for (uint8_t i = 0; i < w.coinCount; ++i) {
    w.coins[i].x = (float)lvl.coins[i].x;
    w.coins[i].y = (float)lvl.coins[i].y;
    w.coins[i].alive = true;
    w.coins[i].popping = false;
    w.coins[i].popVy = 0;
  }

  w.cameraX = 0;
}

static void updatePlayer(World& w, const InputState& in, bool& bumpCoin) {
  Player& p = w.player;
  const LevelDef& lvl = *w.level;
  bumpCoin = false;

  if (!p.alive) return;

  if (p.invulnFrames > 0) p.invulnFrames--;

  p.vx = 0;
  if (in.left) {
    p.vx = -PLAYER_SPEED;
    p.facingRight = false;
  }
  if (in.right) {
    p.vx = PLAYER_SPEED;
    p.facingRight = true;
  }
  if (in.jumpPressed && p.onGround) {
    p.vy = JUMP_VEL;
    p.onGround = false;
  }

  // Horizontal
  p.x += p.vx;
  if (rectHitsSolid(lvl, p.x, p.y, PLAYER_W, PLAYER_H)) {
    if (p.vx > 0) {
      p.x = floorf((p.x + PLAYER_W) / TILE) * TILE - PLAYER_W;
    } else if (p.vx < 0) {
      p.x = ceilf(p.x / TILE) * TILE;
    }
    p.vx = 0;
  }
  if (p.x < 0) p.x = 0;

  // Vertical
  p.vy += GRAVITY;
  if (p.vy > MAX_FALL) p.vy = MAX_FALL;
  p.y += p.vy;
  p.onGround = false;

  if (rectHitsSolid(lvl, p.x, p.y, PLAYER_W, PLAYER_H)) {
    if (p.vy > 0) {
      p.y = floorf((p.y + PLAYER_H) / TILE) * TILE - PLAYER_H;
      p.vy = 0;
      p.onGround = true;
    } else if (p.vy < 0) {
      // Hit ceiling — check q-blocks along head
      const int ty = (int)floorf(p.y / TILE);
      const int tx0 = (int)floorf(p.x / TILE);
      const int tx1 = (int)floorf((p.x + PLAYER_W - 0.01f) / TILE);
      for (int tx = tx0; tx <= tx1; ++tx) {
        Tile t = levelTileRuntime(lvl, tx, ty);
        if (t == T_QBLOCK) {
          levelBumpQBlock(lvl, tx, ty);
          spawnPopCoin(w, tx * TILE + 1, (ty - 1) * TILE);
          bumpCoin = true;
        }
      }
      p.y = ceilf(p.y / TILE) * TILE;
      p.vy = 0;
    }
  }

  p.anim++;
}

static void updateEnemies(World& w) {
  const LevelDef& lvl = *w.level;
  for (uint8_t i = 0; i < w.enemyCount; ++i) {
    Enemy& e = w.enemies[i];
    if (!e.alive) continue;
    if (e.flat) {
      if (--e.flatTimer <= 0) e.alive = false;
      continue;
    }

    e.x += e.vx;

    // Wall ahead
    float probeX = e.vx > 0 ? e.x + ENEMY_W : e.x - 0.1f;
    float footY = e.y + ENEMY_H - 1;
    if (levelSolid(solidAt(lvl, probeX, e.y + 2)) ||
        !levelSolid(solidAt(lvl, probeX, footY + 2))) {
      e.vx = -e.vx;
      e.x += e.vx;
    }

    // Gravity snap onto ground (simple)
    if (!levelSolid(solidAt(lvl, e.x + ENEMY_W / 2, e.y + ENEMY_H))) {
      e.y += 0.8f;
    }
  }
}

static void updateCoins(World& w, int& coins, int& score) {
  for (uint8_t i = 0; i < w.coinCount; ++i) {
    Coin& c = w.coins[i];
    if (!c.alive) continue;
    if (c.popping) {
      c.y += c.popVy;
      c.popVy += 0.15f;
      if (c.popVy > 0.5f) {
        c.popping = false;
      }
    }
  }

  Player& p = w.player;
  for (uint8_t i = 0; i < w.coinCount; ++i) {
    Coin& c = w.coins[i];
    if (!c.alive || c.popping) continue;
    if (aabb(p.x, p.y, PLAYER_W, PLAYER_H, c.x, c.y, COIN_W, COIN_H)) {
      c.alive = false;
      coins++;
      score += SCORE_COIN;
    }
  }
}

static void collideEnemies(World& w, int& score, bool& died) {
  Player& p = w.player;
  if (!p.alive) return;

  for (uint8_t i = 0; i < w.enemyCount; ++i) {
    Enemy& e = w.enemies[i];
    if (!e.alive || e.flat) continue;
    if (!aabb(p.x, p.y, PLAYER_W, PLAYER_H, e.x, e.y, ENEMY_W, ENEMY_H)) continue;

    // Stomp if falling and feet near top
    const bool stomp = p.vy > 0 && (p.y + PLAYER_H) < (e.y + ENEMY_H * 0.55f);
    if (stomp) {
      e.flat = true;
      e.flatTimer = 12;
      p.vy = JUMP_VEL * 0.55f;
      score += SCORE_STOMP;
    } else if (p.invulnFrames <= 0) {
      died = true;
    }
  }
}

static bool checkGoal(World& w) {
  Player& p = w.player;
  const LevelDef& lvl = *w.level;
  const int tx0 = (int)floorf(p.x / TILE);
  const int ty0 = (int)floorf(p.y / TILE);
  const int tx1 = (int)floorf((p.x + PLAYER_W - 0.01f) / TILE);
  const int ty1 = (int)floorf((p.y + PLAYER_H - 0.01f) / TILE);
  for (int ty = ty0; ty <= ty1; ++ty) {
    for (int tx = tx0; tx <= tx1; ++tx) {
      if (levelIsGoal(levelTileAt(lvl, tx, ty))) return true;
    }
  }
  return false;
}

void worldUpdate(World& w, const InputState& in, int& lives, int& coins, int& score,
                 bool& died, bool& cleared, bool& coinFromBlock) {
  (void)lives;
  died = false;
  cleared = false;
  coinFromBlock = false;

  updatePlayer(w, in, coinFromBlock);
  if (coinFromBlock) {
    coins++;
    score += SCORE_COIN;
  }
  updateEnemies(w);
  updateCoins(w, coins, score);
  collideEnemies(w, score, died);

  if (w.player.y > SCREEN_H + 8) {
    died = true;
  }

  if (!died && checkGoal(w)) {
    cleared = true;
    score += SCORE_CLEAR;
  }

  // Camera follow
  const int levelPx = w.level->w * TILE;
  int target = (int)w.player.x - SCREEN_W / 2 + PLAYER_W / 2;
  if (target < 0) target = 0;
  if (target > levelPx - SCREEN_W) target = levelPx - SCREEN_W;
  if (target < 0) target = 0;
  w.cameraX = target;
}

static void drawTile(Adafruit_SSD1306& d, Tile t, int sx, int sy) {
  if (sy + TILE <= HUD_H) return;
  switch (t) {
    case T_GROUND:
      d.drawBitmap(sx, sy, SPR_GROUND, 8, 8, SSD1306_WHITE);
      break;
    case T_BRICK:
      d.drawBitmap(sx, sy, SPR_BRICK, 8, 8, SSD1306_WHITE);
      break;
    case T_QBLOCK:
      d.drawBitmap(sx, sy, SPR_QBLOCK, 8, 8, SSD1306_WHITE);
      break;
    case T_USED:
      d.drawBitmap(sx, sy, SPR_USED, 8, 8, SSD1306_WHITE);
      break;
    case T_PIPE:
      d.drawBitmap(sx, sy, SPR_PIPE, 8, 8, SSD1306_WHITE);
      break;
    case T_FLAG:
      d.drawBitmap(sx, sy, SPR_FLAG, 8, 8, SSD1306_WHITE);
      break;
    default:
      break;
  }
}

void worldRender(Adafruit_SSD1306& d, const World& w) {
  const LevelDef& lvl = *w.level;
  const int cam = w.cameraX;

  const int tx0 = cam / TILE;
  const int tx1 = (cam + SCREEN_W) / TILE;
  for (int ty = 0; ty < lvl.h; ++ty) {
    for (int tx = tx0; tx <= tx1; ++tx) {
      Tile t = levelTileRuntime(lvl, tx, ty);
      if (t == T_EMPTY) continue;
      const int sx = tx * TILE - cam;
      const int sy = ty * TILE;
      drawTile(d, t, sx, sy);
    }
  }

  for (uint8_t i = 0; i < w.coinCount; ++i) {
    const Coin& c = w.coins[i];
    if (!c.alive) continue;
    const int sx = (int)c.x - cam;
    const int sy = (int)c.y;
    if (sx > -8 && sx < SCREEN_W) {
      d.drawBitmap(sx, sy, SPR_COIN, 8, 8, SSD1306_WHITE);
    }
  }

  for (uint8_t i = 0; i < w.enemyCount; ++i) {
    const Enemy& e = w.enemies[i];
    if (!e.alive && !e.flat) continue;
    if (!e.alive) continue;
    const int sx = (int)e.x - cam;
    const int sy = (int)e.y;
    if (sx > -8 && sx < SCREEN_W) {
      d.drawBitmap(sx, sy, e.flat ? SPR_GOOMBA_FLAT : SPR_GOOMBA, 8, 8, SSD1306_WHITE);
    }
  }

  const Player& p = w.player;
  if (p.alive && (p.invulnFrames == 0 || (p.invulnFrames & 1))) {
    const uint8_t* spr = SPR_MARIO_STAND;
    if (!p.onGround) spr = SPR_MARIO_JUMP;
    else if (fabsf(p.vx) > 0.1f) spr = ((p.anim / 4) & 1) ? SPR_MARIO_RUN1 : SPR_MARIO_RUN0;
    const int sx = (int)p.x - cam;
    const int sy = (int)p.y;
    d.drawBitmap(sx, sy, spr, 8, 12, SSD1306_WHITE);
  }
}

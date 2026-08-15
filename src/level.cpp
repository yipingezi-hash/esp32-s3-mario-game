#include "level.h"
#include <string.h>

// Map chars:
// . empty  # ground  B brick  ? qblock  P pipe  F flag

static Tile charToTile(char c) {
  switch (c) {
    case '#': return T_GROUND;
    case 'B': return T_BRICK;
    case '?': return T_QBLOCK;
    case 'P': return T_PIPE;
    case 'F': return T_FLAG;
    default:  return T_EMPTY;
  }
}

// -------- Level 1: tutorial --------
// 40 x 8
static const char L1_MAP[] =
  "........................................"
  "........................................"
  "..............?........................."
  "........................................"
  "........B.B........P...................."
  "...................P...................."
  "####....####......####..........####..F."
  "####....####......####..........####..#.";

static const EnemySpawn L1_ENEMIES[] = {
  {120, 40},
  {200, 40}
};

static const CoinSpawn L1_COINS[] = {
  {72, 32},
  {80, 32},
  {160, 24},
  {248, 40}
};

// -------- Level 2: pipes --------
static const char L2_MAP[] =
  "................................................"
  "................................................"
  "...........?...........B.B......................"
  "................................................"
  "......P..............P.........P................"
  "......P.....####.....P.........P....B.B........."
  "####..P.....####.....P...####..P..........####F."
  "####..#.....####.....#...####..#..........#####.";

static const EnemySpawn L2_ENEMIES[] = {
  {96, 40},
  {168, 32},
  {240, 40},
  {300, 40}
};

static const CoinSpawn L2_COINS[] = {
  {56, 24},
  {112, 16},
  {200, 24},
  {280, 32},
  {320, 40}
};

// -------- Level 3: finale --------
static const char L3_MAP[] =
  "........................................................"
  ".................?......................................"
  ".........B.B...........B...?.....B.B...................."
  "........................................................"
  "....P.........P................P...........P............"
  "....P..####...P.....####.......P...####....P....####...."
  "####P..####...P.....####...P...P...####....P....####..F."
  "#####..####...#.....####...#...#...####....#....####..#.";

static const EnemySpawn L3_ENEMIES[] = {
  {80, 40},
  {144, 32},
  {216, 40},
  {280, 32},
  {340, 40},
  {400, 32}
};

static const CoinSpawn L3_COINS[] = {
  {48, 24},
  {128, 16},
  {192, 24},
  {256, 16},
  {320, 24},
  {384, 32},
  {420, 40}
};

static const LevelDef LEVELS[] = {
  {1, 40, 8, L1_MAP, 16, 36, L1_ENEMIES, 2, L1_COINS, 4},
  {2, 48, 8, L2_MAP, 16, 36, L2_ENEMIES, 4, L2_COINS, 5},
  {3, 56, 8, L3_MAP, 16, 36, L3_ENEMIES, 6, L3_COINS, 7}
};

// Runtime: q-blocks turned into used blocks. Max 56*8 = 448 bits -> 56 bytes
static uint8_t g_usedBits[64];
static uint8_t g_rtW = 0;
static uint8_t g_rtH = 0;

static inline int bitIndex(int tx, int ty) { return ty * g_rtW + tx; }

const LevelDef& levelGet(uint8_t index) {
  if (index >= MAX_LEVELS) index = MAX_LEVELS - 1;
  return LEVELS[index];
}

uint8_t levelCount() { return MAX_LEVELS; }

Tile levelTileAt(const LevelDef& lvl, int tx, int ty) {
  if (tx < 0 || ty < 0 || tx >= lvl.w || ty >= lvl.h) return T_EMPTY;
  return charToTile(lvl.map[ty * lvl.w + tx]);
}

bool levelSolid(Tile t) {
  return t == T_GROUND || t == T_BRICK || t == T_QBLOCK || t == T_USED || t == T_PIPE;
}

bool levelIsGoal(Tile t) { return t == T_FLAG; }

void levelResetRuntime(const LevelDef& lvl) {
  g_rtW = lvl.w;
  g_rtH = lvl.h;
  memset(g_usedBits, 0, sizeof(g_usedBits));
}

Tile levelTileRuntime(const LevelDef& lvl, int tx, int ty) {
  Tile t = levelTileAt(lvl, tx, ty);
  if (t == T_QBLOCK) {
    const int idx = bitIndex(tx, ty);
    if (idx >= 0 && (size_t)idx / 8 < sizeof(g_usedBits)) {
      if (g_usedBits[idx / 8] & (1u << (idx % 8))) return T_USED;
    }
  }
  return t;
}

void levelBumpQBlock(const LevelDef& lvl, int tx, int ty) {
  (void)lvl;
  if (tx < 0 || ty < 0 || tx >= g_rtW || ty >= g_rtH) return;
  const int idx = bitIndex(tx, ty);
  if (idx < 0 || (size_t)idx / 8 >= sizeof(g_usedBits)) return;
  g_usedBits[idx / 8] |= (1u << (idx % 8));
}

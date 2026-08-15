# ESP32-S3 双游戏系统 — 设计文档

> PlatformIO + ESP32-S3 + **SH1106** OLED（U8g2）  
> 串口键盘控制 · 主菜单 · 像素马里奥 · 炫舞节奏游戏

---

## 0. 文档变更摘要（相对初版）

| 项 | 旧 | 新 |
|----|----|----|
| 显示驱动 | Adafruit SSD1306 | **U8g2 + SH1106** |
| 应用结构 | 单游戏 | **主菜单双游戏状态机** |
| 新增 | — | Dance 节奏游戏 + `frames_data3.h` 动画 |

---

## 1. 硬件与引脚

| 项目 | 规格 |
|------|------|
| 主控 | ESP32-S3 |
| 屏幕 | 1.3 寸 OLED，芯片 **SH1106**，128×64 |
| 库 | `olikraus/U8g2` |
| SDA | GPIO **8** |
| SCL | GPIO **9** |
| I2C 地址 | `0x3C`（U8g2 内写 `0x3C<<1`） |
| 总线时钟 | 建议 **800 kHz**（Dance 全屏刷新需要） |
| 控制 | USB 串口 115200，PC 键盘字符 |

```
ESP32-S3          SH1106 OLED
---------         ------------
3V3 / 5V    -->   VCC
GND         -->   GND
GPIO8       -->   SDA
GPIO9       -->   SCL
```

---

## 2. 应用层状态机（双游戏）

```
          ┌─────────────────────┐
   boot → │   STATE_MENU        │
          │  1. Mario  2. Dance │
          └──────────┬──────────┘
               '1' / │ \ '2'
                     │
         ┌───────────┴───────────┐
         ▼                       ▼
   STATE_MARIO             STATE_DANCE
   (原马里奥逻辑)           (炫舞节奏)
         │                       │
         └──── '0' / 'q' ────────┘
                     │
                     ▼
               回到 STATE_MENU
```

| 状态 | 行为 |
|------|------|
| `STATE_MENU` | 显示 `1. Mario` / `2. Dance`；`'1'`/`'2'` 进入对应游戏 |
| `STATE_MARIO` | 调用 `marioGameTick()`；原跑跳闯关不变 |
| `STATE_DANCE` | 调用 `danceGameTick()`；动画+按空格打拍 |

`loop()` 每圈先 `inputUpdate()`（非阻塞），再按状态分发；**禁止**在动画里用阻塞 `while`/`delay` 卡死按键。

---

## 3. 目录结构

```
maliao/
├── platformio.ini
├── docs/PIXEL_MARIO_DESIGN.md   ← 本文档
├── include/
│   ├── config.h
│   ├── input.h
│   ├── display_ui.h
│   ├── sprites.h
│   ├── level.h
│   ├── entities.h
│   ├── game.h                   ← 马里奥内部状态机
│   ├── mario_game.h             ← 马里奥对外封装
│   ├── dance_game.h
│   └── frames_data3.h           ← 868 帧 PROGMEM 动画
└── src/
    ├── main.cpp                 ← 主菜单状态机
    ├── input.cpp
    ├── display_ui.cpp
    ├── level.cpp / entities.cpp / game.cpp
    ├── mario_game.cpp
    └── dance_game.cpp
```

---

## 4. 串口按键总表

### 主菜单

| 键 | 功能 |
|----|------|
| `1` | 进入马里奥 |
| `2` | 进入炫舞 |
| `0` / `q` | （游戏中）返回主菜单 |

### 马里奥（STATE_MARIO）

| 键 | 功能 |
|----|------|
| `A` / `D` | 左右 |
| `W` / `空格` / `J` | 跳跃 |
| `S` / `Enter` | 标题开始 |
| `P` | 暂停 |
| `R` | 重开当前关 |

### 炫舞（STATE_DANCE）

| 键 | 功能 |
|----|------|
| `空格` | 打拍（节拍窗口内判定） |
| `S` / `Enter` | 结束后重开 / 确认 |
| `0` / `q` | 回主菜单 |

---

## 5. 马里奥模块（封装）

- 内部仍用原有 `Game` 类（标题/游玩/暂停/过关等）。
- 对外 API：

```cpp
void marioGameBegin(U8G2& d);
void marioGameTick();      // 含自身 ~25FPS 节拍
bool marioGameWantsExit(); // 检测到 0/q
```

- `main.cpp` **不再**直接写马里奥 update/render，只调上述 API。

---

## 6. 炫舞节奏游戏（Dance）

### 6.1 动画数据

- 文件：`include/frames_data3.h`
- `NUM_FRAMES = 868`，每帧 128×64 = 1024 字节，存放于 `PROGMEM`
- 头文件内 `FRAME_DELAY 16` 表示导出源约 60FPS

### 6.2 帧延时选型（16ms vs 53ms）

| 方案 | 帧率 | 说明 |
|------|------|------|
| 16ms | ~62 FPS | 头文件标注；SH1106 全屏 I2C 刷新通常达不到，会积压/抖动 |
| **53ms** | **~19 FPS** | 测试工程实测可用；与总线带宽匹配，观感更稳 |

**结论：Dance 采用 `DANCE_FRAME_MS = 53`。**  
播放器必须是 **`millis()` 非阻塞状态机**，到点才推进帧并 `sendBuffer`，其余时间持续读串口。

### 6.3 节拍规则

| 参数 | 值 | 说明 |
|------|-----|------|
| 帧间隔 | 53 ms | 见上 |
| 节拍周期 | 每 **10** 帧 | ≈ 530 ms/拍 |
| Perfect 窗 | 节拍中心 ±1 帧（±53ms） | +100 分 |
| Great 窗 | 节拍中心 ±2 帧（±106ms） | +50 分 |
| Miss | 窗口结束未按，或明显过早乱按 | 生命 -1，提示 MISS |

生命初始 **5**；生命归零 → Dance Over → 显示分数，可 `S` 重开或 `0` 回菜单。  
动画播完（868 帧）→ Clear，同样可重开/回菜单。

### 6.4 UI 叠加（画在动画之上）

1. 左上角：`SC:xxxxx` 分数  
2. 右上角：`HP:n` 生命  
3. 底部节奏条：横条 + 移动准星，接近节拍点时居中/闪烁  
4. 判定文字：短暂显示 `PERFECT` / `GREAT` / `MISS`（约 400ms）

绘制顺序：`clearBuffer` → `drawBitmap(frames[i])` → HUD/准星/判定字 → `sendBuffer`。

### 6.5 非阻塞伪代码

```
lastFrameMs, frameIndex, beatArmed, hitThisBeat

tick():
  input 已在外层更新
  now = millis()
  if now - lastFrameMs >= 53:
      lastFrameMs += 53
      frameIndex++
      若到达节拍帧：结算上一拍是否 Miss；重置 hitThisBeat
  if spacePressed:
      按与下一/当前节拍的帧距判定 Perfect/Great/Miss
  若需要重绘（新帧或 UI 变化）：画背景帧 + UI + sendBuffer
```

---

## 7. 显示统一约定

- 全局唯一 `U8G2` 实例在 `main.cpp` 构造（SH1106 HW I2C，SCL=9，SDA=8）。
- 所有绘制经该对象；马里奥 HUD 仍走 `display_ui.*`。
- Dance 直接 `u8g2.drawBitmap(0,0,16,64, frames[i])`。

---

## 8. 马里奥玩法摘要（保持不变）

- 8×8 瓦片，三关，重力跳跃，踩怪/吃币/旗杆。
- 内部状态：Title → Play → Pause / Dead / Clear / GameOver / AllClear。
- 详见下文历史章节（瓦片、物理常数等仍有效）；驱动已改为 U8g2/SH1106。

### 物理速查

```
PLAYER_SPEED 1.45 | GRAVITY 0.28 | JUMP_VEL -3.55 | FPS≈25 | Lives=3
```

---

## 9. 验收清单

### 主菜单 / 架构
- [ ] 上电进入菜单，显示 `1. Mario` / `2. Dance`
- [ ] `1` / `2` 可进入对应游戏；游戏中 `0`/`q` 可回菜单
- [ ] 切换游戏不互相破坏状态（再次进入会重新 begin）

### 马里奥
- [ ] 原跑跳、三关、暂停/重开仍可用

### 炫舞
- [ ] 动画按约 53ms/帧流畅循环推进，串口按键能随时响应
- [ ] 节拍点按空格有 Perfect/Great；漏按/乱按有 Miss 与扣血
- [ ] 分数与生命实时显示；血尽或播完有结束界面

---

## 10. 配置速查

```text
SDA=8  SCL=9  SH1106 128x64  U8g2  addr=0x3C  I2C~800kHz
App: MENU | MARIO | DANCE
Dance: FRAME=53ms  BEAT=10 frames  HP=5  Space=hit
Mario: A/D/W Space  P/R/S   exit=0/q
Menu: 1=Mario 2=Dance
Flash: frames_data3.h ≈ 868*1024 B PROGMEM
```

本文档为双游戏系统实现依据；源码状态名、帧时、节拍与按键应与之对齐。

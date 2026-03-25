// #include <Adafruit_GFX.h>
// #include <MCUFRIEND_kbv.h>

// MCUFRIEND_kbv tft;

// // ─── Colors ──────────────────────────────────────────────────────────────────
// #define BLACK       0x0000
// #define WHITE       0xFFFF
// #define DEEP_BLUE   0x0818
// #define STAR_WHITE  0xF7BE
// #define GOLD        0xFEA0
// #define CYAN        0x07FF
// #define RED         0xF800
// #define ORANGE      0xFC00
// #define GRAY        0x8410
// #define DARK_GRAY   0x4208
// #define PURPLE      0x8010
// #define LIGHT_BLUE  0x3EFF

// // ─── Screen dimensions (portrait) ────────────────────────────────────────────
// int16_t SCREEN_W;
// int16_t SCREEN_H;

// // ─── Star field ──────────────────────────────────────────────────────────────
// #define NUM_STARS 80
// struct Star {
//   int16_t x, y;
//   uint8_t brightness; // 0=dim, 1=mid, 2=bright
// };
// Star stars[NUM_STARS];

// // ─── Rocket animation frames (16x24, hand-drawn in RGB565) ───────────────────
// // Frame 0: flame small  Frame 1: flame big
// #define ROCKET_W 16
// #define ROCKET_H 24

// // We'll draw the rocket procedurally instead of bitmap arrays
// // to avoid PROGMEM size issues on Uno

// // ─── Animation state ─────────────────────────────────────────────────────────
// int16_t  rocketX;
// int16_t  rocketY;
// int8_t   rocketDY = -1;       // moves upward
// uint8_t  flameFrame = 0;
// uint32_t lastAnim = 0;
// #define  ANIM_MS 120

// // ─── Twinkle state ───────────────────────────────────────────────────────────
// uint32_t lastTwinkle = 0;
// #define  TWINKLE_MS 300

// // ─── Helper: RGB888 → RGB565 ─────────────────────────────────────────────────
// uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
//   return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
// }

// // ─── Draw a filled circle planet with shading ────────────────────────────────
// void drawPlanet(int16_t cx, int16_t cy, int16_t r,
//                 uint16_t baseColor, uint16_t highlightColor) {
//   tft.fillCircle(cx, cy, r, baseColor);
//   // highlight top-left
//   tft.fillCircle(cx - r/4, cy - r/4, r/3, highlightColor);
//   // dark limb on bottom-right
//   for (int i = 0; i < 3; i++) {
//     tft.drawCircle(cx + r/5, cy + r/5, r - i, DARK_GRAY);
//   }
// }

// // ─── Draw Saturn-like ring ───────────────────────────────────────────────────
// void drawRing(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color) {
//   tft.drawEllipse(cx, cy, rx, ry, color);
//   tft.drawEllipse(cx, cy, rx + 1, ry + 1, color);
//   tft.drawEllipse(cx, cy, rx - 2, ry - 1, DARK_GRAY);
// }

// // ─── Seed random stars ───────────────────────────────────────────────────────
// void seedStars() {
//   randomSeed(42);
//   for (int i = 0; i < NUM_STARS; i++) {
//     stars[i].x = random(SCREEN_W);
//     stars[i].y = random(SCREEN_H);
//     stars[i].brightness = random(3);
//   }
// }

// // ─── Draw all stars ──────────────────────────────────────────────────────────
// void drawStars() {
//   for (int i = 0; i < NUM_STARS; i++) {
//     uint16_t c;
//     switch (stars[i].brightness) {
//       case 0: c = DARK_GRAY;  break;
//       case 1: c = GRAY;       break;
//       default: c = WHITE;     break;
//     }
//     tft.drawPixel(stars[i].x, stars[i].y, c);
//     if (stars[i].brightness == 2) {
//       // cross sparkle on bright stars
//       tft.drawPixel(stars[i].x - 1, stars[i].y, GRAY);
//       tft.drawPixel(stars[i].x + 1, stars[i].y, GRAY);
//       tft.drawPixel(stars[i].x, stars[i].y - 1, GRAY);
//       tft.drawPixel(stars[i].x, stars[i].y + 1, GRAY);
//     }
//   }
// }

// // ─── Twinkle: randomly toggle one star ───────────────────────────────────────
// void twinkleStar() {
//   int i = random(NUM_STARS);
//   // erase
//   tft.drawPixel(stars[i].x, stars[i].y, BLACK);
//   tft.drawPixel(stars[i].x - 1, stars[i].y, BLACK);
//   tft.drawPixel(stars[i].x + 1, stars[i].y, BLACK);
//   tft.drawPixel(stars[i].x, stars[i].y - 1, BLACK);
//   tft.drawPixel(stars[i].x, stars[i].y + 1, BLACK);
//   // new random brightness
//   stars[i].brightness = random(3);
//   // redraw
//   uint16_t c;
//   switch (stars[i].brightness) {
//     case 0: c = DARK_GRAY; break;
//     case 1: c = GRAY;      break;
//     default: c = WHITE;    break;
//   }
//   tft.drawPixel(stars[i].x, stars[i].y, c);
//   if (stars[i].brightness == 2) {
//     tft.drawPixel(stars[i].x - 1, stars[i].y, GRAY);
//     tft.drawPixel(stars[i].x + 1, stars[i].y, GRAY);
//     tft.drawPixel(stars[i].x, stars[i].y - 1, GRAY);
//     tft.drawPixel(stars[i].x, stars[i].y + 1, GRAY);
//   }
// }

// // ─── Draw rocket body at (x, y) ──────────────────────────────────────────────
// void drawRocket(int16_t x, int16_t y, bool erase) {
//   uint16_t body   = erase ? BLACK : WHITE;
//   uint16_t window = erase ? BLACK : LIGHT_BLUE;
//   uint16_t fin    = erase ? BLACK : GRAY;
//   uint16_t nose   = erase ? BLACK : WHITE;

//   // nose cone (triangle top)
//   for (int i = 0; i < 5; i++) {
//     tft.drawFastHLine(x - i, y + i, 2 * i + 1, nose);
//   }
//   // body
//   tft.fillRect(x - 4, y + 5, 9, 12, body);
//   // window
//   tft.fillCircle(x, y + 9, 3, window);
//   tft.drawCircle(x, y + 9, 3, erase ? BLACK : CYAN);
//   // left fin
//   tft.fillTriangle(x - 4, y + 12, x - 8, y + 17, x - 4, y + 17, fin);
//   // right fin
//   tft.fillTriangle(x + 4, y + 12, x + 8, y + 17, x + 4, y + 17, fin);
// }

// // ─── Draw flame below rocket ─────────────────────────────────────────────────
// void drawFlame(int16_t x, int16_t y, uint8_t frame, bool erase) {
//   if (erase) {
//     tft.fillRect(x - 5, y + 17, 11, 10, BLACK);
//     return;
//   }
//   if (frame == 0) {
//     // small flame
//     tft.fillTriangle(x,     y + 17, x - 3, y + 23, x + 3, y + 23, ORANGE);
//     tft.fillTriangle(x,     y + 18, x - 1, y + 21, x + 1, y + 21, GOLD);
//   } else {
//     // big flame
//     tft.fillTriangle(x,     y + 17, x - 5, y + 26, x + 5, y + 26, RED);
//     tft.fillTriangle(x,     y + 17, x - 3, y + 24, x + 3, y + 24, ORANGE);
//     tft.fillTriangle(x,     y + 18, x - 1, y + 22, x + 1, y + 22, GOLD);
//   }
// }

// // ─── Draw the static background scene ────────────────────────────────────────
// void drawScene() {
//   tft.fillScreen(BLACK);
//   seedStars();
//   drawStars();

//   // Large planet (bottom right) — blue gas giant
//   drawPlanet(SCREEN_W - 45, SCREEN_H - 60, 40,
//              rgb(20, 60, 160), rgb(80, 130, 220));

//   // Ring around it
//   drawRing(SCREEN_W - 45, SCREEN_H - 60, 58, 12, rgb(180, 160, 100));

//   // Small moon (upper left area)
//   drawPlanet(30, 90, 18, rgb(100, 100, 110), rgb(160, 160, 170));

//   // Tiny distant planet (mid right)
//   tft.fillCircle(SCREEN_W - 20, SCREEN_H / 3, 8, rgb(180, 80, 60));
//   tft.fillCircle(SCREEN_W - 22, SCREEN_H / 3 - 2, 3, rgb(220, 130, 110));

//   // Title
//   tft.setTextColor(GOLD, BLACK);
//   tft.setTextSize(2);
//   tft.setCursor(8, 8);
//   tft.print("DEEP SPACE");

//   tft.setTextColor(CYAN, BLACK);
//   tft.setTextSize(1);
//   tft.setCursor(8, 28);
//   tft.print("UNO EXPLORER v1.0");

//   // Divider
//   tft.drawFastHLine(0, 40, SCREEN_W, DEEP_BLUE);
//   tft.drawFastHLine(0, 41, SCREEN_W, rgb(30, 30, 80));

//   // Bottom HUD bar
//   tft.fillRect(0, SCREEN_H - 22, SCREEN_W, 22, rgb(5, 5, 20));
//   tft.drawFastHLine(0, SCREEN_H - 22, SCREEN_W, DEEP_BLUE);
//   tft.setTextColor(CYAN, rgb(5, 5, 20));
//   tft.setTextSize(1);
//   tft.setCursor(4, SCREEN_H - 14);
//   tft.print("SYS:OK  FUEL:███░░  ALT:");
// }

// // ─── Update HUD altitude counter ─────────────────────────────────────────────
// void updateHUD(uint16_t altitude) {
//   tft.fillRect(115, SCREEN_H - 14, 60, 8, rgb(5, 5, 20));
//   tft.setTextColor(GOLD, rgb(5, 5, 20));
//   tft.setTextSize(1);
//   tft.setCursor(115, SCREEN_H - 14);
//   tft.print(altitude);
//   tft.print(" km");
// }

// // ─── Setup ───────────────────────────────────────────────────────────────────
// void setup() {
//   Serial.begin(9600);
//   uint16_t id = tft.readID();
//   Serial.print("Driver: 0x"); Serial.println(id, HEX);
//   tft.begin(id);
//   tft.setRotation(0);

//   SCREEN_W = tft.width();
//   SCREEN_H = tft.height();

//   drawScene();

//   // Initial rocket position — center-bottom, will fly upward
//   rocketX = SCREEN_W / 2;
//   rocketY = SCREEN_H - 80;
//   drawRocket(rocketX, rocketY, false);
//   drawFlame(rocketX, rocketY, 0, false);

//   lastAnim   = millis();
//   lastTwinkle = millis();
// }

// // ─── Loop ────────────────────────────────────────────────────────────────────
// void loop() {
//   uint32_t now = millis();

//   // ── Rocket animation ────────────────────────────────────────────────────────
//   if (now - lastAnim >= ANIM_MS) {
//     lastAnim = now;

//     // Erase old position
//     drawFlame(rocketX, rocketY, flameFrame, true);
//     drawRocket(rocketX, rocketY, true);

//     // Move rocket up
//     rocketY += rocketDY;

//     // Wrap: when it flies off top, reset to bottom
//     if (rocketY < 50) {
//       rocketY = SCREEN_H - 80;
//     }

//     // Toggle flame frame
//     flameFrame ^= 1;

//     // Draw at new position
//     drawRocket(rocketX, rocketY, false);
//     drawFlame(rocketX, rocketY, flameFrame, false);

//     // Update HUD altitude (fake value based on Y position)
//     uint16_t alt = map(rocketY, SCREEN_H - 80, 50, 0, 9999);
//     updateHUD(alt);
//   }

//   // ── Star twinkle ────────────────────────────────────────────────────────────
//   if (now - lastTwinkle >= TWINKLE_MS) {
//     lastTwinkle = now;
//     twinkleStar();
//   }
// }

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>

MCUFRIEND_kbv tft;

// ─── Colors ───────────────────────────────────────────────────────────────────
#define BLACK    0x0000
#define RED      0xF800
#define AMBER    0xFD20

#define C(r,g,b) (((uint16_t)(r>>3)<<11)|((uint16_t)(g>>2)<<5)|(b>>3))
#define TEAL      C(0,255,153)
#define TEAL_DIM  C(0,170,102)
#define TEAL_DARK C(0,51,34)

// ─── Screen ───────────────────────────────────────────────────────────────────
#define SW 480
#define SH 320

// ─── Dead column cover ────────────────────────────────────────────────────────
#define DEAD_COLS 50

// ─── Layout ───────────────────────────────────────────────────────────────────
#define TEXT_SIZE  2
#define CHAR_W     12
#define CHAR_H     16

#define VBAR_X     (DEAD_COLS + 8)
#define VBAR_Y     10
#define VBAR_W     16
#define VBAR_SEGS  22
#define SEG_GAP    3
#define VBAR_H     (SH - 20)
#define SEG_H      ((VBAR_H - (VBAR_SEGS-1)*SEG_GAP) / VBAR_SEGS)

#define PANEL_X    (VBAR_X + VBAR_W + 8)
#define PANEL_Y    10
#define PANEL_W    (SW - PANEL_X - 8)
#define PANEL_H    (SH - 20)

#define HDR_Y      PANEL_Y
#define HDR_H      (CHAR_H + 6)
#define FOOTER_Y   (PANEL_Y + PANEL_H - CHAR_H)
#define CONTENT_Y  (HDR_Y + HDR_H + 8)
#define CONTENT_H  (FOOTER_Y - 8 - CONTENT_Y)

#define DATACOL_W  (12 * CHAR_W)
#define DIVIDER_X  (PANEL_X + DATACOL_W + 12)
#define WAVE_X     (DIVIDER_X + 6)
#define WAVE_W     (SW - WAVE_X - 12)

#define ROW_COUNT   3
#define ROW_SPACING (CONTENT_H / ROW_COUNT)

#define WAVE2_H    50
#define WAVE1_Y    CONTENT_Y
#define WAVE2_Y    (FOOTER_Y - 8 - WAVE2_H)
#define WAVE1_H    (WAVE2_Y - WAVE1_Y - 8)

// ─── State ────────────────────────────────────────────────────────────────────
int   baseVals[ROW_COUNT]  = { 88, 31, 95 };
int   curVals[ROW_COUNT]   = { 88, 31, 95 };
const char* rowKeys[]      = { "REACTOR", "SHIELD", "THRUST" };
const char* rowSuffix[]    = { "%", "%", "%" };

int      prevVbarLevel   = -1;
float    waveOffset      = 0;
uint32_t lastClockUpdate = 0;
uint32_t startTime;

int  prevWave1[WAVE_W];
int  prevWave2[WAVE_W];
bool wave1Init = false;
bool wave2Init = false;

// ─── Accent stripe (covers dead columns) ─────────────────────────────────────
void drawAccentStripe() {
  // Solid fill overpowers glitchy pixels
  tft.fillRect(0, 0, DEAD_COLS, SH, C(0,30,20));

  // Bright left edge
  tft.drawFastVLine(0, 0, SH, TEAL);
  tft.drawFastVLine(1, 0, SH, TEAL_DIM);

  // Right border of stripe
  tft.drawFastVLine(DEAD_COLS - 1, 0, SH, C(0,80,50));

  // Tick marks — longer at top/mid/bottom, shorter elsewhere
  int numTicks = 12;
  for (int i = 0; i <= numTicks; i++) {
    int y     = 10 + i * (SH - 20) / numTicks;
    int tickW = (i == 0 || i == numTicks || i == numTicks / 2) ? 28 : 18;
    tft.drawFastHLine(2, y, tickW, TEAL_DIM);
    tft.drawPixel(tickW + 2, y, TEAL);
  }
}

// ─── Vbar ─────────────────────────────────────────────────────────────────────
void drawSeg(int idx, uint16_t fill, uint16_t border) {
  int y = VBAR_Y + idx * (SEG_H + SEG_GAP);
  tft.fillRect(VBAR_X, y, VBAR_W, SEG_H, fill);
  tft.drawRect(VBAR_X, y, VBAR_W, SEG_H, border);
}

void updateVbar(int level) {
  for (int i = 0; i < VBAR_SEGS; i++) {
    int  ri     = VBAR_SEGS - 1 - i;
    bool lit    = (ri < level);
    bool wasLit = (ri < prevVbarLevel);
    if (lit == wasLit) continue;
    if (lit) {
      if      (ri < 3) drawSeg(i, AMBER,    AMBER);
      else if (ri < 9) drawSeg(i, TEAL_DIM, TEAL_DIM);
      else             drawSeg(i, TEAL,      TEAL);
    } else {
      drawSeg(i, TEAL_DARK, C(0,60,40));
    }
  }
  prevVbarLevel = level;
}

// ─── Data rows ────────────────────────────────────────────────────────────────
void drawRow(int idx, const char* key, int val, const char* suffix) {
  int y = CONTENT_Y + idx * ROW_SPACING + (ROW_SPACING - CHAR_H) / 2;
  tft.fillRect(PANEL_X, y, DATACOL_W, CHAR_H, BLACK);

  tft.setTextSize(TEXT_SIZE);
  tft.setTextColor(C(0,200,120));
  tft.setCursor(PANEL_X, y);
  tft.print(key);

  char buf[8];
  sprintf(buf, "%d%s", val, suffix);
  uint16_t col = (idx == 1 && val < 40) ? AMBER : TEAL;
  tft.setTextColor(col);
  tft.setCursor(PANEL_X + DATACOL_W - (int)strlen(buf) * CHAR_W, y);
  tft.print(buf);
}

// ─── Waveforms ────────────────────────────────────────────────────────────────
void drawWave1() {
  int x0 = WAVE_X + 1, y0 = WAVE1_Y + 1;
  int W   = WAVE_W - 2, H  = WAVE1_H - 2;
  if (W <= 0 || H <= 0) return;
  int mid = y0 + H / 2;
  int amp = max(1, H / 2 - 4);

  for (int x = 0; x < W; x++) {
    float v = sin((x + waveOffset) * 0.08f)
            * sin((x + waveOffset) * 0.031f);
    int y = constrain(mid + (int)(amp * 0.65f * v), y0, y0 + H - 1);
    if (wave1Init) tft.drawPixel(x0 + x, prevWave1[x], BLACK);
    tft.drawPixel(x0 + x, y, TEAL);
    prevWave1[x] = y;
  }
  wave1Init = true;
}

void drawWave2() {
  int x0 = WAVE_X + 1, y0 = WAVE2_Y + 1;
  int W   = WAVE_W - 2, H  = WAVE2_H - 2;
  if (W <= 0 || H <= 0) return;
  int mid = y0 + H / 2;
  int amp = max(1, H / 2 - 2);

  for (int x = 0; x < W; x++) {
    float v = sin((x + waveOffset * 1.3f) * 0.15f + 1.5f) * 0.55f;
    int y = constrain(mid + (int)(amp * v), y0, y0 + H - 1);
    if (wave2Init) tft.drawPixel(x0 + x, prevWave2[x], BLACK);
    tft.drawPixel(x0 + x, y, TEAL_DIM);
    prevWave2[x] = y;
  }
  wave2Init = true;
}

// ─── Static UI ────────────────────────────────────────────────────────────────
void drawStaticUI() {
  tft.fillScreen(BLACK);

  drawAccentStripe();

  // Header
  tft.setTextSize(TEXT_SIZE);
  tft.setTextColor(TEAL);
  tft.setCursor(PANEL_X, HDR_Y + 2);
  tft.print("CTRL.04");

  tft.setTextColor(C(0,160,90));
  tft.setCursor(PANEL_X + 9 * CHAR_W, HDR_Y + 2);
  tft.print("NODE.B / SECTOR 7");

  tft.drawFastHLine(PANEL_X, HDR_Y + HDR_H, PANEL_W, C(0,100,60));

  // Vertical divider
  tft.drawFastVLine(DIVIDER_X, CONTENT_Y, CONTENT_H, C(0,80,50));

  // Wave borders
  tft.drawRect(WAVE_X, WAVE1_Y, WAVE_W, WAVE1_H, C(0,80,50));
  tft.setTextSize(1);
  tft.setTextColor(C(0,80,50));
  tft.setCursor(WAVE_X + 4, WAVE1_Y + 3);
  tft.print("CH.01");

  tft.drawRect(WAVE_X, WAVE2_Y, WAVE_W, WAVE2_H, C(0,80,50));
  tft.setCursor(WAVE_X + 4, WAVE2_Y + 3);
  tft.print("CH.02");

  // Footer
  tft.drawFastHLine(PANEL_X, FOOTER_Y - 4, PANEL_W, C(0,100,60));
  tft.setTextSize(TEXT_SIZE);
  tft.setTextColor(C(0,150,90));
  tft.setCursor(PANEL_X, FOOTER_Y);
  tft.print("ONLINE");
  tft.setTextColor(RED);
  tft.setCursor(PANEL_X + 9 * CHAR_W, FOOTER_Y);
  tft.print("BRG ERR");
}

// ─── Clock ────────────────────────────────────────────────────────────────────
void drawClock() {
  int cx = SW - 9 * CHAR_W - 6;
  tft.fillRect(cx, FOOTER_Y, 9 * CHAR_W, CHAR_H, BLACK);
  tft.setTextSize(TEXT_SIZE);
  tft.setTextColor(C(0,150,90));
  uint32_t e = millis() - startTime;
  char buf[10];
  sprintf(buf, "%02d:%02d:%02d",
    (int)((e / 3600000) % 24),
    (int)((e / 60000)   % 60),
    (int)((e / 1000)    % 60));
  tft.setCursor(cx, FOOTER_Y);
  tft.print(buf);
}

// ─── Setup ────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  randomSeed(analogRead(A0));
  startTime = millis();

  tft.begin(0x9486);
  tft.setRotation(1);
  delay(50);
  tft.fillScreen(BLACK);
  delay(50);
  tft.fillScreen(BLACK);

  int w1mid = WAVE1_Y + 1 + (WAVE1_H - 2) / 2;
  int w2mid = WAVE2_Y + 1 + (WAVE2_H - 2) / 2;
  for (int x = 0; x < WAVE_W; x++) {
    prevWave1[x] = w1mid;
    prevWave2[x] = w2mid;
  }

  drawStaticUI();
  prevVbarLevel = -1;
  updateVbar(10);
  for (int i = 0; i < ROW_COUNT; i++)
    drawRow(i, rowKeys[i], curVals[i], rowSuffix[i]);
  drawWave1();
  drawWave2();
  drawClock();
}

// ─── Loop ─────────────────────────────────────────────────────────────────────
void loop() {
  uint32_t now = millis();

  static uint32_t lastVbar = 0;
  if (now - lastVbar > 80) {
    lastVbar = now;
    float phase = now / 1000.0f;
    int lvl = (int)(11 + 8 * sin(phase * 0.8f) + 3 * sin(phase * 2.1f));
    updateVbar(constrain(lvl, 0, VBAR_SEGS));
  }

  static uint32_t lastRows = 0;
  if (now - lastRows > 200) {
    lastRows = now;
    for (int i = 0; i < ROW_COUNT; i++) {
      curVals[i] = constrain(baseVals[i] + random(-2, 3), 1, 99);
      drawRow(i, rowKeys[i], curVals[i], rowSuffix[i]);
    }
  }

  static uint32_t lastWave = 0;
  if (now - lastWave > 60) {
    lastWave = now;
    waveOffset += 3.0f;
    if (waveOffset > 10000.0f) waveOffset = 0;
    drawWave1();
    drawWave2();
  }

  if (now - lastClockUpdate > 1000) {
    lastClockUpdate = now;
    drawClock();
  }
}
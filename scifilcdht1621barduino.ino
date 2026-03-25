#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>

MCUFRIEND_kbv tft;

// ─── TFT Colors ───────────────────────────────────────────────────────────────
#define BLACK    0x0000
#define RED      0xF800
#define AMBER    0xFD20

#define C(r,g,b) (((uint16_t)(r>>3)<<11)|((uint16_t)(g>>2)<<5)|(b>>3))
#define TEAL      C(0,255,153)
#define TEAL_DIM  C(0,170,102)
#define TEAL_DARK C(0,51,34)

// ─── TFT Screen ───────────────────────────────────────────────────────────────
#define SW 480
#define SH 320
#define DEAD_COLS 50

// ─── TFT Layout ───────────────────────────────────────────────────────────────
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

// ─── TFT State ────────────────────────────────────────────────────────────────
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

// ─── HT1621B Pins ─────────────────────────────────────────────────────────────
#define HT_CS    12
#define HT_WR    11
#define HT_DATA  10
#define HT_BL    13

#define HT_BIAS   0x52
#define HT_SYSDIS 0x00
#define HT_SYSEN  0x02
#define HT_LCDON  0x06
#define HT_RC256  0x30

// ─── HT1621B Segment bits ─────────────────────────────────────────────────────
#define SEG_TOP  (1<<0)
#define SEG_TR   (1<<1)
#define SEG_BR   (1<<2)
#define SEG_DT   (1<<3)
#define SEG_TL   (1<<4)
#define SEG_MID  (1<<5)
#define SEG_BL   (1<<6)
#define SEG_BOT  (1<<7)

const uint8_t charL = SEG_TL | SEG_BL | SEG_BOT;
const uint8_t charO = SEG_MID | SEG_BL | SEG_BR | SEG_BOT;
const uint8_t charA = SEG_TOP | SEG_TL | SEG_TR | SEG_MID | SEG_BL | SEG_BR;
const uint8_t charD = SEG_TR | SEG_MID | SEG_BR | SEG_BL | SEG_BOT;
const uint8_t charI = SEG_TL | SEG_BL;
const uint8_t charN = SEG_BL | SEG_MID | SEG_BR;
const uint8_t charG = SEG_TOP | SEG_TL | SEG_TR | SEG_MID | SEG_BR | SEG_BOT;

const uint8_t htMsg[]       = { charL, charO, charA, charD, charI, charN, charG };
const uint8_t htDigitAddrs[] = { 1, 3, 5, 7, 9, 11, 13 };

// ─── HT1621B Functions ────────────────────────────────────────────────────────
void htSendBits(uint8_t data, uint8_t count) {
  for (uint8_t i = 0; i < count; i++) {
    digitalWrite(HT_WR, LOW);
    delayMicroseconds(5);
    digitalWrite(HT_DATA, (data & 0x80) ? HIGH : LOW);
    data <<= 1;
    digitalWrite(HT_WR, HIGH);
    delayMicroseconds(5);
  }
}

void htSendCommand(uint8_t command) {
  digitalWrite(HT_CS, LOW);
  htSendBits(0x80, 4);
  htSendBits(command, 8);
  digitalWrite(HT_CS, HIGH);
  delay(5);
}

void htWriteData(uint8_t address, uint8_t data) {
  digitalWrite(HT_CS, LOW);
  htSendBits(0xA0, 3);
  htSendBits(address << 2, 6);
  htSendBits(data, 8);
  digitalWrite(HT_CS, HIGH);
  delay(5);
}

void htInit() {
  pinMode(HT_CS,   OUTPUT);
  pinMode(HT_WR,   OUTPUT);
  pinMode(HT_DATA, OUTPUT);
  pinMode(HT_BL,   OUTPUT);
  digitalWrite(HT_CS, HIGH);
  digitalWrite(HT_BL, LOW);
  htSendCommand(HT_SYSDIS); delay(10);
  htSendCommand(HT_SYSEN);  delay(10);
  htSendCommand(HT_RC256);  delay(10);
  htSendCommand(HT_BIAS);   delay(10);
  htSendCommand(HT_LCDON);  delay(10);
  for (uint8_t i = 0; i < 32; i++) htWriteData(i, 0x00);
  delay(200);
}

void htShowLoading() {
  for (uint8_t d = 0; d < 7; d++)
    htWriteData(htDigitAddrs[d], htMsg[d]);
  htWriteData(18, SEG_DT);
  htWriteData(23, SEG_DT);
}

// ─── TFT: Accent stripe ───────────────────────────────────────────────────────
void drawAccentStripe() {
  tft.fillRect(0, 0, DEAD_COLS, SH, C(0,30,20));
  tft.drawFastVLine(0, 0, SH, TEAL);
  tft.drawFastVLine(1, 0, SH, TEAL_DIM);
  tft.drawFastVLine(DEAD_COLS - 1, 0, SH, C(0,80,50));
  int numTicks = 12;
  for (int i = 0; i <= numTicks; i++) {
    int y     = 10 + i * (SH - 20) / numTicks;
    int tickW = (i == 0 || i == numTicks || i == numTicks / 2) ? 28 : 18;
    tft.drawFastHLine(2, y, tickW, TEAL_DIM);
    tft.drawPixel(tickW + 2, y, TEAL);
  }
}

// ─── TFT: Vbar ────────────────────────────────────────────────────────────────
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

// ─── TFT: Data rows ───────────────────────────────────────────────────────────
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

// ─── TFT: Waveforms ───────────────────────────────────────────────────────────
void drawWave1() {
  int x0 = WAVE_X + 1, y0 = WAVE1_Y + 1;
  int W   = WAVE_W - 2, H  = WAVE1_H - 2;
  if (W <= 0 || H <= 0) return;
  int mid = y0 + H / 2;
  int amp = max(1, H / 2 - 4);
  for (int x = 0; x < W; x++) {
    float v = sin((x + waveOffset) * 0.08f) * sin((x + waveOffset) * 0.031f);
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

// ─── TFT: Static UI ───────────────────────────────────────────────────────────
void drawStaticUI() {
  tft.fillScreen(BLACK);
  drawAccentStripe();

  tft.setTextSize(TEXT_SIZE);
  tft.setTextColor(TEAL);
  tft.setCursor(PANEL_X, HDR_Y + 2);
  tft.print("CTRL.04");

  tft.setTextColor(C(0,160,90));
  tft.setCursor(PANEL_X + 9 * CHAR_W, HDR_Y + 2);
  tft.print("NODE.B / SECTOR 7");

  tft.drawFastHLine(PANEL_X, HDR_Y + HDR_H, PANEL_W, C(0,100,60));
  tft.drawFastVLine(DIVIDER_X, CONTENT_Y, CONTENT_H, C(0,80,50));

  tft.drawRect(WAVE_X, WAVE1_Y, WAVE_W, WAVE1_H, C(0,80,50));
  tft.setTextSize(1);
  tft.setTextColor(C(0,80,50));
  tft.setCursor(WAVE_X + 4, WAVE1_Y + 3);
  tft.print("CH.01");

  tft.drawRect(WAVE_X, WAVE2_Y, WAVE_W, WAVE2_H, C(0,80,50));
  tft.setCursor(WAVE_X + 4, WAVE2_Y + 3);
  tft.print("CH.02");

  tft.drawFastHLine(PANEL_X, FOOTER_Y - 4, PANEL_W, C(0,100,60));
  tft.setTextSize(TEXT_SIZE);
  tft.setTextColor(C(0,150,90));
  tft.setCursor(PANEL_X, FOOTER_Y);
  tft.print("ONLINE");
  tft.setTextColor(RED);
  tft.setCursor(PANEL_X + 9 * CHAR_W, FOOTER_Y);
  tft.print("BRG ERR");
}

// ─── TFT: Clock ───────────────────────────────────────────────────────────────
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

  // TFT init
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

  // HT1621B init + static LOADING display
  htInit();
  htShowLoading();
}

// ─── Loop ─────────────────────────────────────────────────────────────────────
void loop() {
  uint32_t now = millis();

  // Vbar — 80ms
  static uint32_t lastVbar = 0;
  if (now - lastVbar > 80) {
    lastVbar = now;
    float phase = now / 1000.0f;
    int lvl = (int)(11 + 8 * sin(phase * 0.8f) + 3 * sin(phase * 2.1f));
    updateVbar(constrain(lvl, 0, VBAR_SEGS));
  }

  // Data rows — 200ms
  static uint32_t lastRows = 0;
  if (now - lastRows > 200) {
    lastRows = now;
    for (int i = 0; i < ROW_COUNT; i++) {
      curVals[i] = constrain(baseVals[i] + random(-2, 3), 1, 99);
      drawRow(i, rowKeys[i], curVals[i], rowSuffix[i]);
    }
  }

  // Waveforms — 60ms
  static uint32_t lastWave = 0;
  if (now - lastWave > 60) {
    lastWave = now;
    waveOffset += 3.0f;
    if (waveOffset > 10000.0f) waveOffset = 0;
    drawWave1();
    drawWave2();
  }

  // Clock — 1000ms
  if (now - lastClockUpdate > 1000) {
    lastClockUpdate = now;
    drawClock();
  }
}
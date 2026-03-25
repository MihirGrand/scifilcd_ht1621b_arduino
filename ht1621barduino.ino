#define CS_PIN   12
#define WR_PIN   11
#define DATA_PIN 10
#define BL_PIN   13

#define BIAS   0x52
#define SYSDIS 0x00
#define SYSEN  0x02
#define LCDON  0x06
#define RC256  0x30

void sendBits(uint8_t data, uint8_t count) {
  for (uint8_t i = 0; i < count; i++) {
    digitalWrite(WR_PIN, LOW);
    delayMicroseconds(5);
    digitalWrite(DATA_PIN, (data & 0x80) ? HIGH : LOW);
    data <<= 1;
    digitalWrite(WR_PIN, HIGH);
    delayMicroseconds(5);
  }
}
void sendCommand(uint8_t command) {
  digitalWrite(CS_PIN, LOW);
  sendBits(0x80, 4);
  sendBits(command, 8);
  digitalWrite(CS_PIN, HIGH);
  delay(5);
}
void writeData(uint8_t address, uint8_t data) {
  digitalWrite(CS_PIN, LOW);
  sendBits(0xA0, 3);
  sendBits(address << 2, 6);
  sendBits(data, 8);
  digitalWrite(CS_PIN, HIGH);
  delay(5);
}
void htInit() {
  pinMode(CS_PIN,   OUTPUT);
  pinMode(WR_PIN,   OUTPUT);
  pinMode(DATA_PIN, OUTPUT);
  pinMode(BL_PIN,   OUTPUT);
  digitalWrite(CS_PIN, HIGH);
  digitalWrite(BL_PIN, LOW);
  sendCommand(SYSDIS); delay(10);
  sendCommand(SYSEN);  delay(10);
  sendCommand(RC256);  delay(10);
  sendCommand(BIAS);   delay(10);
  sendCommand(LCDON);  delay(10);
  for (uint8_t i = 0; i < 32; i++) writeData(i, 0x00);
  delay(200);
}

// bit positions: 0=top 1=top-right 2=bot-right 3=decimal 4=top-left 5=middle 6=bot-left 7=bottom
#define SEG_TOP   (1<<0)
#define SEG_TR    (1<<1)
#define SEG_BR    (1<<2)
#define SEG_DT    (1<<3)
#define SEG_TL    (1<<4)
#define SEG_MID   (1<<5)
#define SEG_BL    (1<<6)
#define SEG_BOT   (1<<7)

// L o A d I n G
const uint8_t charL = SEG_TL | SEG_BL | SEG_BOT;
const uint8_t charO = SEG_MID | SEG_BL | SEG_BR | SEG_BOT;
const uint8_t charA = SEG_TOP | SEG_TL | SEG_TR | SEG_MID | SEG_BL | SEG_BR;
const uint8_t charD = SEG_TR | SEG_MID | SEG_BR | SEG_BL | SEG_BOT;
const uint8_t charI = SEG_TL | SEG_BL;
const uint8_t charN = SEG_BL | SEG_MID | SEG_BR;
const uint8_t charG = SEG_TOP | SEG_TL | SEG_TR | SEG_MID | SEG_BR | SEG_BOT;
const uint8_t dotOne = SEG_DT ;

const uint8_t msg[]       = { charL, charO, charA, charD, charI, charN, charG };
const uint8_t digitAddrs[] = { 1, 3, 5, 7, 9, 11, 13 };

void setup() {
  htInit();
  for (uint8_t d = 0; d < 7; d++) {
    writeData(digitAddrs[d], msg[d]);
  }
  writeData(18, dotOne);
  writeData(23, dotOne);
}

void loop() {
  // static — nothing to do
}
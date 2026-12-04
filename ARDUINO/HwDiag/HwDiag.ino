// Saber 2 hardware diagnostic — read-only checks, amp and pixels kept OFF.
// I2C scan, LIS3DH WHO_AM_I, accelerometer readings, INT1 (D3) toggling,
// button (D6) state. Prints over USB serial at 115200.

#include <Wire.h>

constexpr uint8_t PIN_AMP_SD = 1, PIN_STATUS = 2, PIN_INT = 3, PIN_BTN = 6, PIN_PXL_PWR = 7, PIN_PIXEL = 8;
constexpr uint8_t ADDR = 0x18;

static uint8_t rd(uint8_t reg) {
  Wire.beginTransmission(ADDR); Wire.write(reg); Wire.endTransmission(false);
  Wire.requestFrom(ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0xEE;
}
static void wr(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(ADDR); Wire.write(reg); Wire.write(v); Wire.endTransmission();
}
static void readXYZ(int16_t &x, int16_t &y, int16_t &z) {
  Wire.beginTransmission(ADDR); Wire.write(0x28 | 0x80); Wire.endTransmission(false);
  Wire.requestFrom(ADDR, (uint8_t)6);
  uint8_t b[6]; for (auto &v : b) v = Wire.read();
  x = (int16_t)(b[0] | b[1] << 8) >> 4;   // 12-bit high-res, left-justified
  y = (int16_t)(b[2] | b[3] << 8) >> 4;
  z = (int16_t)(b[4] | b[5] << 8) >> 4;
}

void setup() {
  pinMode(PIN_AMP_SD, OUTPUT);  digitalWrite(PIN_AMP_SD, LOW);
  pinMode(PIN_PXL_PWR, OUTPUT); digitalWrite(PIN_PXL_PWR, LOW);
  pinMode(PIN_PIXEL, INPUT);
  pinMode(PIN_STATUS, OUTPUT);
  pinMode(PIN_INT, INPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);

  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 8000) {}
  delay(200);
  Wire.begin();
  runDiag();
}

void runDiag() {
  Serial.println("\n=== Saber 2 HW diag ===");
  Serial.print("I2C scan:");
  uint8_t found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.print(" 0x"); Serial.print(a, HEX); found++; }
  }
  Serial.print("  ("); Serial.print(found); Serial.println(" device(s))");

  const uint8_t who = rd(0x0F);
  Serial.print("LIS3DH WHO_AM_I = 0x"); Serial.print(who, HEX);
  Serial.println(who == 0x33 ? "  OK" : "  UNEXPECTED (want 0x33)");

  wr(0x20, 0x57);   // CTRL_REG1: 100 Hz, normal mode, XYZ on
  wr(0x23, 0x88);   // CTRL_REG4: BDU, ±2 g, high-res
  wr(0x22, 0x10);   // CTRL_REG3: data-ready on INT1
  delay(50);
  Serial.print("CTRL_REG1=0x"); Serial.print(rd(0x20), HEX);
  Serial.print(" CTRL_REG3=0x"); Serial.print(rd(0x22), HEX);
  Serial.print(" CTRL_REG4=0x"); Serial.println(rd(0x23), HEX);

  // INT1 should toggle with data-ready at 100 Hz.
  // Reading the data clears DRDY, so the pin should pulse ~100 times a second.
  uint16_t rises = 0; bool last = false;
  int16_t x, y, z; readXYZ(x, y, z);
  for (uint16_t i = 0; i < 4000; i++) {
    const bool v = digitalRead(PIN_INT);
    if (v && !last) rises++;
    if (v) readXYZ(x, y, z);
    last = v;
    delayMicroseconds(250);
  }
  Serial.print("INT1 (D3) data-ready pulses in 1 s: "); Serial.print(rises);
  Serial.println(rises > 80 && rises < 120 ? "  OK (~100 expected)" : "  CHECK (~100 expected)");
  wr(0x22, 0x00);
  delay(5);
  Serial.print("INT1 with routing disabled: "); Serial.println(digitalRead(PIN_INT) ? "HIGH (unexpected)" : "LOW  OK");
  Serial.println("Streaming: x y z (mg)  |g|  button  int");
}

void loop() {
  if (Serial.available() && Serial.read() == 'd') runDiag();   // send 'd' to re-run checks
  static uint32_t last = 0;
  if (millis() - last < 250) return;
  last = millis();
  int16_t x, y, z; readXYZ(x, y, z);       // ±2 g high-res: 1 mg/LSB
  const float g = sqrtf((float)x * x + (float)y * y + (float)z * z) / 1000.0f;
  Serial.print(x); Serial.print(' '); Serial.print(y); Serial.print(' '); Serial.print(z);
  Serial.print("  |g|="); Serial.print(g, 3);
  Serial.print("  btn="); Serial.print(digitalRead(PIN_BTN) == LOW ? "DOWN" : "up");
  Serial.print("  int="); Serial.println(digitalRead(PIN_INT));
  digitalWrite(PIN_STATUS, !digitalRead(PIN_STATUS));
}

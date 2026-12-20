// NEO block test: checks the robot board block by block while it is being soldered.
// Goes with docs/assembly/blocks.html. Each test works even if the later blocks are not fitted yet.
//
// Arduino IDE: board "AI Thinker ESP32-CAM", library "Adafruit NeoPixel", Serial Monitor at 115200.
// Upload: switch OFF, hold BOOT, switch ON, let go of BOOT, then Upload. Switch OFF and ON again to run.
// Open the Serial Monitor and send one letter (the menu lists them).
//
// The power hold (XL9535 P07) is left alone on purpose: with the slide switch SW3 fitted, driving it
// would keep the board on after the switch is turned off.

#include <Wire.h>
#include <Adafruit_NeoPixel.h>

const int PIN_SDA = 14, PIN_SCL = 15, PIN_NEO = 12, PIN_BUZZ = 2, PIN_ECHO = 4;
const uint8_t XL9535 = 0x20, PCA9685 = 0x40, ADS7830 = 0x48, PCA9546 = 0x71;
const int SERVO_M1 = 14, SERVO_M2 = 15;      // PCA9685 channels

Adafruit_NeoPixel ring(24, PIN_NEO, NEO_GRB + NEO_KHZ800);

// Motors by real position, seen from above with the camera at the front. The net names in the schematic
// (M_FL, M_FR...) and the MOT FL/FR/RL/RR labels on the board are swapped left to right: trust the J number.
struct Motor { const char *name; uint8_t a, b; };
const Motor MOTOR[4] = {
  {"front left  (U11, J8)", 3, 2}, {"front right (U10, J6)", 1, 0},
  {"rear left   (U14, J17)", 4, 5}, {"rear right  (U13, J15)", 6, 7}};

bool present(uint8_t addr) { Wire.beginTransmission(addr); return Wire.endTransmission() == 0; }
bool need(uint8_t addr, const char *name) {
  if (present(addr)) return true;
  Serial.printf("  %s (0x%02X) does not answer: check that chip first.\n", name, addr);
  return false;
}
void write8(uint8_t addr, uint8_t reg, uint8_t v) { Wire.beginTransmission(addr); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }

// ---- PCA9685: 50 Hz on all channels (good for servos, fine for this motor test)
void pwmBegin() { write8(PCA9685, 0x00, 0x10); write8(PCA9685, 0xFE, 121); write8(PCA9685, 0x00, 0x20); delay(1); }
void pwm(uint8_t ch, uint16_t on) {          // 0 = off, 4096 = fully on
  Wire.beginTransmission(PCA9685); Wire.write(0x06 + 4 * ch);
  Wire.write(0); Wire.write(on >= 4096 ? 0x10 : 0);
  Wire.write(on >= 4096 ? 0 : on & 0xFF); Wire.write(on == 0 ? 0x10 : on >= 4096 ? 0 : on >> 8);
  Wire.endTransmission();
}

// ---- ADS7830: one channel, 8 bits, internal 2.5 V reference
float adc(uint8_t ch) {
  Wire.beginTransmission(ADS7830); Wire.write(0x8C | ((((ch & 1) << 2) | (ch >> 1)) << 4)); Wire.endTransmission();
  delay(2);
  if (Wire.requestFrom(ADS7830, (uint8_t)1) != 1) return -1;
  return Wire.read() * 2.5f / 255;
}

void menu() {
  Serial.println(F("\n===== NEO block test =====\n"
    "s  scan: which chips answer?\n"
    "1 2 3 4  one motor driver: 4 s one way, 4 s the other\n"
    "n  NeoPixels, one after the other\n"
    "b  buttons and bumpers (15 s)\n"
    "l  light sensor and voltages\n"
    "z  buzzer\n"
    "e  OLED eyes\n"
    "d  HC-SR04P distance (only if fitted)\n"
    "v  servos\n"
    "h  this menu"));
}

void scan() {
  Serial.println(F("Scan:"));
  if (present(PCA9546)) { Wire.beginTransmission(PCA9546); Wire.write(0); Wire.endTransmission(); }
  int n = 0;
  for (uint8_t a = 8; a < 0x78; a++) if (present(a)) {
    n++;
    const char *who = a == XL9535 ? "XL9535 (U9), buttons" : a == PCA9685 ? "PCA9685 (U8), motors and servos" :
      a == ADS7830 ? "ADS7830 (U7), voltages and light" : a == PCA9546 ? "PCA9546A (U12), eye switch" :
      a == 0x70 ? "PCA9685 again (its group address), normal" : a == 0x68 ? "GY-521 motion sensor (J12)" :
      a == 0x29 ? "VL53L0X distance sensor (J23)" : "unknown";
    Serial.printf("  0x%02X  %s\n", a, who);
  }
  if (!n) Serial.println(F("  nothing answers"));
}

void motor(int i) {
  Serial.printf("Motor %s\n", MOTOR[i].name);
  if (!need(PCA9685, "PCA9685")) return;
  pwmBegin();
  Serial.println(F("  one way...")); pwm(MOTOR[i].b, 0); pwm(MOTOR[i].a, 4096); delay(4000);
  pwm(MOTOR[i].a, 0); delay(500);
  Serial.println(F("  the other way...")); pwm(MOTOR[i].b, 4096); delay(4000);
  pwm(MOTOR[i].b, 0); Serial.println(F("  stop"));
}

void pixels() {
  Serial.println(F("NeoPixels: front left, front right, rear right, rear left; 6 each"));
  const uint32_t c[4] = {ring.Color(40, 0, 0), ring.Color(0, 40, 0), ring.Color(0, 0, 40), ring.Color(25, 25, 0)};
  ring.clear();
  for (int i = 0; i < 24; i++) { ring.setPixelColor(i, c[i / 6]); ring.show(); delay(150); }
  Serial.println(F("  they stay on for 10 s: count them")); delay(10000);
  ring.clear(); ring.show();
}

void buttons() {
  Serial.println(F("Press each button and bumper (15 s)"));
  if (!need(XL9535, "XL9535")) return;
  struct { const char *name; uint8_t bit; } in[] = {{"USER1 (SW4)", 4}, {"USER2 (SW5)", 12},
    {"bumper front left (SW6)", 14}, {"bumper front right (SW7)", 15}, {"bumper rear left (SW8)", 1}, {"bumper rear right (SW9)", 3}};
  uint16_t last = 0xFFFF;
  for (uint32_t t0 = millis(); millis() - t0 < 15000; delay(20)) {
    Wire.beginTransmission(XL9535); Wire.write(0); Wire.endTransmission(false);
    if (Wire.requestFrom(XL9535, (uint8_t)2) != 2) continue;
    uint16_t v = Wire.read(); v |= Wire.read() << 8;
    for (auto &k : in) if ((last ^ v) >> k.bit & 1) Serial.printf("  %s: %s\n", k.name, v >> k.bit & 1 ? "released" : "PRESSED");
    last = v;
  }
  Serial.println(F("  done"));
}

void levels() {
  if (!need(ADS7830, "ADS7830")) return;
  adc(5); delay(20);                          // wakes the internal reference up
  for (int i = 0; i < 10; i++) {
    Serial.printf("  light %3.0f %%   battery %.2f V   VSYS %.2f V\n", adc(5) / 2.5f * 100, adc(6) * 2, adc(7) * 2);
    delay(700);
  }
}

void buzzer() {
  Serial.println(F("Buzzer: three notes"));
  for (int f : {1500, 2500, 4000}) { tone(PIN_BUZZ, f, 250); delay(350); }
  noTone(PIN_BUZZ); pinMode(PIN_BUZZ, OUTPUT); digitalWrite(PIN_BUZZ, LOW);
}

void eyes() {
  if (!need(PCA9546, "PCA9546A")) return;
  for (int i = 0; i < 2; i++) {
    Wire.beginTransmission(PCA9546); Wire.write(1 << i); Wire.endTransmission();
    bool ok = present(0x3C);
    Serial.printf("  %s eye: %s\n", i ? "right (J11)" : "left  (J10)", ok ? "found, fully lit for 3 s" : "no answer");
    if (ok) {
      const uint8_t on[] = {0x00, 0xAE, 0x8D, 0x14, 0xA5, 0xAF}, off[] = {0x00, 0xA4, 0xAE};
      Wire.beginTransmission(0x3C); Wire.write(on, sizeof on); Wire.endTransmission(); delay(3000);
      Wire.beginTransmission(0x3C); Wire.write(off, sizeof off); Wire.endTransmission();
    }
  }
  Wire.beginTransmission(PCA9546); Wire.write(0); Wire.endTransmission();
}

void distance() {
  Serial.println(F("HC-SR04P: hold your hand in front of it"));
  if (!need(XL9535, "XL9535")) return;
  write8(XL9535, 2, 0xDF); write8(XL9535, 6, 0xDF);       // P05 (TRIG) low, then output
  for (int i = 0; i < 10; i++) {
    write8(XL9535, 2, 0xFF); write8(XL9535, 2, 0xDF);
    uint32_t us = pulseIn(PIN_ECHO, HIGH, 30000);
    if (us) Serial.printf("  %.0f cm\n", us / 58.0); else Serial.println(F("  no echo"));
    delay(500);
  }
  write8(XL9535, 6, 0xFF);
}

void servos() {
  Serial.println(F("Servos M1 (J20) and M2 (J19)"));
  if (!need(PCA9685, "PCA9685")) return;
  pwmBegin();
  for (int us : {1500, 1100, 1900, 1500}) {
    Serial.printf("  %d us\n", us);
    pwm(SERVO_M1, us * 4096L / 20000); pwm(SERVO_M2, us * 4096L / 20000); delay(1000);
  }
  pwm(SERVO_M1, 0); pwm(SERVO_M2, 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_ECHO, INPUT);
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  ring.begin(); ring.clear(); ring.show();
  delay(300); menu();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case 's': scan(); break;
    case '1': case '2': case '3': case '4': motor(c - '1'); break;
    case 'n': pixels(); break;
    case 'b': buttons(); break;
    case 'l': levels(); break;
    case 'z': buzzer(); break;
    case 'e': eyes(); break;
    case 'd': distance(); break;
    case 'v': servos(); break;
    case 'h': case '?': menu(); break;
  }
}

// board_test.h - the tests behind board_test.yaml (4WD camera robot neo).
//
// The PC sends one letter over USB serial (./launch.sh does it); the board runs that test,
// prints what it sees with the log tag "test" and ends with "DONE <letter> PASS|FAIL|LOOK".
// LOOK = only a person can tell (did the wheel turn?). 'x' stops a running test.
//
// The power hold (XL9535 P07) is never driven: with the slide switch SW3 fitted it would
// keep the board on after the switch is turned off.
//
// Wiring comes from 4wd_camera_robot_neo.kicad_pcb and docs/assembly/block_test/block_test.ino.
#pragma once

#include <cmath>
#include <cstdint>
#include <initializer_list>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esphome/components/i2c/i2c_bus.h"
#include "esphome/components/light/addressable_light.h"
#include "esphome/components/output/float_output.h"
#include "esphome/core/application.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace board_test {

using esphome::Color;
using esphome::delay;
using esphome::micros;
using esphome::millis;

static const char *const TAG = "test";
static const uint8_t XL9535 = 0x20, PCA9685 = 0x40, ADS7830 = 0x48, IMU = 0x68, PCA9546 = 0x71, OLED = 0x3C, TOF = 0x29;
static const gpio_num_t PIN_ECHO = GPIO_NUM_4;

static esphome::i2c::I2CBus *bus = nullptr;
static esphome::output::FloatOutput *buzz = nullptr;

static char async_key = 0;        // test that runs in the main loop: n (NeoPixels), f (VL53L0X), c (camera)
static uint32_t async_t0 = 0;
static bool stop = false;         // 'x' received

enum Verdict { PASS, FAIL, LOOK };

inline void done(char key, Verdict v) {
  ESP_LOGI(TAG, "DONE %c %s", key, stop ? "FAIL" : v == PASS ? "PASS" : v == FAIL ? "FAIL" : "LOOK");
}

// ------------------------------------------------------------------ serial keys
// The logger already opened UART0 (U0R / U0T, the CH340C); here we only read from it.
inline char read_key() {
  uint8_t c;
  return uart_read_bytes(UART_NUM_0, &c, 1, 0) == 1 ? (char) c : 0;
}

// Wait without tripping the watchdog. False = the PC asked to stop.
inline bool wait(uint32_t ms) {
  const uint32_t t0 = millis();
  do {
    if (read_key() == 'x') stop = true;
    if (stop) return false;
    esphome::App.feed_wdt();
    delay(5);
  } while (millis() - t0 < ms);
  return true;
}

// ------------------------------------------------------------------ I2C helpers
inline bool present(uint8_t a) { return bus->write(a, nullptr, 0) == esphome::i2c::ERROR_OK; }
inline bool write8(uint8_t a, uint8_t reg, uint8_t v) {
  const uint8_t b[2] = {reg, v};
  return bus->write(a, b, 2) == esphome::i2c::ERROR_OK;
}
inline bool read_regs(uint8_t a, uint8_t reg, uint8_t *buf, size_t n) {
  return bus->write_readv(a, &reg, 1, buf, n) == esphome::i2c::ERROR_OK;
}
inline bool need(uint8_t a, const char *name) {
  if (present(a)) return true;
  ESP_LOGI(TAG, "%s (0x%02X) does not answer: check that chip first", name, a);
  return false;
}

// ------------------------------------------------------------------ PCA9685 (motors, servos)
inline void pwm_all_off() { write8(PCA9685, 0xFD, 0x10); }
inline void pwm_begin() {                         // 50 Hz: right for servos, fine for this motor test
  write8(PCA9685, 0x00, 0x10);
  write8(PCA9685, 0xFE, 121);
  pwm_all_off();
  write8(PCA9685, 0x00, 0x20);                    // on, register auto-increment
  delay(1);
}
inline void pwm(uint8_t ch, uint16_t on) {        // 0 = off, 4096 = fully on
  uint8_t b[5] = {(uint8_t) (0x06 + 4 * ch), 0, 0, 0, 0};
  if (on >= 4096) b[2] = 0x10;
  else if (on == 0) b[4] = 0x10;
  else { b[3] = on & 0xFF; b[4] = on >> 8; }
  bus->write(PCA9685, b, 5);
}

// ------------------------------------------------------------------ ADS7830, 8 bits, internal 2.5 V reference
inline float adc(uint8_t ch) {
  const uint8_t cmd = 0x8C | ((((ch & 1) << 2) | (ch >> 1)) << 4);
  uint8_t v;
  if (bus->write(ADS7830, &cmd, 1) != esphome::i2c::ERROR_OK) return -1;
  delay(2);
  if (bus->read(ADS7830, &v, 1) != esphome::i2c::ERROR_OK) return -1;
  return v * 2.5f / 255;
}

// ------------------------------------------------------------------ tests
inline Verdict scan() {
  if (present(PCA9546)) { const uint8_t off = 0; bus->write(PCA9546, &off, 1); }
  static const struct { uint8_t a; const char *name; bool must; } CHIPS[] = {
      {XL9535, "XL9535 (U9), buttons and bumpers", true}, {PCA9685, "PCA9685 (U8), motors and servos", true},
      {ADS7830, "ADS7830 (U7), voltages and light", true}, {PCA9546, "PCA9546A (U12), eye switch", true},
      {IMU, "GY-521 motion sensor (J12)", false},          {TOF, "VL53L0X distance sensor (J23)", false}};
  bool ok = true;
  int n = 0;
  for (auto &c : CHIPS) {
    const bool here = present(c.a);
    n += here;
    if (!here && c.must) ok = false;
    ESP_LOGI(TAG, "%s 0x%02X  %s", here ? "[ok]" : c.must ? "[--]" : "[  ]", c.a,
             c.name);
  }
  for (uint8_t a = 8; a < 0x78; a++) {
    bool known = a == 0x70;                       // 0x70 = the PCA9685 again (its group address)
    for (auto &c : CHIPS) known |= a == c.a;
    esphome::App.feed_wdt();
    if (!known && present(a)) ESP_LOGI(TAG, "[ ?] 0x%02X  unknown chip", a);
  }
  if (n == 0) ESP_LOGI(TAG, "Nothing answers: check R3 and R4 (4.7k), SDA (IO14) and SCL (IO15) for shorts");
  ESP_LOGI(TAG, "[--] = missing, [  ] = plug-in module not fitted");
  return ok ? PASS : FAIL;
}

// By real position, seen from above with the camera at the front. The M_FL / M_FR net names and the
// MOT labels on the board are swapped left to right: trust the J number.
inline Verdict motor(int i) {
  static const struct { const char *name; uint8_t a, b; } M[4] = {
      {"front left  (U11, J8)", 3, 2}, {"front right (U10, J6)", 1, 0},
      {"rear left   (U14, J17)", 4, 5}, {"rear right  (U13, J15)", 6, 7}};
  ESP_LOGI(TAG, "Motor %s", M[i].name);
  if (!need(PCA9685, "PCA9685")) return FAIL;
  pwm_begin();
  ESP_LOGI(TAG, "one way...");
  pwm(M[i].a, 4096);
  wait(2000);
  pwm(M[i].a, 0);
  wait(500);
  if (!stop) {
    ESP_LOGI(TAG, "the other way...");
    pwm(M[i].b, 4096);
    wait(2000);
  }
  pwm_all_off();
  return LOOK;
}

inline Verdict buttons() {
  if (!need(XL9535, "XL9535")) return FAIL;
  static const struct { const char *name; uint8_t bit; } IN[6] = {
      {"USER1 (SW4)", 4}, {"USER2 (SW5)", 12}, {"bumper front left (SW6)", 14},
      {"bumper front right (SW7)", 15}, {"bumper rear left (SW8)", 1}, {"bumper rear right (SW9)", 3}};
  ESP_LOGI(TAG, "Press each of the 2 buttons and 4 bumpers once (30 s)");
  uint8_t seen = 0;
  uint16_t last = 0xFFFF;
  const uint32_t t0 = millis();
  while (millis() - t0 < 30000 && !(seen == 0x3F && (last & 0xD01A) == 0xD01A)) {
    uint8_t r[2];
    if (read_regs(XL9535, 0x00, r, 2)) {
      const uint16_t v = r[0] | (r[1] << 8);
      for (int i = 0; i < 6; i++) {
        if (!((last ^ v) >> IN[i].bit & 1)) continue;
        const bool down = !(v >> IN[i].bit & 1);
        ESP_LOGI(TAG, "%s: %s", IN[i].name, down ? "PRESSED" : "released");
        if (down) seen |= 1 << i;
      }
      last = v;
    }
    if (!wait(15)) return FAIL;
  }
  for (int i = 0; i < 6; i++) {
    if (!(seen >> i & 1)) ESP_LOGI(TAG, "never pressed: %s", IN[i].name);
    else if (!(last >> IN[i].bit & 1)) { ESP_LOGI(TAG, "stuck down: %s", IN[i].name); seen &= ~(1 << i); }
  }
  return seen == 0x3F ? PASS : FAIL;
}

inline Verdict levels() {
  if (!need(ADS7830, "ADS7830")) return FAIL;
  adc(5);                                         // wakes the internal reference up
  if (!wait(20)) return FAIL;
  ESP_LOGI(TAG, "Cover the light sensor (R46) with your finger, then let go");
  float lo = 9, hi = -1, vsys = -1;
  for (int i = 0; i < 12; i++) {
    const float l = adc(5), bat = adc(6), sys = adc(7);
    if (l < 0 || bat < 0 || sys < 0) { ESP_LOGI(TAG, "The ADS7830 stopped answering"); return FAIL; }
    vsys = sys * 2;
    lo = std::fmin(lo, l);
    hi = std::fmax(hi, l);
    ESP_LOGI(TAG, "light %3.0f %%   battery %.2f V   VSYS %.2f V", l / 2.5f * 100, bat * 2, vsys);
    if (!wait(700)) return FAIL;
  }
  const bool v_ok = vsys > 3.0f && vsys < 4.99f, l_ok = hi - lo > 0.12f;
  if (!v_ok) ESP_LOGI(TAG, "VSYS should be 3.0 to 4.9 V: compare with C12 +, check R25 and R26");
  if (!l_ok) ESP_LOGI(TAG, "The light value did not move: not covered? If it was: R46, R47");
  return v_ok && l_ok ? PASS : FAIL;
}

inline Verdict buzzer() {
  ESP_LOGI(TAG, "Three notes, low to high");
  for (float f : {1500.0f, 2500.0f, 4000.0f}) {
    buzz->update_frequency(f);
    buzz->set_level(0.5f);
    const bool go = wait(300);
    buzz->set_level(0);
    if (!go || !wait(100)) break;
  }
  return LOOK;
}

inline Verdict eyes() {
  if (!need(PCA9546, "PCA9546A")) return FAIL;
  int found = 0;
  for (int i = 0; i < 2 && !stop; i++) {
    const uint8_t ch = 1 << i;
    bus->write(PCA9546, &ch, 1);
    const bool ok = present(OLED);
    ESP_LOGI(TAG, "%s eye: %s", i ? "right (J11)" : "left  (J10)", ok ? "found, fully lit for 3 s" : "no answer");
    if (!ok) continue;
    found++;
    const uint8_t on[] = {0x00, 0xAE, 0x8D, 0x14, 0xA5, 0xAF}, off[] = {0x00, 0xA4, 0xAE};
    bus->write(OLED, on, sizeof(on));
    wait(3000);
    bus->write(OLED, off, sizeof(off));
  }
  const uint8_t none = 0;
  bus->write(PCA9546, &none, 1);
  return found == 2 ? LOOK : FAIL;
}

// HC-SR04P: TRIG on XL9535 P05, ECHO on IO4. Returns cm, or -1.
inline float sonar_cm() {
  write8(XL9535, 2, 0xFF);
  write8(XL9535, 2, 0xDF);                        // falling edge: it sends its burst
  uint32_t t0 = micros();
  while (!gpio_get_level(PIN_ECHO)) if (micros() - t0 > 20000) return -1;
  t0 = micros();
  while (gpio_get_level(PIN_ECHO)) if (micros() - t0 > 25000) return -1;
  return (micros() - t0) / 58.0f;
}
inline Verdict sonar() {
  if (!need(XL9535, "XL9535")) return FAIL;
  ESP_LOGI(TAG, "Hold your hand 10 to 50 cm in front of the HC-SR04P");
  write8(XL9535, 2, 0xDF);
  write8(XL9535, 6, 0xDF);                        // P05 output, the rest stay inputs
  int good = 0;
  for (int i = 0; i < 10; i++) {
    if (!wait(400)) break;
    const float cm = sonar_cm();
    if (cm > 0) { good++; ESP_LOGI(TAG, "%.0f cm", cm); } else ESP_LOGI(TAG, "no echo");
  }
  write8(XL9535, 6, 0xFF);
  if (good < 5) ESP_LOGI(TAG, "Check J24: is the module fitted, and is it the 3.3 V type (HC-SR04P)?");
  return good >= 5 ? PASS : FAIL;
}

inline Verdict servos() {
  if (!need(PCA9685, "PCA9685")) return FAIL;
  ESP_LOGI(TAG, "Servos M1 (J20) and M2 (J19): middle, one side, other side, middle");
  pwm_begin();
  for (int us : {1500, 1100, 1900, 1500}) {
    ESP_LOGI(TAG, "%d us", us);
    pwm(14, us * 4096L / 20000);
    pwm(15, us * 4096L / 20000);
    if (!wait(1000)) break;
  }
  pwm_all_off();
  return LOOK;
}

inline Verdict imu() {
  if (!need(IMU, "GY-521")) return FAIL;
  uint8_t who = 0, r[14];
  read_regs(IMU, 0x75, &who, 1);
  ESP_LOGI(TAG, "Chip id 0x%02X%s", who, who == 0x68 ? " (MPU-6050)" : " (a clone or a relative, often fine)");
  write8(IMU, 0x6B, 0x00);                        // wake up
  write8(IMU, 0x1B, 0x00);                        // 250 deg/s
  write8(IMU, 0x1C, 0x00);                        // 2 g
  if (!wait(100)) return FAIL;
  ESP_LOGI(TAG, "Leave it still, then tilt the board");
  int good = 0;
  for (int i = 0; i < 12; i++) {
    if (!read_regs(IMU, 0x3B, r, 14)) { ESP_LOGI(TAG, "read error"); if (!wait(500)) return FAIL; continue; }
    auto s16 = [&r](int k) { return (int16_t) (r[k] << 8 | r[k + 1]); };
    const float ax = s16(0) / 16384.0f, ay = s16(2) / 16384.0f, az = s16(4) / 16384.0f;
    const float g = std::sqrt(ax * ax + ay * ay + az * az);
    if (g > 0.8f && g < 1.2f) good++;
    ESP_LOGI(TAG, "g  x %+.2f  y %+.2f  z %+.2f  (total %.2f)   turning  x %+4.0f  y %+4.0f  z %+4.0f deg/s", ax, ay, az, g,
             s16(8) / 131.0f, s16(10) / 131.0f, s16(12) / 131.0f);
    if (!wait(500)) return FAIL;
  }
  if (good < 8) ESP_LOGI(TAG, "The total should stay near 1.00 when the board is still");
  return good >= 8 ? PASS : FAIL;
}

// ------------------------------------------------------------------ NeoPixels (drawn by the light effect)
static const uint32_t NEO_STEP = 250;             // ms per LED in the count
static const uint32_t NEO_COUNT = 24 * NEO_STEP + 1000, NEO_TOTAL = NEO_COUNT + 3 * 1200 + 4000;
inline void neo_frame(esphome::light::AddressableLight &it) {
  const uint8_t v = 50;                           // about 7 mA per white LED, 170 mA for all 24
  const uint32_t t = millis() - async_t0;
  const Color red(v, 0, 0), green(0, v, 0), blue(0, 0, v), white(v, v, v), dark(0, 0, 0);
  const Color ring[4] = {red, green, blue, Color(v, v, 0)};
  for (int i = 0; i < it.size(); i++) {
    if (async_key != 'n' || t >= NEO_TOTAL) it[i] = dark;
    else if (t < NEO_COUNT) it[i] = i <= (int) (t / NEO_STEP) ? white : dark;
    else if (t < NEO_COUNT + 1200) it[i] = red;
    else if (t < NEO_COUNT + 2400) it[i] = green;
    else if (t < NEO_COUNT + 3600) it[i] = blue;
    else it[i] = ring[(i / 6) % 4];
  }
}

// ------------------------------------------------------------------ main
inline void ready() { ESP_LOGI(TAG, "READY neo board test 1"); }

inline void begin(esphome::i2c::I2CBus *b, esphome::output::FloatOutput *z) {
  bus = b;
  buzz = z;
  pwm_all_off();                                  // the PCA9685 keeps its outputs when only the ESP32 restarts
  gpio_reset_pin(PIN_ECHO);
  gpio_set_direction(PIN_ECHO, GPIO_MODE_INPUT);
  ESP_LOGI(TAG, "BOOT");
  ready();
}

inline void async_done(Verdict v) {
  const char k = async_key;
  async_key = 0;
  done(k, v);
  stop = false;
}

// Call often. Runs a test when a key arrives (this blocks until it ends).
inline void tick() {
  const char k = read_key();
  if (k == 0) return;
  if (async_key != 0) {                           // n, f or c is running: only 'x' counts
    if (k == 'x') stop = true;
    return;
  }
  stop = false;
  Verdict v;
  switch (k) {
    case 'h': ready(); return;
    case 's': v = scan(); break;
    case '1': case '2': case '3': case '4': v = motor(k - '1'); break;
    case 'b': v = buttons(); break;
    case 'l': v = levels(); break;
    case 'z': v = buzzer(); break;
    case 'e': v = eyes(); break;
    case 'd': v = sonar(); break;
    case 'v': v = servos(); break;
    case 'i': v = imu(); break;
    case 'n': case 'f': case 'c':
      async_key = k;
      async_t0 = millis();
      return;
    default: return;
  }
  done(k, v);
  stop = false;
}

}  // namespace board_test

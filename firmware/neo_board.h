// neo_board.h - hardware layer of the 4WD camera robot neo.
//
//   PCA9685 (U8, 0x40)   4 motors (L9110S) and 4 servos
//   XL9535  (U9, 0x20)   bumpers, buttons, power button and power hold, HC-SR04P trigger
//   ADS7830 (U7, 0x48)   battery, system voltage, light sensor
//   PCA9546A (U12, 0x71) I2C switch in front of the two OLED eyes
//   GY-521  (J12, 0x68)  gyro + accelerometer (optional)
//   HC-SR04P (J24)       distance (optional; the VL53L0X is handled by ESPHome)
//
// Every chip may be missing: the board can be tried while it is being soldered. A chip that
// does not answer is looked for again every 3 s, so nothing here needs a restart.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

#include "driver/gpio.h"
#include "soc/gpio_sig_map.h"
#include "soc/gpio_struct.h"
#include "esphome/components/i2c/i2c_bus.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace neo {

using esphome::delay;
using esphome::delayMicroseconds;
using esphome::micros;
using esphome::millis;
using esphome::i2c::ERROR_OK;
using esphome::i2c::I2CBus;

static const uint8_t A_IO = 0x20, A_PWM = 0x40, A_ADC = 0x48, A_IMU = 0x68, A_MUX = 0x71;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// ------------------------------------------------------------------ the OLED side of the I2C switch
// Only selects a channel when it changes (ESPHome's own driver opens and closes it around every
// write, which doubles the time to draw an eye). Nothing else on the bus uses address 0x3C, so a
// channel may stay open.
class MuxBus : public I2CBus {
 public:
  MuxBus(I2CBus *parent, uint8_t channel) : parent_(parent), mask_(1 << channel) {}
  esphome::i2c::ErrorCode write_readv(uint8_t address, const uint8_t *w, size_t wn, uint8_t *r, size_t rn) override {
    if (open_ != mask_) {
      const auto err = parent_->write(A_MUX, &mask_, 1);
      if (err != ERROR_OK) return err;
      open_ = mask_;
    }
    const auto err = parent_->write_readv(address, w, wn, r, rn);
    if (err != ERROR_OK) open_ = 0;              // select again next time
    return err;
  }

 protected:
  static inline uint8_t open_ = 0;
  I2CBus *parent_;
  uint8_t mask_;
};

// ------------------------------------------------------------------ inputs (XL9535 bit numbers, pressed = 0)
enum Input : uint8_t { B_REAR_LEFT = 1, B_POWER = 2, B_REAR_RIGHT = 3, B_USER1 = 4, B_USER2 = 12, B_FRONT_LEFT = 14, B_FRONT_RIGHT = 15 };
static const uint8_t P_TRIG = 5, P_HOLD = 7;     // outputs on port 0

enum Wheel : uint8_t { FL = 0, FR, RL, RR };

class Board {
 public:
  bool has_io = false, has_pwm = false, has_adc = false, has_mux = false, has_imu = false;
  const char *bus_fault = nullptr;               // what is wrong with the I2C wires themselves, nullptr = fine

  // ---- battery
  float v_bat = NAN, v_sys = NAN;                // filtered volts
  float light = NAN;                             // 0 dark .. 100 bright
  bool on_usb = false;

  // ---- power button
  bool soft_power = false;                       // SW2 fitted: the firmware holds the power on

  // ---- motion sensor. Yaw does not depend on how the module is mounted: the turning rate is
  // projected on the direction of gravity. Positive = turning left (anticlockwise from above).
  float yaw = 0, yaw_rate = 0;                   // degrees, degrees/s
  float tilt = 0;                                // degrees away from the position at power-on
  float jerk = 0;                                // |acceleration| - 1 g
  float accel_g = 1;                             // |acceleration| in g (1 = lying still)
  bool imu_ready = false;                        // calibrated (robot stood still for 1 s)

  // ---- HC-SR04P
  float sonar_cm = NAN;
  bool sonar_seen = false;

  void begin(I2CBus *bus) {
    bus_ = bus;
    // Motors first: the PCA9685 keeps its outputs when only the ESP32 restarted
    write8_(A_PWM, 0xFD, 0x10);
    find_io_();
    has_mux = there_(A_MUX);
    find_pwm_();
    find_adc_();
    find_imu_();
    last_find_ = millis();
  }

  // Look again for whatever is missing. One chip per call, so the loop is never held up.
  void find_missing(uint32_t now) {
    if (now - last_find_ < (bus_error_ ? 10000 : 600)) return;
    last_find_ = now;
    if (has_io && has_pwm && has_adc && has_imu && has_mux) { bus_fault = nullptr; bus_error_ = false; return; }
    if (!wires_ok_()) return;
    switch (find_step_++ % 5) {
      case 0: if (!has_io) find_io_(); break;
      case 1: if (!has_pwm) find_pwm_(); break;
      case 2: if (!has_adc) find_adc_(); break;
      case 3: if (!has_imu) find_imu_(); break;
      case 4: has_mux = there_(A_MUX); break;
    }
  }

  // ---------------------------------------------------------------- inputs and power
  bool pressed(Input b) const { return has_io && !(in_ >> b & 1); }
  bool front_hit() const { return pressed(B_FRONT_LEFT) || pressed(B_FRONT_RIGHT); }
  bool rear_hit() const { return pressed(B_REAR_LEFT) || pressed(B_REAR_RIGHT); }

  void read_inputs() {
    if (!has_io) { in_ = 0xFFFF; return; }
    uint8_t r[2];
    if (!read_(A_IO, 0x00, r, 2)) { has_io = false; in_ = 0xFFFF; ESP_LOGW("board", "XL9535 lost"); return; }
    in_ = r[0] | (r[1] << 8);
  }

  // Let go of the power. With SW2 the board goes off when the button is released.
  void power_off() {
    all_pwm_off();
    out0_ &= ~(1 << P_HOLD);
    write8_(A_IO, 0x02, out0_);
  }

  // ---------------------------------------------------------------- motors and servos
  // One PWM frequency for all 16 channels: servos need 50 Hz, motors run smoother and quieter fast.
  void servo_mode(bool on) {
    if (on == servo_mode_ && pwm_set_) return;
    servo_mode_ = on;
    pwm_set_ = false;
    setup_pwm_();
  }
  bool servos_on() const { return servo_mode_; }

  // v: -1 back .. 1 forward, already limited and corrected
  void wheel(Wheel w, float v) {
    // PCA9685 channels by real position. The M_FL / M_FR net names on the schematic are swapped
    // left to right: this follows the J numbers (J8 FL, J6 FR, J17 RL, J15 RR).
    static const uint8_t CH[4][2] = {{3, 2}, {1, 0}, {4, 5}, {6, 7}};
    const uint16_t d = (uint16_t) (clampf(fabsf(v), 0, 1) * 4096);
    // the input that goes low first, so both are never high by accident (that would be a brake)
    if (v >= 0) { pwm_(CH[w][1], 0); pwm_(CH[w][0], d); }
    else { pwm_(CH[w][0], 0); pwm_(CH[w][1], d); }
  }
  void brake() { for (uint8_t c = 0; c < 8; c++) pwm_(c, 4096); }
  void coast() { for (uint8_t c = 0; c < 8; c++) pwm_(c, 0); }

  // channel 12..15, us = 0 lets the servo go limp
  void servo(uint8_t ch, int us) {
    if (!servo_mode_) us = 0;
    pwm_(ch, us == 0 ? 0 : (uint16_t) (clampf(us, 500, 2500) * 4096.0f / 20000.0f));
  }
  void all_pwm_off() {
    write8_(A_PWM, 0xFD, 0x10);
    memset(duty_, 0, sizeof(duty_));
  }

  // ---------------------------------------------------------------- voltages and light, one channel per call
  void read_adc() {
    if (!has_adc) { v_bat = v_sys = light = NAN; return; }
    static const uint8_t CH[3] = {7, 6, 5};
    // The answer belongs to the channel asked for in the previous call: no waiting here
    uint8_t v;
    if (!bus_ok_(bus_->read(A_ADC, &v, 1))) { has_adc = false; ESP_LOGW("board", "ADS7830 lost"); return; }
    const float x = v * 2.5f / 255;              // internal 2.5 V reference
    if (adc_skip_ > 0) adc_skip_--;              // the reference is still starting
    else if (adc_i_ == 0) smooth_(v_sys, x * 2, 0.15f);
    else if (adc_i_ == 1) smooth_(v_bat, x * 2, 0.15f);
    else smooth_(light, x / 2.5f * 100, 0.75f);
    adc_i_ = (adc_i_ + 1) % 3;
    ask_adc_(CH[adc_i_]);
    // USB comes in through a diode at about 4.4 V, above any battery
    on_usb = v_sys > 4.32f || (v_sys > 3.5f && v_bat > 2.5f && v_sys - v_bat > 0.2f);
  }

  // Resting Li-ion voltage -> charge
  static int percent(float v) {
    static const float V[] = {3.30f, 3.50f, 3.60f, 3.68f, 3.74f, 3.80f, 3.87f, 3.95f, 4.03f, 4.10f, 4.18f};
    if (!(v > V[0])) return 0;
    for (int i = 1; i < 11; i++)
      if (v < V[i]) return (int) (10 * (i - 1) + 10 * (v - V[i - 1]) / (V[i] - V[i - 1]));
    return 100;
  }

  // ---------------------------------------------------------------- gyro and accelerometer
  void read_imu(bool standing) {
    if (!has_imu) { imu_ready = false; yaw_rate = tilt = jerk = 0; return; }
    uint8_t r[14];
    if (!read_(A_IMU, 0x3B, r, 14)) { has_imu = false; ESP_LOGW("board", "Motion sensor lost"); return; }
    const uint32_t now = micros();
    const float dt = clampf((now - imu_us_) * 1e-6f, 0, 0.3f);
    imu_us_ = now;
    float a[3], g[3];
    for (int i = 0; i < 3; i++) {
      a[i] = (int16_t) (r[2 * i] << 8 | r[2 * i + 1]) / 8192.0f;           // 4 g range
      g[i] = (int16_t) (r[8 + 2 * i] << 8 | r[9 + 2 * i]) / 65.5f;         // 500 deg/s range
    }
    const float len = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    jerk = fabsf(len - 1);
    accel_g = len;
    if (len < 0.2f) return;
    // where is up? (slow filter, so bumps do not count)
    const float k = imu_ready ? 0.05f : 0.3f;
    for (int i = 0; i < 3; i++) up_[i] += (a[i] / len - up_[i]) * k;
    // calibrate the zero of the gyro whenever the robot stands still for a second
    const float moving = fabsf(g[0] - last_g_[0]) + fabsf(g[1] - last_g_[1]) + fabsf(g[2] - last_g_[2]);
    memcpy(last_g_, g, sizeof(g));
    if (standing && moving < 3 && jerk < 0.1f && fabsf(g[0]) + fabsf(g[1]) + fabsf(g[2]) < 45) {
      for (int i = 0; i < 3; i++) sum_[i] += g[i];
      if (++still_ >= 40) {
        for (int i = 0; i < 3; i++) { zero_[i] = sum_[i] / still_; sum_[i] = 0; }
        still_ = 0;
        if (!imu_ready) { memcpy(home_, up_, sizeof(up_)); imu_ready = true; ESP_LOGI("board", "Gyro ready"); }
      }
    } else {
      still_ = 0;
      sum_[0] = sum_[1] = sum_[2] = 0;
    }
    if (!imu_ready) return;
    const float n = sqrtf(up_[0] * up_[0] + up_[1] * up_[1] + up_[2] * up_[2]) + 1e-6f;
    float rate = 0, dot = 0, hn = 0;
    for (int i = 0; i < 3; i++) {
      rate += (g[i] - zero_[i]) * up_[i] / n;
      dot += up_[i] * home_[i];
      hn += home_[i] * home_[i];
    }
    yaw_rate = fabsf(rate) < 0.4f ? 0 : rate;
    yaw += yaw_rate * dt;
    tilt = acosf(clampf(dot / (n * sqrtf(hn) + 1e-6f), -1, 1)) * 57.2958f;
  }

  // Where "up" is, in the module's own axes (slow filter, length about 1). The apps turn it into pitch and roll.
  float up(int i) const { return up_[i]; }
  float home(int i) const { return home_[i]; }   // up_ when the robot stood level at the start

  // ---------------------------------------------------------------- HC-SR04P: TRIG on XL9535 P05, ECHO on IO4
  // Waits for the echo, at most 14 ms (about 2 m).
  void read_sonar(uint32_t now) {
    if (!has_io) { sonar_cm = NAN; return; }
    if (!sonar_seen && now < sonar_retry_) return;
    write8_(A_IO, 0x02, out0_ | (1 << P_TRIG));
    write8_(A_IO, 0x02, out0_);                  // falling edge: it sends its burst
    const uint32_t us = echo_us_();
    if (us > 0) {
      sonar_miss_ = 0;
      sonar_seen = true;
      const float cm = us / 58.0f;
      sonar_cm = cm < 200 ? cm : NAN;
      return;
    }
    sonar_cm = NAN;
    if (++sonar_miss_ >= 20) {                   // nothing fitted: try again only now and then
      sonar_miss_ = 17;
      sonar_seen = false;
      sonar_retry_ = now + 10000;
    }
  }

 protected:
  static bool bus_ok_(esphome::i2c::ErrorCode e) { return e == ERROR_OK; }
  bool there_(uint8_t a) {
    const uint32_t t0 = millis();
    const auto err = bus_->write(a, nullptr, 0);
    // A missing chip says no within 1 ms. A blocked bus takes 100 ms ("I2C software timeout" in the log),
    // but ESPHome reports it as "not acknowledged" too: tell them apart by the time. Then ask less often.
    if (err != ERROR_OK && (err != esphome::i2c::ERROR_NOT_ACKNOWLEDGED || millis() - t0 > 40)) {
      bus_error_ = true;
      if (bus_fault == nullptr) bus_fault = "I2C bus blocked: check R3, R4 and shorts on IO14 / IO15";
    } else {
      bus_error_ = false;
      bus_fault = nullptr;
    }
    return err == ERROR_OK;
  }
  // Both wires rest at 3.3 V. One that stays low has a short, or a chip without power pulls it down:
  // then no chip can answer, and asking would only fill the log with "I2C software timeout".
  bool wires_ok_() {
    bool sda = false, scl = false;
    for (int i = 0; i < 20 && !(sda && scl); i++) {
      sda |= gpio_get_level(GPIO_NUM_14) != 0;
      scl |= gpio_get_level(GPIO_NUM_15) != 0;
      if (!(sda && scl)) delayMicroseconds(10);
    }
    const char *f = nullptr;
    if (sda && scl) {
      // Are the 4.7k pull-ups there? The ESP32's own weak pull-up (45k) hides that they are missing, but it is
      // too weak for data. Swap it for a weak pull-down for a moment: only a real pull-up holds the wire high.
      sda = pulled_up_(GPIO_NUM_14);
      scl = pulled_up_(GPIO_NUM_15);
      if (sda && scl) {
        f = has_io || has_pwm || has_adc || has_imu || has_mux ? nullptr : joined_();   // a chip answers: wires fine
        if (f == nullptr) {
          if (!bus_error_) bus_fault = nullptr;
          return true;
        }
      } else f = !sda && !scl ? "I2C bus: no pull-ups on SDA and SCL, check R3, R4 and their 3.3 V"
        : !sda ? "I2C bus: no pull-up on SDA (IO14), check R3" : "I2C bus: no pull-up on SCL (IO15), check R4";
    } else f = !sda && !scl ? "I2C bus: SDA (IO14) and SCL (IO15) are both stuck at 0 V"
                  : !sda ? "I2C bus: SDA (IO14) is stuck at 0 V" : "I2C bus: SCL (IO15) is stuck at 0 V";
    if (f != bus_fault) ESP_LOGW("board", "%s", f);
    bus_fault = f;
    bus_error_ = false;
    return false;
  }
  // Both wires rest high, but can they go low? On every chip SDA is next to the 3.3 V pin, SCL next to SDA: a solder
  // bridge there looks fine with a multimeter on volts. Pull one wire low for 3 us and look at both.
  static const char *joined_() {
    bool sda, scl, scl_low, sda_low;                // *_low: does the other wire follow?
    pull_low_(GPIO_NUM_14, GPIO_NUM_15, sda, scl_low);
    pull_low_(GPIO_NUM_15, GPIO_NUM_14, scl, sda_low);
    if (sda && scl) return "I2C bus: SDA and SCL are both stuck at 3.3 V, look for solder bridges";
    if (sda) return "I2C bus: SDA (IO14) is stuck at 3.3 V, bridged to the supply pin next to it?";
    if (scl) return "I2C bus: SCL (IO15) is stuck at 3.3 V, look for a solder bridge";
    if (!scl_low && !sda_low) return "I2C bus: SDA and SCL are joined, look for a solder bridge";
    return nullptr;
  }
  // The I2C driver keeps the pin: it is only taken over for a moment, then given back as it was.
  static void pull_low_(gpio_num_t pin, gpio_num_t other, bool &own_level, bool &other_level) {
    const uint32_t route = GPIO.func_out_sel_cfg[pin].val;
    gpio_set_level(pin, 0);
    GPIO.func_out_sel_cfg[pin].val = SIG_GPIO_OUT_IDX | (1 << 10);   // the plain output instead of the I2C signal
    delayMicroseconds(3);
    own_level = gpio_get_level(pin) != 0;
    other_level = gpio_get_level(other) != 0;
    GPIO.func_out_sel_cfg[pin].val = route;
    gpio_set_level(pin, 1);
    delayMicroseconds(10);
  }
  static bool pulled_up_(gpio_num_t pin) {
    gpio_set_pull_mode(pin, GPIO_PULLDOWN_ONLY);
    delayMicroseconds(60);
    const bool high = gpio_get_level(pin) != 0;
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
    delayMicroseconds(60);
    return high;
  }
  bool write8_(uint8_t a, uint8_t reg, uint8_t v) {
    const uint8_t b[2] = {reg, v};
    return bus_ok_(bus_->write(a, b, 2));
  }
  bool read_(uint8_t a, uint8_t reg, uint8_t *buf, size_t n) { return bus_ok_(bus_->write_readv(a, &reg, 1, buf, n)); }
  static void smooth_(float &s, float x, float k) { s = std::isnan(s) ? x : s + (x - s) * k; }

  void find_io_() {
    uint8_t in0, out0, cfg0;
    if (!read_(A_IO, 0x00, &in0, 1) || !read_(A_IO, 0x02, &out0, 1) || !read_(A_IO, 0x06, &cfg0, 1)) return;
    // Soft power (SW2) or slide switch (SW3)? With SW2 the button is still held while the robot
    // starts, or the hold is already on because only the ESP32 restarted. With SW3 the hold must
    // stay off: it would keep the robot on after the switch is turned off.
    const bool holding = !(cfg0 >> P_HOLD & 1) && (out0 >> P_HOLD & 1);
    const bool button = !(in0 >> B_POWER & 1);
    if (!found_once_) soft_power = holding || button;
    found_once_ = true;
    out0_ = 0xFF & ~(1 << P_TRIG) & ~(1 << P_HOLD);
    if (soft_power) out0_ |= 1 << P_HOLD;
    write8_(A_IO, 0x02, out0_);                  // levels first, then make them outputs
    uint8_t cfg = 0xFF & ~(1 << P_TRIG);
    if (soft_power) cfg &= ~(1 << P_HOLD);
    has_io = write8_(A_IO, 0x06, cfg) && write8_(A_IO, 0x07, 0xFF);
    in_ = 0xFFFF;
    ESP_LOGI("board", "XL9535 found, power: %s", soft_power ? "push button (held by the firmware)" : "slide switch");
  }

  void find_pwm_() {
    if (!there_(A_PWM)) return;
    has_pwm = true;
    pwm_set_ = false;
    setup_pwm_();
    ESP_LOGI("board", "PCA9685 found");
  }
  void setup_pwm_() {
    if (!has_pwm) return;
    write8_(A_PWM, 0x00, 0x30);                  // sleep: the frequency can only change now
    write8_(A_PWM, 0xFE, servo_mode_ ? 121 : 3); // 50 Hz or 1526 Hz
    write8_(A_PWM, 0x01, 0x04);                  // push-pull
    all_pwm_off();
    has_pwm = write8_(A_PWM, 0x00, 0x20);        // run, register auto-increment
    delay(1);
    pwm_set_ = true;
  }
  void pwm_(uint8_t ch, uint16_t d) {
    if (!has_pwm || duty_[ch] == d) return;
    uint8_t b[5] = {(uint8_t) (0x06 + 4 * ch), 0, 0, 0, 0};
    if (d >= 4096) b[2] = 0x10;                  // fully on
    else if (d == 0) b[4] = 0x10;                // fully off
    else { b[3] = d & 0xFF; b[4] = d >> 8; }
    if (bus_ok_(bus_->write(A_PWM, b, 5))) duty_[ch] = d;
    else { has_pwm = false; ESP_LOGW("board", "PCA9685 lost"); }
  }

  void find_adc_() {
    if (!there_(A_ADC)) return;
    has_adc = true;
    adc_i_ = 0;
    adc_skip_ = 3;
    ask_adc_(7);
    ESP_LOGI("board", "ADS7830 found");
  }
  void ask_adc_(uint8_t ch) {
    const uint8_t cmd = 0x8C | ((((ch & 1) << 2) | (ch >> 1)) << 4);
    bus_->write(A_ADC, &cmd, 1);
  }

  void find_imu_() {
    if (!there_(A_IMU)) return;
    has_imu = write8_(A_IMU, 0x6B, 0x01) &&      // awake, clock from the gyro
              write8_(A_IMU, 0x1A, 0x03) &&      // 44 Hz low-pass
              write8_(A_IMU, 0x1B, 0x08) &&      // 500 deg/s
              write8_(A_IMU, 0x1C, 0x08);        // 4 g
    imu_ready = false;
    still_ = 0;
    imu_us_ = micros();
    if (has_imu) ESP_LOGI("board", "Motion sensor found: keep the robot still for a second");
  }

  static uint32_t echo_us_() {
    uint32_t t0 = micros();
    while (!gpio_get_level(GPIO_NUM_4)) if (micros() - t0 > 2500) return 0;   // the echo starts within 1 ms
    t0 = micros();
    while (gpio_get_level(GPIO_NUM_4)) if (micros() - t0 > 11600) return 11600;  // further than 2 m
    return micros() - t0;
  }

  I2CBus *bus_ = nullptr;
  uint32_t last_find_ = 0;
  bool bus_error_ = false;
  uint8_t find_step_ = 0;
  uint16_t in_ = 0xFFFF;
  uint8_t out0_ = 0xFF;
  bool found_once_ = false;
  bool servo_mode_ = false, pwm_set_ = false;
  uint16_t duty_[16] = {};
  uint8_t adc_i_ = 0, adc_skip_ = 0;
  uint32_t imu_us_ = 0;
  float up_[3] = {}, home_[3] = {}, zero_[3] = {}, sum_[3] = {}, last_g_[3] = {};
  int still_ = 0;
  uint8_t sonar_miss_ = 0;
  uint32_t sonar_retry_ = 0;
};

}  // namespace neo

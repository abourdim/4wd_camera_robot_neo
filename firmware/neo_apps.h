// neo_apps.h - the 35 apps of the Apps page, for workshops with 14-year-olds.
//
// The page (neo_apps_page.h, in French, English and Arabic) is served at http://neo-robot.local/neo/
// and opens with the "Apps" button of the robot's web page. One app runs at a time; it runs inside
// robot.tick() (every 20 ms) and drives the wheels, the NeoPixels, the screens and the buzzer through the
// robot's app_* fields. The demos of neo_robot.h stay as they are: starting one ends the app.
//
//   /neo/            the page                 /neo/state        values, 4 times a second (JSON)
//   /neo/app?id=     choose an app            /neo/cmd?k=&v=    a button or slider of the app
//   /neo/drive?x=&y= joystick, -1 .. 1        /neo/stop         emergency stop   /neo/clear   release it
//   /neo/log         the app's table (CSV)    /neo/photo?i=     a photo of the guard or the timelapse
//   video: http://neo-robot.local:8080 (one viewer at a time), picture now: :8081
//
// The web server runs in its own task: what it receives goes through a queue (lock_), and the loop
// answers with a JSON string it rebuilds every 100 ms.
//
// Not yet tried on a real robot. To check on the first one: IMU_FWD / IMU_LEFT / IMU_UP below (pitch
// and roll), and that the XL9535 interrupt reaches IO13 (reaction time of the emergency stop app).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "lwip/sockets.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/core/application.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"
#include "neo_apps_page.h"
#include "neo_ui.h"

namespace neo::apps {

using esphome::millis;
using esphome::web_server_idf::AsyncWebHandler;
using esphome::web_server_idf::AsyncWebServerRequest;
using lights::Rgb;

// How the GY-521 is mounted. "Up" is measured when the robot starts standing level, so the module may lie flat or
// stand on edge. "Forward" is a guess (TO CHECK on the first robot): the sensor axis IMU_X, or IMU_Z if X points up.
// If the inclinometer shows a negative angle with the nose up, set IMU_FLIP to -1.
static const int IMU_X = 0, IMU_Z = 2, IMU_FLIP = 1;
enum Axis { IMU_FWD, IMU_LEFT, IMU_UP };            // axes of the robot, for up()
static const gpio_num_t PIN_IO_INT = GPIO_NUM_13;   // XL9535 interrupt (any input changed)

static std::recursive_mutex lock_;
inline float wrap180(float a) { a = fmodf(a + 180, 360); if (a < 0) a += 360; return a - 180; }

// ------------------------------------------------------------------ small JSON writer
struct Json {
  std::string s = "{";
  bool first = true;
  Json &key(const char *k) { if (!first) s += ','; first = false; s += '"'; s += k; s += "\":"; return *this; }
  Json &num(const char *k, float v, int d = 1) {
    key(k);
    if (std::isnan(v) || std::isinf(v)) { s += "null"; return *this; }
    char b[24];
    snprintf(b, sizeof(b), "%.*f", d, v);
    s += b;
    return *this;
  }
  Json &integer(const char *k, long v) { key(k); s += std::to_string(v); return *this; }
  Json &boolean(const char *k, bool v) { key(k); s += v ? "true" : "false"; return *this; }
  Json &str(const char *k, const std::string &v) {
    key(k);
    s += '"';
    for (char c : v) { if (c == '"' || c == '\\') s += '\\'; if ((unsigned char) c >= 32) s += c; }
    s += '"';
    return *this;
  }
  Json &raw(const char *k, const std::string &v) { key(k); s += v; return *this; }
  std::string done() const { return s + "}"; }
};

// ------------------------------------------------------------------ the app's table (CSV on the page)
// Up to 1200 rows of 4 numbers, in PSRAM. When full, the oldest row goes (a rolling chart).
struct Log {
  static const int MAX_ROWS = 1200;
  float *d = nullptr;
  int cols = 1, cap = 0, n = 0, start = 0;
  std::string head = "t";
  void begin(const char *h, int c, int capacity) {
    std::lock_guard<std::recursive_mutex> g(lock_);
    if (d == nullptr) d = (float *) heap_caps_malloc(MAX_ROWS * 4 * sizeof(float), MALLOC_CAP_SPIRAM);
    head = h; cols = c; cap = std::min(capacity, (int) MAX_ROWS); n = start = 0;
  }
  void clear() { std::lock_guard<std::recursive_mutex> g(lock_); n = start = 0; }
  void add(float a, float b = 0, float c = 0, float e = 0) {
    std::lock_guard<std::recursive_mutex> g(lock_);
    if (d == nullptr || cap == 0) return;
    int i;
    if (n < cap) i = (start + n++) % cap;
    else { i = start; start = (start + 1) % cap; }
    float *r = d + i * 4;
    r[0] = a; r[1] = b; r[2] = c; r[3] = e;
  }
  int size() const { return n; }
  float get(int i, int c) const { return d[((start + i) % cap) * 4 + c]; }
  // The table as text, in PSRAM (up to 70 kB: too much for the internal memory). Free it with heap_caps_free.
  // The rows are copied first, so the robot's loop never waits for the slow part.
  char *csv(size_t &len) const {
    len = 0;
    float *rows = nullptr;
    int nr = 0, nc = 1;
    std::string h;
    {
      std::lock_guard<std::recursive_mutex> g(lock_);
      nr = n; nc = cols; h = head;
      if (nr > 0) rows = (float *) heap_caps_malloc(nr * nc * sizeof(float), MALLOC_CAP_SPIRAM);
      if (rows == nullptr) nr = 0;
      for (int i = 0; i < nr; i++) for (int c = 0; c < nc; c++) rows[i * nc + c] = get(i, c);
    }
    const size_t cap = h.size() + 2 + (size_t) nr * nc * 14;   // -1.23456e-05 and a comma
    char *out = (char *) heap_caps_malloc(cap, MALLOC_CAP_SPIRAM);
    if (out != nullptr) {
      len = snprintf(out, cap, "%s\n", h.c_str());
      for (int i = 0; i < nr * nc; i++) len += snprintf(out + len, cap - len, "%.6g%c", rows[i], (i + 1) % nc ? ',' : '\n');
    }
    if (rows != nullptr) heap_caps_free(rows);
    return out;
  }
};
static Log tab;

// ------------------------------------------------------------------ photos (guard, timelapse), in PSRAM
struct Photo { uint8_t *buf; size_t len; };
static std::vector<Photo> photos;
static const size_t MAX_PHOTOS = 20;
static bool photo_wanted = false;                 // keep the next camera frame
static uint32_t photo_ms = 0;                     // when the last one was kept
inline void photos_clear() {
  std::lock_guard<std::recursive_mutex> g(lock_);
  for (auto &p : photos) heap_caps_free(p.buf);
  photos.clear();
}
inline void photo_add(const uint8_t *d, size_t len) {
  std::lock_guard<std::recursive_mutex> g(lock_);
  if (photos.size() >= MAX_PHOTOS) { heap_caps_free(photos.front().buf); photos.erase(photos.begin()); }
  uint8_t *b = (uint8_t *) heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
  if (b == nullptr) return;
  memcpy(b, d, len);
  photos.push_back({b, len});
  photo_ms = millis();
}

// ------------------------------------------------------------------ saved settings
struct Saved { float cmps = 60; float pitch0 = 0, roll0 = 0; };   // speed at 100 %, level zero
static Saved saved;
static esphome::ESPPreferenceObject pref;
inline void save() { pref.save(&saved); }
// The battery test usually ends with the robot off, and the table is lost then: its result stays in flash
struct LastRun { float minutes = -1, volts = 0; };
static LastRun last_run;
static esphome::ESPPreferenceObject run_pref;
inline void save_run(float minutes, float volts) {
  last_run.minutes = minutes;
  last_run.volts = volts;
  run_pref.save(&last_run);
  esphome::global_preferences->sync();
}

// ------------------------------------------------------------------ what the robot measures, for the apps
inline Board &board() { return robot.board; }
inline int dist_mm() { return std::isnan(robot.distance) ? -1 : (int) lroundf(robot.distance * 10); }
inline bool range_ok() { return robot.tof_ok || robot.board.sonar_seen; }
inline const char *range_name() { return cfg.sensor != 2 && robot.tof_ok ? "VL53L0X" : robot.board.sonar_seen ? "HC-SR04P" : "none"; }
inline bool gyro_ok() { return robot.board.imu_ready; }
inline float heading() { return robot.board.yaw; }             // degrees, + = turned left
// Part of gravity along one axis of the robot (level: 0, 0, 1)
inline float up(Axis axis) {
  const Board &b = robot.board;
  float u[3] = {b.home(0), b.home(1), b.home(2)};
  const float n = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
  if (n < 0.1f) { u[0] = u[1] = 0; u[2] = 1; } else for (float &c : u) c /= n;   // not calibrated yet
  const int a = fabsf(u[IMU_X]) < 0.8f ? IMU_X : IMU_Z;
  float f[3] = {0, 0, 0};
  f[a] = IMU_FLIP;
  float dot = f[a] * u[a], fn = 0;
  for (int i = 0; i < 3; i++) { f[i] -= dot * u[i]; fn += f[i] * f[i]; }          // level part of that axis
  for (float &c : f) c /= sqrtf(fn);
  const float l[3] = {u[1] * f[2] - u[2] * f[1], u[2] * f[0] - u[0] * f[2], u[0] * f[1] - u[1] * f[0]};
  const float *v = axis == IMU_UP ? u : axis == IMU_FWD ? f : l;
  return b.up(0) * v[0] + b.up(1) * v[1] + b.up(2) * v[2];
}
inline float pitch() { return atan2f(up(IMU_FWD), up(IMU_UP)) * 57.2958f - saved.pitch0; }   // + = nose up
inline float roll() { return atan2f(up(IMU_LEFT), up(IMU_UP)) * 57.2958f - saved.roll0; }    // + = left side up
inline float battery() { return robot.board.v_bat > 2.5f ? robot.board.v_bat : robot.board.v_sys; }
inline int rssi() {
  if (esphome::wifi::global_wifi_component == nullptr || !esphome::wifi::global_wifi_component->is_connected()) return 0;
  const int r = esphome::wifi::global_wifi_component->wifi_rssi();
  return r < 0 && r > -120 ? r : 0;
}
static uint32_t now_ms = 0;                        // time of this tick
static volatile uint32_t page_ms = 0;              // last request of the Apps page (written by the web server)

// ------------------------------------------------------------------ what the apps do with the robot
inline void drive(float l, float r) { robot.app_l = l; robot.app_r = r; robot.app_wheels = false; }
inline void stop_wheels() { drive(0, 0); }
inline bool joy_active() { return robot.x != 0 || robot.y != 0; }   // the robot zeroes them after 1 s without news
inline void joy_drive(float max) {
  if (!joy_active()) { stop_wheels(); return; }
  const float x = robot.x, y = robot.y;
  float l = y + 0.7f * x, r = y - 0.7f * x;        // x > 0 turns right: left wheels faster
  const float m = std::max(1.0f, std::max(fabsf(l), fabsf(r)));
  drive(l / m * max, r / m * max);
}
inline float cm_per_s(float v) { return saved.cmps * fabsf(v); }   // from the speed test (app 11)

// buzzer: a beep, or a siren that goes on until it is switched off
static float beep_hz = 0;
static uint32_t beep_until = 0;
static bool siren = false;
inline void beep(float hz, uint32_t ms) { beep_hz = hz; beep_until = now_ms + (ms < 25 ? 25 : ms); }

// NeoPixels: the app draws its own (lights) or leaves the robot's car lights
inline void lights_own(bool on) { robot.app_lights = on; }
inline void px_clear() { for (auto &p : lights::app_px) p = lights::BLACK; }
inline void px_all(Rgb c) { for (auto &p : lights::app_px) p = c; }
inline void px(int ring, int spot, Rgb c) { lights::app_px[lights::px(ring, spot)] = c; }
inline void px_ring(int ring, Rgb c) { for (int s = 0; s < 6; s++) px(ring, s, c); }
inline void px_fronts(Rgb c) { px(lights::R_FL, lights::FRONT, c); px(lights::R_FR, lights::FRONT, c); }
inline void px_centres(Rgb c) { for (int r = 0; r < 4; r++) px(r, lights::CENTRE, c); }

// screens. "main" is the one on the left when you look at the robot.
using ui::Panel;
inline Panel &main_panel() { return ui::panel[0]; }
inline Panel &side_panel() { return ui::panel[1]; }
inline std::string fmt(const char *f, float v) { char b[32]; snprintf(b, sizeof(b), f, v); return b; }
inline void show_eyes(int mood = eyes::NORMAL) { ui::app_screen = false; robot.app_mood = mood; }
inline void show_text(Panel &p, const std::string &a, const std::string &b = "", const std::string &c = "", const std::string &d = "") {
  ui::app_screen = true; p.kind = Panel::TEXT; p.line[0] = a; p.line[1] = b; p.line[2] = c; p.line[3] = d;
}
inline void show_big(Panel &p, const std::string &big, const std::string &caption) {
  ui::app_screen = true; p.kind = Panel::BIG; p.big = big; p.caption = caption;
}
inline void show_panel_eyes(Panel &p, int mood) { ui::app_screen = true; p.kind = Panel::EYES; robot.app_mood = mood; }
inline std::string mm_text(int mm) { return mm < 0 ? std::string("--") : std::to_string(mm); }

// emergency stop, kept until "Release" (page) or the app is left
static std::string es;                             // cause: phone, bumper, tilt, button, lift, battery; empty = free
static int64_t es_us = 0;
static bool bumper_latch = true;                   // a bumper hit in the direction of travel stops the app
static volatile int64_t io_irq_us = 0;             // last XL9535 interrupt
static int64_t cmd_us = 0;                         // when the page's last command arrived
static const char *note = "";                      // a short message for the page (a key it translates)
inline void estop(const char *why) { if (es.empty()) { es = why; es_us = esp_timer_get_time(); } }

// ------------------------------------------------------------------ gyro helpers
// Keeps the heading with the gyro (P control): err > 0 = the robot turned right, steer left.
struct HeadingHold {
  float target = 0, err = 0;
  void begin() { target = heading(); err = 0; }
  void drive(float speed, float kp = 0.02f, bool on = true) {
    err = wrap180(target - heading());
    const float c = on && gyro_ok() ? clampf(kp * err, -0.4f, 0.4f) : 0;
    apps::drive(speed - c, speed + c);
  }
};
// Turns on the spot by an exact angle (+ = left).
struct Turner {
  float target = 0, start = 0, err = 0, kp = 0.012f;
  bool active = false;
  uint32_t ok_since = 0, began = 0, limit = 0;
  void begin(float delta) { start = heading(); target = start + delta; active = true; ok_since = 0; began = now_ms; limit = 4000 + (uint32_t) (fabsf(delta) * 25); }
  float turned() const { return heading() - start; }
  bool step() {                                    // true when finished
    if (!active) return true;
    err = target - heading();
    if (!gyro_ok() || now_ms - began > limit) { stop_wheels(); active = false; return true; }   // give up
    if (fabsf(err) < 2.5f && fabsf(robot.board.yaw_rate) < 15) {
      stop_wheels();
      if (ok_since == 0) ok_since = now_ms;
      if (now_ms - ok_since > 150) { active = false; return true; }
      return false;
    }
    ok_since = 0;
    float out = clampf(kp * err, -0.6f, 0.6f);
    if (fabsf(out) < 0.32f) out = out < 0 ? -0.32f : 0.32f;   // below this the wheels do not turn
    drive(-out, out);                                          // left turn: left wheels back
    return false;
  }
};

// ------------------------------------------------------------------ the apps
class NeoApp {
 public:
  const char *id;
  bool joy = false, cam = false;
  bool carry = false;                              // made to be carried or tipped: a tilt is no accident
  bool button = false;                             // uses USER2: click()
  bool picture = false;                            // the camera makes the black and white picture (vision::vf_bits)
  explicit NeoApp(const char *i) : id(i) {}
  virtual ~NeoApp() {}
  virtual void start() {}
  virtual void loop() {}
  virtual void stop() {}
  virtual void click() {}                          // USER2, or "click" on the page
  virtual void cmd(const std::string &k, const std::string &v) {}
  virtual void telemetry(Json &j) {}
  virtual bool busy() const { return false; }      // runs on its own: no switching off for "unused"
  virtual bool unattended() const { return false; }  // may turn the wheels while no phone is watching
};
inline float num(const std::string &v) { return strtof(v.c_str(), nullptr); }
inline int inum(const std::string &v) { return (int) lroundf(num(v)); }
inline int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// ---------- home: NEO waits
class Home : public NeoApp {
 public:
  Home() : NeoApp("home") {}
};

// ---------- 1. remote driving with video (the car lights work as usual)
class DriveApp : public NeoApp {
  float max_ = 0.7f;
 public:
  DriveApp() : NeoApp("drive") { joy = true; }
  void loop() override { joy_drive(max_); }
  void cmd(const std::string &k, const std::string &v) override { if (k == "max") max_ = clampf(num(v) / 100, 0.2f, 1); }
  void telemetry(Json &j) override { j.integer("max", lroundf(max_ * 100)); }
};

// ---------- 2. telemetry dashboard
class TelemetryApp : public NeoApp {
  uint32_t t0 = 0, tl = 0;
 public:
  TelemetryApp() : NeoApp("telemetry") { carry = true; }
  void start() override { tab.begin("t,mm,pitch,roll", 4, 600); t0 = now_ms; tl = 0; }
  void loop() override {
    if (now_ms - tl >= 200) { tl = now_ms; tab.add((now_ms - t0) / 1000.0f, dist_mm(), pitch(), roll()); }   // 2 minutes
    show_text(main_panel(), fmt("BAT %.2f V", battery()), fmt("%.0f %%", (float) robot.percent()),
              "DIST " + mm_text(dist_mm()) + " mm", fmt("LIGHT %.0f", robot.board.light));
    show_text(side_panel(), fmt("PITCH %+.1f", pitch()), fmt("ROLL %+.1f", roll()),
              fmt("HEAD %.0f", wrap180(heading())), "WIFI " + std::to_string(rssi()) + " dBm");
  }
  void cmd(const std::string &k, const std::string &) override {
    if (k == "zero") robot.board.yaw = 0;
    if (k == "level") { saved.pitch0 += pitch(); saved.roll0 += roll(); save(); }
    if (k == "clear") { tab.clear(); t0 = now_ms; }
  }
  void telemetry(Json &j) override {
    const float g = robot.board.accel_g;
    j.num("ax", up(IMU_FWD) * g, 2).num("ay", up(IMU_LEFT) * g, 2).num("az", up(IMU_UP) * g, 2);
  }
};

// ---------- 3. status screens
class StatusApp : public NeoApp {
  int page_ = 0;
  bool auto_ = true;
  uint32_t turned_ = 0;
 public:
  StatusApp() : NeoApp("status") { carry = true; }
  void start() override { turned_ = now_ms; }
  void loop() override {
    if (auto_ && now_ms - turned_ > 4000) { page_ = (page_ + 1) % 4; turned_ = now_ms; }
    switch (page_) {
      case 0:
        show_big(main_panel(), fmt("%.0f%%", (float) robot.percent()), "battery");
        show_text(side_panel(), fmt("%.2f V", battery()), robot.board.on_usb ? "on USB" : "on battery", fmt("rail %.2f V", robot.board.v_sys));
        break;
      case 1:
        show_text(main_panel(), "WI-FI", ui::info.ip, esphome::App.get_name() + ".local");
        show_text(side_panel(), "SIGNAL", std::to_string(rssi()) + " dBm", "page: /neo/");
        break;
      case 2:
        show_big(main_panel(), dist_mm() < 0 ? "--" : fmt("%.1f", dist_mm() / 10.0f), "cm");
        show_text(side_panel(), "SENSOR", range_name());
        break;
      default:
        show_text(main_panel(), "NEO", "on for", std::to_string(now_ms / 60000) + " min");
        show_text(side_panel(), "MEMORY", std::to_string(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024) + " kB",
                  "PSRAM " + std::to_string(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024) + " kB");
    }
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "page") { page_ = clampi(inum(v), 0, 3); turned_ = now_ms; }
    if (k == "auto") auto_ = v == "1";
  }
  void telemetry(Json &j) override { j.integer("page", page_).boolean("auto", auto_); }
};

// ---------- 4. car lights: the robot's own automatic lights, with a hazard switch and a ticking turn signal
class LightsApp : public NeoApp {
  bool hazard_ = false, last_blink_ = false;
  std::string st_;
 public:
  LightsApp() : NeoApp("lights") { joy = true; }
  void stop() override { robot.app_hazard = false; }
  void loop() override {
    joy_drive(0.6f);
    robot.app_hazard = hazard_;
    const float fwd = (robot.l + robot.r) / 2;
    const bool moving = !robot.standing(), blink = (now_ms / 320) % 2 == 0;
    const bool left = hazard_ || (robot.x < -0.3f && moving), right = hazard_ || (robot.x > 0.3f && moving);
    if ((left || right) && blink != last_blink_) beep(blink ? 2500 : 1800, 25);
    last_blink_ = blink;
    st_ = std::string(left ? "L" : "") + (right ? "R" : "") + (lights::scene.braking ? "B" : "") + (fwd < -0.05f ? "V" : "");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "head") ask.headlights = v == "1";
    if (k == "hazard") hazard_ = v == "1";
  }
  void telemetry(Json &j) override { j.boolean("head", cfg.headlights).boolean("hazard", hazard_).str("st", st_); }
};

// ---------- 5. emergency stop: drives; a bumper, a button or the phone stops it, and the time is measured
class EstopApp : public NeoApp {
  enum { IDLE, RUN, STOPPED } st_ = IDLE;
  float speed_ = 0.35f, last_ = NAN, best_ = NAN;
  int count_ = 0;
  std::string cause_;
  int64_t phone_us_ = 0;
 public:
  EstopApp() : NeoApp("estop") {}
  void start() override { st_ = IDLE; robot.app_catch_stop = true; lights_own(true); }
  void loop() override {
    if (st_ == RUN) {
      if (robot.app_stop_event || board().pressed(B_USER1) || board().pressed(B_USER2)) estop("button");
      if (!es.empty()) {
        st_ = STOPPED;
        cause_ = es;
        const int64_t from = cause_ == "phone" ? phone_us_ : io_irq_us;
        last_ = (es_us - from) / 1000.0f;
        if (from == 0 || last_ < 0 || last_ > 500) last_ = NAN;   // no interrupt seen (IO13 not wired?)
        if (!std::isnan(last_) && (std::isnan(best_) || last_ < best_)) best_ = last_;
        count_++;
      } else drive(speed_, speed_);
    }
    robot.app_stop_event = false;
    if (st_ != RUN) stop_wheels();
    show_eyes(st_ == STOPPED ? eyes::SURPRISED : st_ == RUN ? eyes::ANGRY : eyes::NORMAL);
    px_all(st_ == STOPPED ? lights::dim(lights::RED, (now_ms / 250) % 2 ? 1 : 0.2f) : st_ == RUN ? lights::dim(lights::GREEN, 0.4f) : lights::BLACK);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "go" && es.empty()) st_ = RUN;
    if (k == "reset") { es.clear(); st_ = IDLE; }
    if (k == "speed") speed_ = clampf(num(v) / 100, 0.2f, 0.8f);
    if (k == "phone") { phone_us_ = cmd_us; estop("phone"); }
  }
  void telemetry(Json &j) override {
    j.str("st", st_ == RUN ? "run" : st_ == STOPPED ? "stopped" : "idle").num("rt", last_, 1).num("best", best_, 1)
     .integer("n", count_).str("cause", cause_).integer("speed", lroundf(speed_ * 100));
  }
};

// ---------- 6. distance sensor test: the last 40 readings, mean, spread, min, max
class DistLab : public NeoApp {
  static const int N = 40;
  int buf_[N], n_ = 0, head_ = 0, seen_ = 0, missing_ = 0;
  uint32_t seq_ = 0;
 public:
  DistLab() : NeoApp("distlab") { carry = true; }
  void start() override { n_ = head_ = seen_ = missing_ = 0; seq_ = robot.range_seq; if (!range_ok()) note = "nosensor"; }
  void loop() override {
    if (robot.range_seq != seq_) {                 // a new reading
      seq_ = robot.range_seq;
      seen_++;
      const int mm = dist_mm();
      if (mm < 0) missing_++;
      else { buf_[head_] = mm; head_ = (head_ + 1) % N; n_ = std::min(n_ + 1, N); }
    }
    show_big(main_panel(), mm_text(dist_mm()), "mm");
    show_text(side_panel(), "SENSOR", range_name(), "mean of", std::to_string(n_) + " readings");
  }
  void cmd(const std::string &k, const std::string &) override { if (k == "reset") n_ = head_ = seen_ = missing_ = 0; }
  void telemetry(Json &j) override {
    float mean = 0, sd = 0;
    int mn = 99999, mx = -1;
    for (int i = 0; i < n_; i++) { mean += buf_[i]; mn = std::min(mn, buf_[i]); mx = std::max(mx, buf_[i]); }
    if (n_) mean /= n_;
    for (int i = 0; i < n_; i++) sd += (buf_[i] - mean) * (buf_[i] - mean);
    if (n_ > 1) sd = sqrtf(sd / (n_ - 1));
    j.integer("n", n_).num("mean", n_ ? mean : NAN, 1).num("sd", n_ > 1 ? sd : NAN, 1).integer("min", n_ ? mn : -1)
     .integer("max", n_ ? mx : -1).integer("lost", seen_ ? lroundf(100.0f * missing_ / seen_) : 0).str("sensor", range_name());
  }
};

// ---------- 7. light logger (the NeoPixels stay off: their light would fall on the sensor)
class LightLog : public NeoApp {
  int every_ = 2;
  uint32_t t0_ = 0, last_ = 0;
 public:
  LightLog() : NeoApp("lightlog") { carry = true; }
  void start() override { tab.begin("t,light", 2, 900); t0_ = now_ms; last_ = 0; lights_own(true); px_clear(); }
  bool busy() const override { return true; }
  void loop() override {
    if (now_ms - last_ >= (uint32_t) every_ * 1000) { last_ = now_ms; tab.add((now_ms - t0_) / 1000.0f, robot.board.light); }
    show_big(main_panel(), std::isnan(robot.board.light) ? "--" : fmt("%.0f", robot.board.light), "light");
    show_text(side_panel(), "LOGGING", std::to_string(tab.size()) + " points", "every", std::to_string(every_) + " s");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "int") every_ = clampi(inum(v), 1, 60);
    if (k == "clear") { tab.clear(); t0_ = now_ms; }
  }
  void telemetry(Json &j) override { j.integer("int", every_).integer("n", tab.size()); }
};

// ---------- 8. inclinometer: a bubble level on the eyes, green when level
class Incline : public NeoApp {
  bool beep_ = true;
  uint32_t tb_ = 0;
  bool level() const { return fabsf(pitch()) < 0.5f && fabsf(roll()) < 0.5f; }
 public:
  Incline() : NeoApp("incline") { carry = true; }
  void start() override { lights_own(true); px_clear(); }
  void loop() override {
    Panel &p = main_panel();
    ui::app_screen = true;
    p.kind = Panel::LEVEL; p.pitch = pitch(); p.roll = roll();
    show_text(side_panel(), "PITCH", fmt("%+.1f deg", pitch()), "ROLL", fmt("%+.1f deg", roll()));
    px_centres(level() ? lights::GREEN : lights::dim(lights::AMBER, 0.5f));
    if (beep_ && level() && now_ms - tb_ > 800) { tb_ = now_ms; beep(2093, 40); }
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "zero") { saved.pitch0 += pitch(); saved.roll0 += roll(); save(); }
    if (k == "beep") beep_ = v == "1";
  }
  void telemetry(Json &j) override { j.boolean("level", level()).boolean("beep", beep_); }
};

// ---------- 9. Wi-Fi signal map: carry NEO from square to square; it measures the router's signal
class WifiMap : public NeoApp {
  float avg_ = 0;
  int samples_ = 0;
  uint32_t t_ = 0;
 public:
  WifiMap() : NeoApp("wifimap") { carry = true; }
  void start() override { tab.begin("cell,rssi", 2, 100); avg_ = 0; samples_ = 0; lights_own(true); px_clear(); }
  void loop() override {
    const int r = rssi();
    if (now_ms - t_ >= 250 && r != 0) {
      t_ = now_ms;
      avg_ = samples_ ? avg_ * 0.85f + r * 0.15f : r;   // about 2 s of memory
      samples_++;
    }
    const float q = clampf((avg_ + 90) / 60, 0, 1);     // -90 dBm = 0, -30 dBm = 1
    show_big(main_panel(), samples_ ? fmt("%.0f", avg_) : "--", "dBm");
    show_text(side_panel(), "SIGNAL", q > 0.66f ? "strong" : q > 0.33f ? "medium" : "weak", std::to_string(tab.size()) + " squares");
    px_centres(samples_ ? Rgb{1 - q, q, 0} : lights::dim(lights::BLUE, 0.3f));
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "mark" && samples_) { tab.add(inum(v), lroundf(avg_)); beep(1500, 60); }
    if (k == "clear") tab.clear();
  }
  void telemetry(Json &j) override { j.num("avg", samples_ ? avg_ : NAN, 1); }
};

// ---------- 10. motor test bench (wheels in the air!)
class MotorBench : public NeoApp {
  int sel_ = 4;                                    // 0..3 one wheel (FL FR RL RR), 4 = all
  enum { IDLE, TEST, RAMP } st_ = IDLE;
  float duty_ = 0, dir_ = 1;
  uint32_t until_ = 0, t0_ = 0, tl_ = 0;
  void halt() { st_ = IDLE; for (auto &w : robot.app_w) w = 0; }
 public:
  MotorBench() : NeoApp("motors") {}
  void start() override { bumper_latch = false; halt(); robot.app_wheels = true; tab.begin("duty,vsys", 2, 400); note = "wheelsup"; lights_own(true); }
  void stop() override { halt(); }
  void loop() override {
    robot.app_wheels = true;
    robot.app_raw = st_ == RAMP;
    if (st_ == TEST) {
      if (now_ms > until_) halt();
      else for (int w = 0; w < 4; w++) robot.app_w[w] = sel_ == 4 || sel_ == w ? 0.6f * dir_ : 0;
    } else if (st_ == RAMP) {
      duty_ = (now_ms - t0_) / 10000.0f;           // 0 -> 100 % in 10 s
      if (duty_ >= 1) halt();
      else {
        for (int w = 0; w < 4; w++) robot.app_w[w] = sel_ == 4 || sel_ == w ? duty_ : 0;
        if (now_ms - tl_ > 100) { tl_ = now_ms; tab.add(duty_ * 100, robot.board.v_sys); }
      }
    }
    static const int RING[4] = {lights::R_FL, lights::R_FR, lights::R_RL, lights::R_RR};
    px_clear();
    for (int w = 0; w < 4; w++)
      if (sel_ == 4 || sel_ == w) px_ring(RING[w], st_ == IDLE ? lights::dim(lights::BLUE, 0.4f) : lights::GREEN);
    static const char *NAMES[5] = {"FRONT LEFT", "FRONT RIGHT", "REAR LEFT", "REAR RIGHT", "ALL FOUR"};
    show_text(main_panel(), "MOTOR BENCH", NAMES[sel_], st_ == RAMP ? fmt("ramp %.0f %%", duty_ * 100) : "");
    show_text(side_panel(), "WHEELS", "IN THE AIR!");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "sel") { sel_ = clampi(inum(v), 0, 4); halt(); }
    if (k == "test") { dir_ = v == "rev" ? -1 : 1; st_ = TEST; until_ = now_ms + 1500; }
    if (k == "inv" && sel_ < 4) ask.invert = sel_;       // flips the robot's "reversed" switch of that wheel
    if (k == "ramp") { st_ = RAMP; t0_ = now_ms; tab.clear(); }
    if (k == "seen" && st_ == RAMP) {                     // "it turns!": that is where the wheels start
      ask.motor_start = clampi(lroundf(duty_ * 100), 0, 60);
      halt();
      beep(1500, 80);
    }
    if (k == "halt") halt();
  }
  void telemetry(Json &j) override {
    std::string inv = "[", mins = "[";
    for (int w = 0; w < 4; w++) {
      inv += (w ? "," : ""); inv += cfg.invert[w] ? "1" : "0";
      mins += (w ? "," : ""); mins += std::to_string(lroundf(cfg.motor_start * 100));
    }
    j.integer("sel", sel_).str("st", st_ == RAMP ? "ramp" : st_ == TEST ? "test" : "idle").num("duty", duty_ * 100, 0)
     .raw("inv", inv + "]").raw("min", mins + "]");
  }
};

// ---------- 11. speed test: drives at a wall; the slope of distance against time is the speed
class SpeedTest : public NeoApp {
  enum { IDLE, RUN, DONE } st_ = IDLE;
  float duty_ = 0.5f, speed_ = NAN;
  uint32_t t0_ = 0, seq_ = 0;
  HeadingHold hold_;
  void finish() {
    stop_wheels();
    // least-squares line through (t, mm), without the first 0.4 s (the robot is speeding up)
    double n = 0, st = 0, sm = 0, stt = 0, stm = 0;
    for (int i = 0; i < tab.size(); i++) {
      const float t = tab.get(i, 0), mm = tab.get(i, 1);
      if (t < 0.4f || mm <= 0) continue;
      n++; st += t; sm += mm; stt += t * t; stm += t * mm;
    }
    const double den = n * stt - st * st;
    speed_ = n >= 5 && den > 1e-9 ? -(n * stm - st * sm) / den / 10.0 : NAN;   // mm/s -> cm/s
    st_ = DONE;
    beep(1800, 120);
  }
 public:
  SpeedTest() : NeoApp("speed") {}
  void start() override { st_ = IDLE; tab.begin("t,mm", 2, 300); if (!range_ok()) note = "nosensor"; }
  void loop() override {
    if (st_ == RUN) {
      const float t = (now_ms - t0_) / 1000.0f;
      if (robot.range_seq != seq_) { seq_ = robot.range_seq; tab.add(t, dist_mm()); }
      const int mm = dist_mm();
      if ((mm > 0 && mm < 250) || t > 5 || board().front_hit()) finish();
      else hold_.drive(duty_);
    } else stop_wheels();
    show_big(main_panel(), std::isnan(speed_) ? "--" : fmt("%.1f", speed_), "cm/s");
    show_text(side_panel(), "SPEED TEST", fmt("power %.0f %%", duty_ * 100), "distance " + mm_text(dist_mm()) + " mm");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "duty") duty_ = clampf(num(v) / 100, 0.2f, 1);
    if (k == "go" && range_ok()) { tab.clear(); speed_ = NAN; hold_.begin(); t0_ = now_ms; seq_ = robot.range_seq; st_ = RUN; }
    if (k == "halt") { stop_wheels(); st_ = IDLE; }
    if (k == "save" && !std::isnan(speed_) && speed_ > 1) { saved.cmps = speed_ / duty_; save(); beep(2000, 80); }
  }
  void telemetry(Json &j) override {
    j.str("st", st_ == RUN ? "run" : st_ == DONE ? "done" : "idle").num("speed", speed_, 1)
     .integer("duty", lroundf(duty_ * 100)).num("cal", saved.cmps, 1);
  }
};

// ---------- 12. battery endurance: voltage curve until the battery is low
class Endurance : public NeoApp {
  bool run_ = false;
  int load_ = 0, every_ = 10;                      // load: 0 idle, 1 lights, 2 motors (wheels in the air)
  uint32_t t0_ = 0, last_ = 0, kept_ = 0;
  void keep() { kept_ = now_ms; save_run((now_ms - t0_) / 60000.0f, battery()); }
 public:
  Endurance() : NeoApp("battery") {}
  void stop() override { if (run_) { keep(); run_ = false; } }
  bool unattended() const override { return true; }   // hours long, with the wheels in the air
  void start() override { run_ = false; tab.begin("min,volts,pct", 3, 720); lights_own(true); px_clear(); }
  bool busy() const override { return run_; }
  void loop() override {
    if (run_) {
      px_all(load_ == 1 ? lights::dim(lights::WHITE, 0.7f) : lights::BLACK);
      bumper_latch = load_ != 2;
      if (load_ == 2) drive(0.5f, 0.5f); else stop_wheels();
      if (now_ms - last_ >= (uint32_t) every_ * 1000) { last_ = now_ms; tab.add((now_ms - t0_) / 60000.0f, battery(), robot.percent()); }
      if (now_ms - kept_ > 600000) keep();         // every 10 minutes, in case the power goes at once
      if (!robot.board.on_usb && (robot.low_batt || robot.board.v_sys < 3.43f)) {
        keep();
        run_ = false;
        stop_wheels();
        px_clear();
        beep(988, 600);
      }
    } else stop_wheels();
    show_big(main_panel(), fmt("%.2f", battery()), "volts");
    show_text(side_panel(), "ENDURANCE", run_ ? std::to_string((now_ms - t0_) / 60000) + " min" : "stopped",
              fmt("%.0f %%", (float) robot.percent()), robot.board.on_usb ? "unplug USB!" : "");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "load" && !run_) load_ = clampi(inum(v), 0, 2);
    if (k == "int") every_ = clampi(inum(v), 5, 300);
    if (k == "go") { tab.clear(); t0_ = last_ = kept_ = now_ms; tab.add(0, battery(), robot.percent()); run_ = true; }
    if (k == "halt") { stop(); stop_wheels(); px_clear(); }
  }
  void telemetry(Json &j) override {
    char b[32] = "--";
    if (last_run.minutes >= 0) snprintf(b, sizeof(b), "%.0f min, %.2f V", last_run.minutes, last_run.volts);
    j.str("last", b).boolean("run", run_).integer("load", load_).integer("int", every_).num("min", run_ ? (now_ms - t0_) / 60000.0f : 0, 1);
  }
};

// ---------- 13. obstacle avoidance: stop, look left and right, take the open side
static int dist_or(int far) { const int mm = dist_mm(); return mm > 0 ? mm : far; }
class Avoid : public NeoApp {
  enum St { IDLE, GO, BACK, LOOK_L, WAIT_L, LOOK_R, WAIT_R, TURN } st_ = IDLE;
  int dist_ = 250, dl_ = 0, dr_ = 0, turns_ = 0;
  float speed_ = 0.45f;
  uint32_t t_ = 0;
  HeadingHold hold_;
  Turner turner_;
  void go() { hold_.begin(); st_ = GO; }
 public:
  Avoid() : NeoApp("avoid") {}
  void start() override {
    st_ = IDLE; bumper_latch = false; lights_own(true);
    if (!range_ok()) note = "nosensor"; else if (!gyro_ok()) note = "nogyro";
  }
  bool busy() const override { return st_ != IDLE; }
  void loop() override {
    switch (st_) {
      case IDLE: stop_wheels(); break;
      case GO:
        if (board().front_hit()) { st_ = BACK; t_ = now_ms; break; }
        if (dist_or(2000) < dist_) { stop_wheels(); turner_.begin(45); st_ = LOOK_L; break; }
        hold_.drive(speed_);
        break;
      case BACK:
        drive(-0.4f, -0.4f);
        if (now_ms - t_ > 400) { turner_.begin(45); st_ = LOOK_L; }
        break;
      case LOOK_L: if (turner_.step()) { st_ = WAIT_L; t_ = now_ms; } break;
      case WAIT_L: if (now_ms - t_ > 300) { dl_ = dist_or(2000); turner_.begin(-90); st_ = LOOK_R; } break;
      case LOOK_R: if (turner_.step()) { st_ = WAIT_R; t_ = now_ms; } break;
      case WAIT_R:
        if (now_ms - t_ > 300) {
          dr_ = dist_or(2000);
          turns_++;
          if (dr_ >= dist_ && dr_ >= dl_) go();                       // right is the most open: go
          else if (dl_ >= dist_) { turner_.begin(90); st_ = TURN; }   // back to the left side
          else { turner_.begin(180); st_ = TURN; }                     // both blocked: turn round
        }
        break;
      case TURN: if (turner_.step()) go(); break;
    }
    show_eyes(st_ == GO ? eyes::NORMAL : st_ == IDLE ? eyes::SLEEPY : eyes::SURPRISED);
    px_clear();
    px_fronts(st_ == GO ? lights::GREEN : st_ == IDLE ? lights::BLACK : lights::AMBER);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "go" && !gyro_ok()) note = "nogyro";     // it could not look left and right
    else if (k == "go" && range_ok()) { note = ""; turns_ = 0; go(); }
    if (k == "halt") st_ = IDLE;
    if (k == "dist") dist_ = clampi(inum(v), 10, 80) * 10;
    if (k == "speed") speed_ = clampf(num(v) / 100, 0.25f, 0.8f);
  }
  void telemetry(Json &j) override {
    static const char *N[] = {"idle", "go", "back", "look", "look", "look", "look", "turn"};
    j.str("st", N[st_]).integer("dist", dist_ / 10).integer("speed", lroundf(speed_ * 100)).integer("dl", dl_)
     .integer("dr", dr_).integer("turns", turns_);
  }
};

// ---------- 14. parking assistant: beeps faster when closer, stops at the target
class Parking : public NeoApp {
  enum { IDLE, APPROACH, DONE } st_ = IDLE;
  int target_ = 100, err_ = 0, best_ = -1;
  float vmax_ = 0.4f;
  uint32_t ok_since_ = 0, next_beep_ = 0;
 public:
  Parking() : NeoApp("parking") {}
  void start() override { st_ = IDLE; lights_own(true); if (!range_ok()) note = "nosensor"; }
  void loop() override {
    const int mm = dist_mm();
    if (st_ == APPROACH) {
      if (mm < 0) stop_wheels();
      else {
        err_ = mm - target_;
        float v = clampf(err_ * 0.004f, -0.3f, vmax_);
        if (abs(err_) < 6) v = 0;
        drive(v, v);
        if (abs(err_) < 8) {
          if (ok_since_ == 0) ok_since_ = now_ms;
          if (now_ms - ok_since_ > 600) {
            st_ = DONE;
            stop_wheels();
            if (best_ < 0 || abs(err_) < best_) best_ = abs(err_);
            beep(2637, 300);
          }
        } else ok_since_ = 0;
      }
    } else stop_wheels();
    if (st_ == APPROACH && mm > 0 && mm < 600 && now_ms > next_beep_) {   // like a car
      const int gap = 60 + clampi(mm - target_, 0, 500) * 640 / 500;
      beep(2200, abs(mm - target_) < 20 ? 120 : 40);
      next_beep_ = now_ms + gap;
    }
    const float k = mm > 0 ? clampf((mm - target_) / 400.0f, 0, 1) : 1;
    px_clear();
    px_fronts({1 - k, k, 0});
    show_big(main_panel(), mm < 0 ? "--" : fmt("%.1f", mm / 10.0f), "cm");
    show_text(side_panel(), "PARKING", "target " + std::to_string(target_ / 10) + " cm",
              st_ == DONE ? "off by " + std::to_string(err_) + " mm" : "", best_ >= 0 ? "best " + std::to_string(best_) + " mm" : "");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "go" && range_ok()) { st_ = APPROACH; ok_since_ = 0; }
    if (k == "halt") st_ = IDLE;
    if (k == "target") target_ = clampi(inum(v), 5, 50) * 10;
    if (k == "speed") vmax_ = clampf(num(v) / 100, 0.25f, 0.7f);
  }
  void telemetry(Json &j) override {
    j.str("st", st_ == APPROACH ? "run" : st_ == DONE ? "done" : "idle").integer("err", err_).integer("best", best_)
     .integer("target", target_ / 10).integer("speed", lroundf(vmax_ * 100));
  }
};

// ---------- 15. straight line with the gyro: with and without the correction
class Straight : public NeoApp {
  bool run_ = false, corr_ = true;
  float kp_ = 0.02f, speed_ = 0.5f, secs_ = 3, final_ = NAN;
  uint32_t t0_ = 0, tl_ = 0;
  HeadingHold hold_;
 public:
  Straight() : NeoApp("straight") {}
  void start() override { run_ = false; tab.begin("t,err", 2, 400); if (!gyro_ok()) note = "nogyro"; }
  void loop() override {
    if (run_) {
      const float t = (now_ms - t0_) / 1000.0f;
      if (now_ms - tl_ >= 50) { tl_ = now_ms; tab.add(t, hold_.err); }
      const int mm = dist_mm();
      if (t > secs_ || board().front_hit() || (mm > 0 && mm < 150)) { run_ = false; stop_wheels(); final_ = hold_.err; beep(1800, 100); }
      else hold_.drive(speed_, kp_, corr_);
    } else stop_wheels();
    show_big(main_panel(), fmt("%.1f", hold_.err), "degrees off");
    show_text(side_panel(), "STRAIGHT LINE", corr_ ? "correction ON" : "correction OFF", fmt("Kp %.3f", kp_));
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "go") { tab.clear(); hold_.begin(); t0_ = now_ms; final_ = NAN; run_ = true; }
    if (k == "halt") run_ = false;
    if (k == "corr") corr_ = v == "1";
    if (k == "kp") kp_ = clampf(num(v) / 1000, 0, 0.1f);
    if (k == "speed") speed_ = clampf(num(v) / 100, 0.25f, 0.9f);
    if (k == "secs") secs_ = clampf(num(v), 1, 10);
  }
  void telemetry(Json &j) override {
    j.boolean("run", run_).boolean("corr", corr_).integer("kp", lroundf(kp_ * 1000)).integer("speed", lroundf(speed_ * 100))
     .num("secs", secs_, 0).num("err", hold_.err, 1).num("final", final_, 1);
  }
};

// ---------- 16. precise turns, and a square
class Turns : public NeoApp {
  Turner turner_;
  HeadingHold hold_;
  enum { IDLE, TURN, SIDE, SQTURN } st_ = IDLE;
  float asked_ = 0, got_ = NAN;
  int side_ = 0;
  uint32_t t0_ = 0, side_ms_ = 0;
 public:
  Turns() : NeoApp("turns") {}
  void start() override { st_ = IDLE; tab.begin("asked,got,err", 3, 50); if (!gyro_ok()) note = "nogyro"; }
  void loop() override {
    switch (st_) {
      case IDLE: stop_wheels(); break;
      case TURN:
        if (turner_.step()) { got_ = turner_.turned(); tab.add(asked_, got_, got_ - asked_); st_ = IDLE; beep(1800, 80); }
        break;
      case SIDE:
        if (now_ms - t0_ > side_ms_ || board().front_hit()) { stop_wheels(); turner_.begin(90); st_ = SQTURN; }
        else hold_.drive(0.5f);
        break;
      case SQTURN:
        if (turner_.step()) {
          if (++side_ >= 4) { st_ = IDLE; beep(2093, 200); }
          else { hold_.begin(); t0_ = now_ms; st_ = SIDE; }
        }
        break;
    }
    show_big(main_panel(), fmt("%.0f", turner_.turned()), "degrees turned");
    show_text(side_panel(), "TURNS", fmt("asked %.0f", asked_), std::isnan(got_) ? "" : fmt("got %.1f", got_));
  }
  void cmd(const std::string &k, const std::string &v) override {
    if ((k == "turn" || k == "square") && !gyro_ok()) { note = "nogyro"; return; }
    if (k == "turn" || k == "square") note = "";
    if (k == "turn") { asked_ = clampf(num(v), -180, 180); got_ = NAN; turner_.begin(asked_); st_ = TURN; }
    if (k == "kp") turner_.kp = clampf(num(v) / 1000, 0.002f, 0.05f);
    if (k == "square") {
      side_ms_ = (uint32_t) (clampf(num(v), 10, 100) / std::max(1.0f, cm_per_s(0.5f)) * 1000);
      side_ = 0; hold_.begin(); t0_ = now_ms; st_ = SIDE;
    }
    if (k == "halt") st_ = IDLE;
  }
  void telemetry(Json &j) override {
    j.str("st", st_ == IDLE ? "idle" : "run").num("asked", asked_, 0).num("got", got_, 1).num("now", turner_.turned(), 1)
     .integer("kp", lroundf(turner_.kp * 1000));
  }
};

// ---------- 17. radar scan: turns on the spot, measures every few degrees
class Radar : public NeoApp {
  enum { IDLE, TURN, WAIT } st_ = IDLE;
  int step_ = 15, steps_ = 0, done_ = 0, sum_ = 0, cnt_ = 0;
  float angle_ = 0;
  uint32_t t_ = 0;
  Turner turner_;
 public:
  Radar() : NeoApp("radar") {}
  void start() override {
    st_ = IDLE; tab.begin("angle,mm", 2, 80); lights_own(true);
    if (!range_ok()) note = "nosensor"; else if (!gyro_ok()) note = "nogyro";
  }
  bool busy() const override { return st_ != IDLE; }
  void loop() override {
    switch (st_) {
      case IDLE: stop_wheels(); break;
      case WAIT:
        stop_wheels();
        if (now_ms - t_ > 200) { const int mm = dist_mm(); if (mm > 0) { sum_ += mm; cnt_++; } }
        if (now_ms - t_ > 500) {
          tab.add(angle_, cnt_ ? sum_ / cnt_ : -1);
          if (++done_ >= steps_) { st_ = IDLE; beep(2093, 150); }
          else { turner_.begin(step_); st_ = TURN; }
        }
        break;
      case TURN:
        if (turner_.step()) { angle_ += turner_.turned(); sum_ = cnt_ = 0; t_ = now_ms; st_ = WAIT; }
        break;
    }
    show_text(main_panel(), "RADAR", fmt("%.0f deg", angle_), std::to_string(done_) + "/" + std::to_string(steps_));
    show_big(side_panel(), dist_mm() < 0 ? "--" : std::to_string(dist_mm() / 10), "cm");
    px_clear();
    if (st_ != IDLE) px_fronts(lights::GREEN);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "step") step_ = clampi(inum(v), 10, 45);
    if (k == "go" && !gyro_ok()) note = "nogyro";
    else if (k == "go" && range_ok()) { note = ""; tab.clear(); steps_ = 360 / step_; done_ = 0; angle_ = 0; sum_ = cnt_ = 0; t_ = now_ms; st_ = WAIT; }
    if (k == "halt") st_ = IDLE;
  }
  void telemetry(Json &j) override {
    j.str("st", st_ == IDLE ? "idle" : "run").integer("step", step_).num("angle", angle_, 0).integer("done", done_).integer("steps", steps_);
  }
};

// ---------- 18. follow a target: keeps a set distance (P control)
class Follow : public NeoApp {
  bool run_ = false;
  int set_ = 300;
  float kp_ = 0.003f, vmax_ = 0.5f, out_ = 0;
  uint32_t t0_ = 0, tl_ = 0;
 public:
  Follow() : NeoApp("follow") {}
  void start() override { run_ = false; tab.begin("t,mm,out", 3, 600); lights_own(true); if (!range_ok()) note = "nosensor"; }
  bool busy() const override { return run_; }
  void loop() override {
    const int mm = dist_mm();
    const bool seen = mm > 0 && mm < 1000;
    out_ = 0;
    if (run_ && seen && abs(mm - set_) > 15) out_ = clampf(kp_ * (mm - set_), -vmax_, vmax_);
    bumper_latch = !run_;                          // touching the box is part of the game
    drive(out_, out_);
    if (run_ && now_ms - tl_ >= 100) { tl_ = now_ms; tab.add((now_ms - t0_) / 1000.0f, mm, out_ * 100); }
    show_eyes(!seen ? eyes::TIRED : abs(mm - set_) < 30 ? eyes::HAPPY : eyes::SURPRISED);
    px_clear();
    px_fronts(seen ? lights::GREEN : lights::RED);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "go" && range_ok()) { run_ = true; tab.clear(); t0_ = now_ms; }
    if (k == "halt") run_ = false;
    if (k == "set") set_ = clampi(inum(v), 10, 80) * 10;
    if (k == "kp") kp_ = clampf(num(v) / 10000, 0.0005f, 0.02f);
    if (k == "max") vmax_ = clampf(num(v) / 100, 0.25f, 0.8f);
  }
  void telemetry(Json &j) override {
    j.boolean("run", run_).integer("set", set_ / 10).integer("kp", lroundf(kp_ * 10000)).integer("max", lroundf(vmax_ * 100))
     .integer("out", lroundf(out_ * 100));
  }
};

// ---------- 19. line follower with the camera: the tape in the bottom third of an 80 x 60 picture
class LineFollow : public NeoApp {
  bool run_ = false, flip_ = false;
  float speed_ = 0.35f, kp_ = 0.6f, err_ = 0, fps_ = 0;
  uint32_t seq_ = 0, seen_ms_ = 0, tf_ = 0;
 public:
  LineFollow() : NeoApp("line") { cam = true; }
  void start() override { run_ = false; seq_ = vision::ana_seq; lights_own(true); if (!robot.camera_ok) note = "nocam"; }
  bool busy() const override { return run_; }
  void loop() override {
    if (vision::ana_seq != seq_) {                 // a new picture was analysed
      seq_ = vision::ana_seq;
      if (!std::isnan(vision::line_cx)) {
        const float half = vision::ana_w / 2.0f;
        err_ = (vision::line_cx - half) / half;
        if (flip_) err_ = -err_;
        seen_ms_ = now_ms;
      }
      if (tf_) fps_ = fps_ * 0.9f + 100.0f / std::max<uint32_t>(1, now_ms - tf_);
      tf_ = now_ms;
    }
    const bool seen = now_ms - seen_ms_ < 400;
    if (run_ && seen) {
      const float c = clampf(kp_ * err_, -1, 1) * speed_;
      drive(speed_ + c, speed_ - c);               // line on the right (err > 0): turn right
    } else stop_wheels();
    show_eyes(seen ? eyes::NORMAL : eyes::TIRED);
    px_clear();
    const Rgb c = seen ? lights::GREEN : lights::RED;
    px(lights::R_FL, lights::UNDER, c);            // and they light the floor
    px(lights::R_FR, lights::UNDER, c);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "go") run_ = true;
    if (k == "halt") run_ = false;
    if (k == "thr") vision::line_thr_user = clampi(inum(v), 0, 255);
    if (k == "speed") speed_ = clampf(num(v) / 100, 0.2f, 0.7f);
    if (k == "kp") kp_ = clampf(num(v) / 100, 0, 3);
    if (k == "dark") vision::line_dark = v == "1";
    if (k == "flip") flip_ = v == "1";
  }
  void telemetry(Json &j) override {
    j.boolean("run", run_).num("cx", vision::line_cx, 1).num("err", err_, 2).integer("thr", vision::line_thr)
     .integer("speed", lroundf(speed_ * 100)).integer("kp", lroundf(kp_ * 100)).boolean("dark", vision::line_dark)
     .boolean("flip", flip_).num("fps", fps_, 1);
  }
};

// ---------- 20. colour-card commands: red stop, green go, blue right, yellow left
class Colors : public NeoApp {
  bool run_ = false, go_after_ = false;
  float speed_ = 0.4f, h_ = 0, s_ = 0, v_ = 0;
  const char *col_ = "none", *cand_ = "none", *acted_ = "none";
  int same_ = 0;
  uint32_t seq_ = 0;
  enum { STOP, GO, TURNING } motion_ = STOP;
  Turner turner_;
  HeadingHold hold_;
  static const char *classify(float h, float s, float v) {
    if (s < 0.35f || v < 0.15f) return "none";
    if (h < 20 || h > 335) return "red";
    if (h > 40 && h < 70) return "yellow";
    if (h > 80 && h < 160) return "green";
    if (h > 190 && h < 260) return "blue";
    return "none";
  }
 public:
  Colors() : NeoApp("colors") { cam = true; }
  void start() override { run_ = false; motion_ = STOP; acted_ = "none"; seq_ = vision::ana_seq; lights_own(true); if (!robot.camera_ok) note = "nocam"; }
  bool busy() const override { return run_; }
  void loop() override {
    if (vision::ana_seq != seq_) {
      seq_ = vision::ana_seq;
      const float r = vision::col_r, g = vision::col_g, b = vision::col_b;
      const float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn;
      v_ = mx / 255; s_ = mx > 0 ? d / mx : 0;
      if (d < 1) h_ = 0;
      else if (mx == r) h_ = 60 * fmodf((g - b) / d + 6, 6);
      else if (mx == g) h_ = 60 * ((b - r) / d + 2);
      else h_ = 60 * ((r - g) / d + 4);
      const char *c = classify(h_, s_, v_);
      if (!strcmp(c, cand_)) same_++; else { cand_ = c; same_ = 0; }
      if (same_ >= 4) col_ = cand_;                // the same colour 4 pictures in a row
      if (!strcmp(col_, "none")) acted_ = "none";  // card taken away: ready for the next one
    }
    if (run_ && strcmp(col_, "none") && strcmp(col_, acted_) && motion_ != TURNING) {
      acted_ = col_;
      beep(1500, 60);
      if (!strcmp(col_, "red")) motion_ = STOP;
      else if (!strcmp(col_, "green")) { hold_.begin(); motion_ = GO; }
      else { go_after_ = motion_ == GO; turner_.begin(!strcmp(col_, "blue") ? -90 : 90); motion_ = TURNING; }
    }
    if (!run_) motion_ = STOP;
    switch (motion_) {
      case STOP: stop_wheels(); break;
      case GO: { const int mm = dist_mm(); if (mm > 0 && mm < 120) { motion_ = STOP; stop_wheels(); } else hold_.drive(speed_); break; }
      case TURNING: if (turner_.step()) { if (go_after_) { hold_.begin(); motion_ = GO; } else motion_ = STOP; } break;
    }
    // the colour seen, on the rear rings (light at the front would tint the card)
    const Rgb c = !strcmp(col_, "red") ? lights::RED : !strcmp(col_, "green") ? lights::GREEN : !strcmp(col_, "blue") ? lights::BLUE
                : !strcmp(col_, "yellow") ? lights::AMBER : lights::BLACK;
    px_clear();
    px_ring(lights::R_RL, c);
    px_ring(lights::R_RR, c);
    show_text(main_panel(), "COLOUR", col_, fmt("H %.0f", h_) + fmt(" S %.0f%%", s_ * 100));
    show_panel_eyes(side_panel(), motion_ == GO ? eyes::HAPPY : eyes::NORMAL);
  }
  void cmd(const std::string &k, const std::string &val) override {
    if (k == "go") run_ = true;
    if (k == "halt") run_ = false;
    if (k == "speed") speed_ = clampf(num(val) / 100, 0.25f, 0.7f);
  }
  void telemetry(Json &j) override {
    j.boolean("run", run_).integer("r", lroundf(vision::col_r)).integer("g", lroundf(vision::col_g)).integer("b", lroundf(vision::col_b))
     .integer("h", lroundf(h_)).integer("s", lroundf(s_ * 100)).integer("v", lroundf(v_ * 100)).str("col", col_)
     .str("motion", motion_ == GO ? "go" : motion_ == TURNING ? "turn" : "stop").integer("speed", lroundf(speed_ * 100));
  }
};

// ---------- 21. intrusion guard: the picture or the distance changes -> siren and a photo
class Guard : public NeoApp {
  enum { OFF, ARMING, ARMED, ALARM } st_ = OFF;
  bool use_cam_ = true, use_dist_ = true;
  int sens_ = 5, dist_cm_ = 10, base_ = -1, alarms_ = 0;
  float motion_ = 0;
  uint32_t t_ = 0, seq_ = 0;
  std::string why_;
  void trigger(const char *why) {
    st_ = ALARM; t_ = now_ms; alarms_++; why_ = why;
    siren = true;
    photo_wanted = true;
  }
 public:
  Guard() : NeoApp("guard") { cam = carry = true; }
  void start() override { st_ = OFF; lights_own(true); if (!robot.camera_ok) note = "nocam"; }
  void stop() override { siren = false; }
  bool busy() const override { return st_ != OFF; }
  void loop() override {
    stop_wheels();
    if (vision::ana_seq != seq_) { seq_ = vision::ana_seq; motion_ = vision::track_strength * 100; }
    switch (st_) {
      case OFF: siren = false; break;
      case ARMING:                                 // 10 s to walk away
        if (now_ms - t_ > 10000) { st_ = ARMED; base_ = dist_mm(); beep(2093, 150); }
        else if ((now_ms - t_) % 1000 < 25) beep(1500, 30);
        break;
      case ARMED: {
        const int mm = dist_mm();
        if (use_dist_ && base_ > 0 && mm > 0 && abs(mm - base_) > dist_cm_ * 10) trigger("dist");
        else if (use_cam_ && robot.camera_ok && now_ms - t_ > 12000 && motion_ > sens_) trigger("cam");
        break;
      }
      case ALARM:
        if (now_ms - t_ > 15000) { siren = false; st_ = ARMED; base_ = dist_mm(); t_ = now_ms - 10000; }
        break;
    }
    const bool flash = (now_ms / 200) % 2;
    px_all(st_ == ALARM ? (flash ? lights::RED : lights::BLUE) : st_ == ARMED ? lights::dim(lights::RED, (now_ms / 1000) % 2 ? 0.15f : 0)
           : st_ == ARMING ? lights::dim(lights::AMBER, 0.3f) : lights::BLACK);
    show_eyes(st_ == ALARM ? eyes::ANGRY : st_ == ARMED ? eyes::SURPRISED : eyes::NORMAL);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "arm") { st_ = ARMING; t_ = now_ms; }
    if (k == "disarm") { st_ = OFF; siren = false; }
    if (k == "sens") sens_ = clampi(inum(v), 1, 50);
    if (k == "dist") dist_cm_ = clampi(inum(v), 3, 100);
    if (k == "cam") use_cam_ = v == "1";
    if (k == "usedist") use_dist_ = v == "1";
    if (k == "clear") photos_clear();
  }
  void telemetry(Json &j) override {
    static const char *N[] = {"off", "arming", "armed", "alarm"};
    j.str("st", N[st_]).num("motion", motion_, 1).integer("alarms", alarms_).integer("photos", photos.size())
     .integer("sens", sens_).integer("dist", dist_cm_).boolean("cam", use_cam_).boolean("usedist", use_dist_)
     .integer("base", base_).str("why", why_);
  }
};

// ---------- 22. lift and fall alarm: armed, NEO screams if it is lifted or tipped. USER2 = the owner's key.
class LiftAlarm : public NeoApp {
  bool armed_ = false, alarm_ = false, u2_ = false;
  float p0_ = 0, r0_ = 0, tilt_ = 0;
  uint32_t over_ = 0, t0_ = 0, tl_ = 0;
 public:
  LiftAlarm() : NeoApp("lift") { carry = true; }
  void start() override { armed_ = alarm_ = false; tab.begin("t,g", 2, 600); t0_ = now_ms; lights_own(true); if (!gyro_ok()) note = "nogyro"; }
  void stop() override { siren = false; }
  bool busy() const override { return armed_; }
  void loop() override {
    stop_wheels();
    const float g = robot.board.accel_g;
    if (now_ms - tl_ >= 50) { tl_ = now_ms; tab.add((now_ms - t0_) / 1000.0f, g); }
    tilt_ = std::max(fabsf(pitch() - p0_), fabsf(roll() - r0_));
    const bool moved = fabsf(g - 1) > 0.15f || tilt_ > 20;
    if (armed_ && !alarm_) {
      if (moved) { if (over_ == 0) over_ = now_ms; if (now_ms - over_ > 80) { alarm_ = true; siren = true; } }
      else over_ = 0;
    }
    const bool u2 = board().pressed(B_USER2);
    if (alarm_ && u2 && !u2_) { alarm_ = armed_ = false; siren = false; es.clear(); }
    u2_ = u2;
    if (alarm_) estop("lift");
    px_all(alarm_ ? ((now_ms / 150) % 2 ? lights::RED : lights::WHITE) : armed_ ? lights::dim(lights::GREEN, 0.2f) : lights::BLACK);
    show_eyes(alarm_ ? eyes::ANGRY : armed_ ? eyes::SURPRISED : eyes::NORMAL);
  }
  void cmd(const std::string &k, const std::string &) override {
    if (k == "arm") { armed_ = true; alarm_ = false; p0_ = pitch(); r0_ = roll(); over_ = 0; beep(2093, 100); }
    if (k == "disarm") { armed_ = alarm_ = false; siren = false; es.clear(); }
    if (k == "clear") { tab.clear(); t0_ = now_ms; }
  }
  void telemetry(Json &j) override {
    j.boolean("armed", armed_).boolean("alarm", alarm_).num("g", robot.board.accel_g, 2).num("tilt", tilt_, 1);
  }
};

// ---------- 23. collision log: counts the hits of each bumper (the robot beeps and lights the corner itself)
class Bumps : public NeoApp {
  int counts_[4] = {0, 0, 0, 0};
  bool down_[4] = {false, false, false, false};
  uint32_t t0_ = 0, block_until_ = 0;
  int block_ = 0;                                  // 1 front, -1 rear
 public:
  Bumps() : NeoApp("bumps") { joy = true; }
  void start() override { bumper_latch = false; tab.begin("t,bumper,speed", 3, 200); t0_ = now_ms; }
  void loop() override {
    static const Input B[4] = {B_FRONT_LEFT, B_FRONT_RIGHT, B_REAR_LEFT, B_REAR_RIGHT};
    for (int i = 0; i < 4; i++) {
      const bool d = board().pressed(B[i]);
      if (d && !down_[i]) {
        counts_[i]++;
        tab.add((now_ms - t0_) / 1000.0f, i, (robot.l + robot.r) * 50);
        block_ = i < 2 ? 1 : -1;
        block_until_ = now_ms + 400;
      }
      down_[i] = d;
    }
    // after a hit, NEO refuses to push further into the obstacle for 0.4 s
    if (now_ms < block_until_ && ((block_ > 0 && robot.y > 0) || (block_ < 0 && robot.y < 0))) stop_wheels();
    else joy_drive(0.6f);
    Panel &p = main_panel();
    ui::app_screen = true;
    p.kind = Panel::BARS;
    int mx = 1, total = 0;
    for (int i = 0; i < 4; i++) { p.bar[i] = counts_[i]; mx = std::max(mx, counts_[i]); total += counts_[i]; }
    p.bar_max = mx;
    show_big(side_panel(), std::to_string(total), "hits");
  }
  void cmd(const std::string &k, const std::string &) override {
    if (k == "reset") { memset(counts_, 0, sizeof(counts_)); tab.clear(); t0_ = now_ms; }
  }
  void telemetry(Json &j) override {
    j.raw("counts", "[" + std::to_string(counts_[0]) + "," + std::to_string(counts_[1]) + "," + std::to_string(counts_[2]) + "," +
                    std::to_string(counts_[3]) + "]");
  }
};

// ---------- 24. timelapse: a photo every N seconds, kept in PSRAM (lost when NEO is switched off)
class Timelapse : public NeoApp {
  bool run_ = false;
  int every_ = 10;
  uint32_t next_ = 0, kept_ = 0, flash_until_ = 0;
 public:
  Timelapse() : NeoApp("timelapse") { cam = carry = true; }
  void start() override { run_ = false; kept_ = photo_ms; lights_own(true); if (!robot.camera_ok) note = "nocam"; }
  bool busy() const override { return run_; }
  void loop() override {
    if (run_ && now_ms >= next_) { next_ = now_ms + every_ * 1000UL; photo_wanted = true; }
    if (photo_ms != kept_) { kept_ = photo_ms; flash_until_ = now_ms + 150; beep(3000, 30); }   // a flash after the picture, not in it
    px_all(now_ms < flash_until_ ? lights::dim(lights::WHITE, 0.6f) : lights::BLACK);
    show_text(main_panel(), "TIMELAPSE", run_ ? "next in " + std::to_string((next_ - std::min(next_, now_ms)) / 1000) + " s" : "stopped",
              "every " + std::to_string(every_) + " s");
    show_big(side_panel(), std::to_string(photos.size()), "photos");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "int") every_ = clampi(inum(v), 2, 600);
    if (k == "go") { run_ = true; next_ = now_ms; }
    if (k == "halt") run_ = false;
    if (k == "clear") photos_clear();
  }
  void telemetry(Json &j) override {
    j.boolean("run", run_).integer("int", every_).integer("photos", photos.size())
     .integer("next", run_ ? (long) (next_ - std::min(next_, now_ms)) / 1000 : -1);
  }
};

// ---------- 25. record and replay: drive by hand, NEO records 20 times a second, then drives it again
class Replay : public NeoApp {
  enum { IDLE, REC, PLAY } st_ = IDLE;
  bool corr_ = false;
  uint32_t t0_ = 0, tl_ = 0;
  int idx_ = 0;
  float h0_ = 0, end_err_ = NAN;
  static const int MAXN = 1200;                    // 60 s
 public:
  Replay() : NeoApp("replay") { joy = true; }
  void start() override { st_ = IDLE; tab.begin("t,left,right,heading", 4, MAXN); lights_own(true); }
  bool busy() const override { return st_ == PLAY; }
  void loop() override {
    const float t = (now_ms - t0_) / 1000.0f;
    if (st_ == REC) {
      joy_drive(0.6f);
      if (now_ms - tl_ >= 50) { tl_ = now_ms; tab.add(t, robot.app_l, robot.app_r, heading() - h0_); }
      if (tab.size() >= MAXN) { st_ = IDLE; stop_wheels(); beep(1800, 100); }
    } else if (st_ == PLAY) {
      while (idx_ < tab.size() - 1 && tab.get(idx_ + 1, 0) <= t) idx_++;
      if (idx_ >= tab.size() - 1) {
        stop_wheels();
        end_err_ = heading() - h0_ - tab.get(tab.size() - 1, 3);
        st_ = IDLE;
        beep(2093, 150);
      } else {
        float l = tab.get(idx_, 1), r = tab.get(idx_, 2);
        if (corr_ && gyro_ok()) {                  // steer back to the heading recorded at this moment
          const float c = clampf(0.02f * (tab.get(idx_, 3) - (heading() - h0_)), -0.3f, 0.3f);
          if (fabsf(l) + fabsf(r) > 0.05f) { l -= c; r += c; }
        }
        drive(l, r);
      }
    } else stop_wheels();
    show_text(main_panel(), st_ == REC ? "RECORDING" : st_ == PLAY ? "REPLAYING" : "READY",
              fmt("%.1f s", st_ == IDLE ? tab.size() / 20.0f : t), corr_ ? "correction ON" : "correction OFF");
    show_panel_eyes(side_panel(), st_ == REC ? eyes::SURPRISED : eyes::NORMAL);
    px_clear();
    px_centres(st_ == REC ? lights::RED : st_ == PLAY ? lights::GREEN : lights::BLACK);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "rec") { tab.clear(); h0_ = heading(); t0_ = tl_ = now_ms; st_ = REC; }
    if (k == "play" && tab.size() > 2) { idx_ = 0; h0_ = heading(); t0_ = now_ms; end_err_ = NAN; st_ = PLAY; }
    if (k == "halt") { st_ = IDLE; stop_wheels(); }
    if (k == "corr") corr_ = v == "1";
  }
  void telemetry(Json &j) override {
    j.str("st", st_ == REC ? "rec" : st_ == PLAY ? "play" : "idle").num("len", tab.size() / 20.0f, 1).boolean("corr", corr_)
     .num("enderr", end_err_, 1);
  }
};

// ---------- 26. waypoint mission: a tiny language, one order per line (or separated by ";")
//   AVANCE 50 / F 50   forward 50 cm      RECULE 20 / B 20    backward 20 cm
//   GAUCHE 90 / L 90   turn left 90 deg   DROITE 45 / R 45    turn right 45 deg
//   ATTENDS 1.5 / W 1.5  wait 1.5 s       VITESSE 60 / S 60   speed 60 %       BIP / BEEP
// (The Turtle of the robot's own page has its own language with REPEAT; this one is for the Apps page.)
class Mission : public NeoApp {
  struct Step { char op; float val; int line; };
  static const int MAXS = 60;
  Step steps_[MAXS];
  int n_ = 0, cur_ = -1, err_line_ = 0;
  std::string error_;
  float speed_ = 0.5f;
  enum { IDLE, RUN, DONE, FAIL } st_ = IDLE;
  uint32_t t0_ = 0, dur_ = 0;
  bool started_ = false;
  HeadingHold hold_;
  Turner turner_;

  static std::string word(const std::string &s) { std::string w; for (char c : s) w += (char) toupper((unsigned char) c); return w; }
  bool parse(const std::string &prog) {
    n_ = 0; error_.clear(); err_line_ = 0;
    int line = 1;
    size_t i = 0;
    while (i <= prog.size()) {
      size_t j = i;
      while (j < prog.size() && prog[j] != '\n' && prog[j] != ';') j++;
      std::string s = prog.substr(i, j - i);
      while (!s.empty() && isspace((unsigned char) s.back())) s.pop_back();
      size_t a = 0;
      while (a < s.size() && isspace((unsigned char) s[a])) a++;
      s = word(s.substr(a));
      if (!s.empty() && s[0] != '#') {
        const size_t sp = s.find(' ');
        const std::string w = sp == std::string::npos ? s : s.substr(0, sp);
        const float val = sp == std::string::npos ? 0 : strtof(s.c_str() + sp + 1, nullptr);
        char op = 0;
        if (w == "F" || w == "AVANCE") op = 'F';
        else if (w == "B" || w == "RECULE") op = 'B';
        else if (w == "L" || w == "GAUCHE") op = 'L';
        else if (w == "R" || w == "DROITE") op = 'R';
        else if (w == "W" || w == "ATTENDS") op = 'W';
        else if (w == "S" || w == "VITESSE") op = 'S';
        else if (w == "BEEP" || w == "BIP") op = 'P';
        if (!op) { error_ = "unknown"; err_line_ = line; return false; }
        if (op != 'P' && sp == std::string::npos) { error_ = "number"; err_line_ = line; return false; }
        if (n_ >= MAXS) { error_ = "toolong"; err_line_ = line; return false; }
        steps_[n_++] = {op, val, line};
      }
      if (j < prog.size() && prog[j] == '\n') line++;
      i = j + 1;
    }
    if (!n_) { error_ = "empty"; return false; }
    return true;
  }
  void next() { cur_++; started_ = false; if (cur_ >= n_) { st_ = DONE; stop_wheels(); beep(2093, 200); } }
  void fail(const char *why) { st_ = FAIL; error_ = why; err_line_ = steps_[cur_].line; stop_wheels(); beep(400, 400); }

 public:
  Mission() : NeoApp("mission") {}
  void start() override { st_ = IDLE; cur_ = -1; if (!gyro_ok()) note = "nogyro"; }
  bool busy() const override { return st_ == RUN; }
  void loop() override {
    if (st_ != RUN) stop_wheels();
    else {
      const Step &s = steps_[cur_];
      if (!started_) {
        started_ = true;
        t0_ = now_ms;
        if (s.op == 'F' || s.op == 'B') { hold_.begin(); dur_ = (uint32_t) (fabsf(s.val) / std::max(1.0f, cm_per_s(speed_)) * 1000); }
        if (s.op == 'L') turner_.begin(s.val);
        if (s.op == 'R') turner_.begin(-s.val);
        if (s.op == 'S') { speed_ = clampf(s.val / 100, 0.2f, 0.9f); next(); return; }
        if (s.op == 'P') { beep(1760, 200); next(); return; }
      }
      const int mm = dist_mm();
      switch (s.op) {
        case 'F':
          if (mm > 0 && mm < 120) { fail("obstacle"); break; }
          if (board().front_hit()) { fail("bumper"); break; }
          if (now_ms - t0_ >= dur_) { stop_wheels(); next(); } else hold_.drive(speed_);
          break;
        case 'B':
          if (board().rear_hit()) { fail("bumper"); break; }
          if (now_ms - t0_ >= dur_) { stop_wheels(); next(); } else hold_.drive(-speed_);
          break;
        case 'L': case 'R': if (!gyro_ok()) fail("nogyro"); else if (turner_.step()) next(); break;
        case 'W': stop_wheels(); if (now_ms - t0_ >= s.val * 1000) next(); break;
      }
    }
    show_text(main_panel(), "MISSION",
              st_ == RUN ? "order " + std::to_string(cur_ + 1) + "/" + std::to_string(n_) : st_ == DONE ? "done" :
              st_ == FAIL ? "STOP line " + std::to_string(err_line_) : "ready", st_ == FAIL ? error_ : "");
    show_panel_eyes(side_panel(), st_ == FAIL ? eyes::TIRED : st_ == DONE ? eyes::HAPPY : eyes::NORMAL);
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "prog") { st_ = IDLE; if (!parse(v)) st_ = FAIL; }
    if (k == "run" && n_ && st_ != RUN && !gyro_ok())   // without the gyro a turn would be skipped: say so instead
      for (int i = 0; i < n_; i++)
        if (steps_[i].op == 'L' || steps_[i].op == 'R') { st_ = FAIL; error_ = "nogyro"; err_line_ = steps_[i].line; return; }
    if (k == "run" && n_ && st_ != RUN) { cur_ = -1; speed_ = 0.5f; st_ = RUN; bumper_latch = false; next(); }
    if (k == "halt") { st_ = IDLE; stop_wheels(); }
  }
  void telemetry(Json &j) override {
    j.str("st", st_ == RUN ? "run" : st_ == DONE ? "done" : st_ == FAIL ? "fail" : "idle").integer("step", cur_ + 1).integer("n", n_)
     .integer("line", st_ == RUN && cur_ >= 0 && cur_ < n_ ? steps_[cur_].line : err_line_).str("err", error_).num("cal", saved.cmps, 1);
  }
};


// ------------------------------------------------------------------ 27 .. 35: the lab games (from the ESP32-CAM plugin v5)
// A click = USER2 on the robot, or the button on the page.
inline Rgb wheel_colour(float h) { return lights::hsv(h - floorf(h), 1, 1); }
inline void px_count(int n, Rgb c) {               // n of the 24 NeoPixels lit
  for (int i = 0; i < 24; i++) lights::app_px[i] = i < n ? c : lights::BLACK;
}
// Wi-Fi signal -> 0 (-90 dBm or less) .. 24 (-35 or more)
inline int signal_leds(int dbm) { return dbm >= 0 ? 0 : clampi((dbm + 90) * 24 / 55, 0, 24); }
inline const char *hot(int n) { return n >= 19 ? "hot" : n >= 13 ? "warm" : n >= 7 ? "cool" : "cold"; }
// A number in binary, as boxes over the screen: filled = 1
static unsigned bits_value = 0;
static int bits_n = 5;
static std::string bits_title;
inline void draw_bits(ui::Display &it, int) {
  const int W = it.get_width(), w = W / bits_n;
  it.print(0, 0, ui::info.small, bits_title.c_str());
  for (int i = 0; i < bits_n; i++) {
    const int x = i * w + 1;
    if (bits_value >> (bits_n - 1 - i) & 1) it.filled_rectangle(x, 20, w - 3, 26); else it.rectangle(x, 20, w - 3, 26);
    if (w >= 16) it.print(x + w / 2 - 1, it.get_height(), ui::info.small, ui::COLOR_ON, ui::TextAlign::BOTTOM_CENTER,
                          std::to_string(1 << (bits_n - 1 - i)).c_str());
  }
}

// ---------- 27. chameleon: the lights copy the colour in front of the camera
class Chameleon : public NeoApp {
  uint32_t seq_ = 0;
  const char *name_ = "none";
  Rgb c_ = lights::BLACK;
 public:
  Chameleon() : NeoApp("chameleon") { cam = carry = true; }
  void start() override { seq_ = vision::ana_seq; lights_own(true); c_ = lights::BLACK; if (!robot.camera_ok) note = "nocam"; }
  void loop() override {
    if (vision::ana_seq != seq_) {
      seq_ = vision::ana_seq;
      const float r = vision::col_r, g = vision::col_g, b = vision::col_b, m = std::max(r, std::max(g, b)), n = std::min(r, std::min(g, b));
      if (m < 24) name_ = "dark";
      else if (m - n < 30) name_ = m > 170 ? "white" : "grey";
      else if (r == m) name_ = g > b + 40 ? (g > r * 0.75f ? "yellow" : "orange") : b > g + 40 ? "pink" : "red";
      else if (g == m) name_ = b > r + 30 ? "cyan" : "green";
      else name_ = r > g + 30 ? "purple" : "blue";
      c_ = m < 24 ? lights::BLACK : Rgb{r / m, g / m, b / m};
    }
    px_clear();                                    // the front stays dark: its light would tint the picture
    px_ring(lights::R_RL, c_);
    px_ring(lights::R_RR, c_);
    show_text(main_panel(), "CHAMELEON", std::string("I see: ") + name_, "", "show me a colour");
    show_text(side_panel(), fmt("R %.0f", vision::col_r), fmt("G %.0f", vision::col_g), fmt("B %.0f", vision::col_b));
  }
  void telemetry(Json &j) override {
    j.integer("r", lroundf(vision::col_r)).integer("g", lroundf(vision::col_g)).integer("b", lroundf(vision::col_b)).str("col", name_);
  }
};

// ---------- 28. Wi-Fi hunt: lights, colour and beeps show the signal. Drive around to find the router.
class WifiHunt : public NeoApp {
  bool mute_ = false;
  uint32_t beep_ms_ = 0;
  int n_ = 0;
 public:
  WifiHunt() : NeoApp("wifihunt") { joy = carry = button = true; }
  void start() override { lights_own(true); mute_ = false; }
  void click() override { mute_ = !mute_; }
  void loop() override {
    joy_drive(0.6f);
    const int dbm = rssi();
    n_ = signal_leds(dbm);
    px_count(n_, lights::dim(wheel_colour(n_ / 72.0f), 0.5f));       // red (cold) .. green (hot)
    if (!mute_ && dbm && now_ms - beep_ms_ >= (uint32_t) (1600 - n_ * 60)) { beep_ms_ = now_ms; beep(1500 + n_ * 40, 40); }
    show_big(main_panel(), dbm ? std::to_string(dbm) : "--", "dBm");
    show_text(side_panel(), "WI-FI HUNT", dbm ? hot(n_) : "no Wi-Fi", "find the router!", mute_ ? "(quiet)" : "");
  }
  void cmd(const std::string &k, const std::string &v) override { if (k == "sound") mute_ = v != "1"; }
  void telemetry(Json &j) override { j.integer("n", n_).str("st", hot(n_)).boolean("sound", !mute_); }
};

// ---------- 29. binary clock: hours on the front left ring, tens of minutes front right, minutes rear right
class BinClock : public NeoApp {
 public:
  BinClock() : NeoApp("binclock") { carry = true; }
  void start() override { lights_own(true); }
  static void hours(ui::Display &it, int s) { bits_n = 5; bits_value = ui::info.hour; bits_title = "HOURS = " + std::to_string(ui::info.hour); draw_bits(it, s); }
  static void minutes(ui::Display &it, int s) { bits_n = 6; bits_value = ui::info.minute; bits_title = "MINUTES = " + std::to_string(ui::info.minute); draw_bits(it, s); }
  void loop() override {
    stop_wheels();
    px_clear();
    if (ui::info.hour < 0) { show_text(main_panel(), "BINARY CLOCK", "waiting for", "the time (Wi-Fi)"); show_text(side_panel(), ""); return; }
    ring(lights::R_FL, ui::info.hour, lights::AMBER);
    ring(lights::R_FR, ui::info.minute / 10, lights::GREEN);
    ring(lights::R_RR, ui::info.minute % 10, lights::GREEN);
    ui::app_screen = true;
    main_panel().kind = side_panel().kind = Panel::DRAW;
    main_panel().draw = hours;
    side_panel().draw = minutes;
  }
  static void ring(int r, int v, Rgb c) {          // bit 0 = centre, then front, right, rear, left
    for (int i = 0; i < 5; i++) if (v >> i & 1) px(r, i, lights::dim(c, 0.6f));
  }
  void telemetry(Json &j) override {
    if (ui::info.hour < 0) return;
    std::string h, m;
    for (int i = 4; i >= 0; i--) h += ui::info.hour >> i & 1 ? '1' : '0';
    for (int i = 5; i >= 0; i--) m += ui::info.minute >> i & 1 ? '1' : '0';
    j.str("h", h).str("m", m);
  }
};

// ---------- 30. binary quiz: click as many times as the number says. 3 right in a row = one more bit.
class BinQuiz : public NeoApp {
  int bits_ = 3, target_ = 0, clicks_ = 0, score_ = 0, streak_ = 0, answer_ = 0;
  uint32_t click_ms_ = 0, until_ = 0;
  bool ok_ = false;
 public:
  BinQuiz() : NeoApp("binquiz") { button = carry = true; }
  void start() override { bits_ = 3; score_ = streak_ = 0; target_ = 0; clicks_ = 0; until_ = 0; lights_own(true); }
  void click() override { if (until_ == 0) { clicks_++; click_ms_ = now_ms; beep(1200, 40); } }
  void loop() override {
    stop_wheels();
    if (until_ != 0 && now_ms > until_) { until_ = 0; target_ = 0; }
    if (target_ == 0) { target_ = 1 + (int) (esp_random() % ((1u << bits_) - 1)); clicks_ = 0; }
    if (until_ == 0 && clicks_ > 0 && now_ms - click_ms_ > 2500) {   // 2.5 s without a click = the answer
      ok_ = clicks_ == target_;
      answer_ = clicks_;
      until_ = now_ms + (ok_ ? 1800 : 3500);
      if (ok_) { score_++; if (++streak_ >= 3 && bits_ < 8) { bits_++; streak_ = 0; } ask.tune = "right:d=16,o=6,b=200:c,e,g,c7"; }
      else { streak_ = 0; ask.tune = "wrong:d=8,o=4,b=140:g,c"; }
    }
    if (until_ == 0) px_count(clicks_, lights::dim(lights::BLUE, 0.5f));
    else px_all(lights::dim(ok_ ? lights::GREEN : lights::RED, (now_ms / 150) % 2 ? 0.6f : 0.1f));
    bits_n = until_ && bits_ < 5 ? std::max(bits_, 3) : bits_;
    bits_value = target_;
    bits_title = "What number?";
    ui::app_screen = true;
    main_panel().kind = Panel::DRAW;
    main_panel().draw = draw_bits;
    if (until_ == 0) show_text(side_panel(), "click it with", "USER2", "clicks: " + std::to_string(clicks_), "score " + std::to_string(score_));
    else show_text(side_panel(), ok_ ? "RIGHT!" : "No, it was", ok_ ? "" : std::to_string(target_), "", "score " + std::to_string(score_));
  }
  void telemetry(Json &j) override {
    std::string b;
    for (int i = bits_ - 1; i >= 0; i--) b += target_ >> i & 1 ? '1' : '0';
    j.str("num", b).integer("clicks", until_ ? answer_ : clicks_).integer("score", score_).integer("bits", bits_)
     .str("st", until_ == 0 ? "ask" : ok_ ? "right" : "wrong");
    if (until_ != 0) j.integer("was", target_);
  }
};

// ---------- 31. Conway's Game of Life, started from the camera picture
class Life : public NeoApp {
  static const int W = vision::VF_W, H = vision::VF_H;
  static inline uint8_t cell_[2][W * H / 8] = {};
  static inline volatile int front_ = 0;
  bool seeded_ = false;
  uint32_t t_ = 0, asked_ = 0;
  int gen_ = 0, alive_ = 0;
  static bool get_(const uint8_t *b, int i) { return b[i >> 3] >> (i & 7) & 1; }
  static int step_(const uint8_t *in, uint8_t *out) {   // the edges wrap round
    int alive = 0;
    memset(out, 0, W * H / 8);
    for (int y = 0; y < H; y++) {
      const int up = (y + H - 1) % H * W, down = (y + 1) % H * W, row = y * W;
      for (int x = 0; x < W; x++) {
        const int l = (x + W - 1) % W, r = (x + 1) % W;
        const int n = get_(in, up + l) + get_(in, up + x) + get_(in, up + r) + get_(in, row + l) + get_(in, row + r) +
                      get_(in, down + l) + get_(in, down + x) + get_(in, down + r);
        if (n == 3 || (n == 2 && get_(in, row + x))) { out[(row + x) >> 3] |= 1 << ((row + x) & 7); alive++; }
      }
    }
    return alive;
  }
  static void draw_(ui::Display &it, int) { ui::bits(it, cell_[front_]); }
 public:
  Life() : NeoApp("life") { cam = button = carry = picture = true; }
  void start() override { click(); lights_own(true); }
  void click() override { seeded_ = false; asked_ = now_ms; vision::vf_new = false; gen_ = 0; }
  void loop() override {
    stop_wheels();
    if (!seeded_) {
      if (vision::vf_new) memcpy(cell_[0], vision::vf_bits, sizeof(cell_[0]));
      else if (now_ms - asked_ > 2000 || !robot.camera_ok) for (auto &b : cell_[0]) b = (uint8_t) (esp_random() & esp_random());   // no camera
      else { show_text(main_panel(), "GAME OF LIFE", "smile!"); show_text(side_panel(), ""); return; }
      vision::vf_new = false;
      front_ = 0; gen_ = 0; seeded_ = true; t_ = now_ms;
    }
    if (now_ms - t_ >= 200) {
      t_ = now_ms;
      alive_ = step_(cell_[front_], cell_[1 - front_]);
      front_ = 1 - front_;
      gen_++;
      if (alive_ < 8 || gen_ > 600) click();       // everything died, or it settled down: a new picture
    }
    px_count(std::min(24, alive_ * 24 / 1500), lights::dim(lights::GREEN, 0.3f));
    ui::app_screen = true;
    main_panel().kind = Panel::DRAW;
    main_panel().draw = draw_;
    show_text(side_panel(), "GAME OF LIFE", "step " + std::to_string(gen_), "alive " + std::to_string(alive_), "USER2 = again");
  }
  void telemetry(Json &j) override { j.integer("gen", gen_).integer("alive", alive_); }
};

// ---------- 32. QR code: scan it to open the robot's page (or to join its own network when there is no Wi-Fi)
class QrApp : public NeoApp {
  static inline std::string text_;
  uint32_t t_ = 0;
  static void draw_(ui::Display &it, int) { if (ui::info.qr != nullptr && !text_.empty()) ui::info.qr(it, text_); }
 public:
  QrApp() : NeoApp("qr") { carry = true; }
  void start() override { t_ = 0; text_.clear(); }
  void loop() override {
    stop_wheels();
    if (t_ == 0 || now_ms - t_ > 2000) {
      t_ = now_ms;
      if (robot.link && !ui::info.ip.empty() && isdigit((unsigned char) ui::info.ip[0])) text_ = "http://" + ui::info.ip + "/";
      else text_ = "WIFI:S:" + std::string(esphome::App.get_name().c_str()) + " fallback;T:nopass;;";
    }
    ui::app_screen = true;
    main_panel().kind = Panel::DRAW;
    main_panel().draw = draw_;
    show_text(side_panel(), "SCAN ME", "with a phone", robot.link ? ui::info.ip : "to join my Wi-Fi");
  }
  void telemetry(Json &j) override { j.str("text", text_); }
};

// ---------- 33. a robot pet: pat it (USER2), it gets sad, cross, sleepy...
class Pet : public NeoApp {
  float joy_ = 70;
  uint32_t decay_ = 0, whine_ = 0, love_ = 0, cross_ = 0, burst_ = 0, lit_ = 0;
  int n_ = 0, mood_ = eyes::HAPPY;
  bool asleep_ = false;
 public:
  Pet() : NeoApp("pet") { button = carry = true; }
  void start() override { joy_ = 70; decay_ = whine_ = now_ms; love_ = cross_ = 0; n_ = 0; lights_own(true); }
  void click() override {
    if (now_ms - burst_ > 4000) { burst_ = now_ms; n_ = 0; }
    if (++n_ >= 6) { cross_ = now_ms + 3000; joy_ = std::max(0.0f, joy_ - 10); ask.tune = "grr:d=16,o=4,b=200:c,c#,c"; }   // too much!
    else { joy_ = std::min(100.0f, joy_ + 12); love_ = now_ms + 2500; ask.tune = "purr:d=32,o=6,b=200:e,g,e,g,c7"; }
  }
  void loop() override {
    using namespace eyes;
    stop_wheels();
    if (now_ms - lit_ > 1000) { lit_ = now_ms; const float l = robot.lightness(); asleep_ = l >= 0 && l < (asleep_ ? cfg.dark_below + 5 : cfg.dark_below); }
    if (now_ms - decay_ > 4000) { decay_ = now_ms; joy_ = clampf(joy_ + (asleep_ ? 1 : -1), 0, 100); }
    mood_ = now_ms < cross_ ? ANGRY : asleep_ ? SLEEPY : now_ms < love_ ? LOVE : joy_ >= 70 ? HAPPY : joy_ >= 25 ? NORMAL : TIRED;
    if (mood_ == TIRED && now_ms - whine_ > 20000) { whine_ = now_ms; ask.tune = "whine:d=8,o=6,b=100:e,d,c"; }
    show_eyes(mood_);
    const Rgb c = mood_ == SLEEPY ? Rgb{0.12f, 0.03f, 0.18f} : mood_ == ANGRY ? lights::RED : mood_ == LOVE ? Rgb{1, 0.2f, 0.5f}
                : mood_ == TIRED ? Rgb{0.05f, 0.1f, 0.5f} : Rgb{0.05f, 0.6f, 0.1f};
    px_count((int) (joy_ * 24 / 100 + 0.5f), c);
  }
  void telemetry(Json &j) override {
    static const char *const N[] = {"normal", "happy", "angry", "sad", "surprised", "love", "sleepy", "dizzy"};
    j.integer("joy", lroundf(joy_)).str("st", N[mood_]);
  }
};

// ---------- 34. colour Simon: the robot shows colours and notes; repeat them with cards in front of the camera
class CardSimon : public NeoApp {
  enum { PAUSE, SHOW, PLAY, WRONG, RIGHT } st_ = PAUSE;
  std::vector<int> seq_;
  vision::CardReader reader_;
  int at_ = 0, slot_ = -1, best_ = 0, lit_ = -1;
  uint32_t t_ = 0, pic_ = 0;
  static const char *name_(int c) { static const char *const N[] = {"red", "green", "blue", "yellow"}; return c < 0 ? "none" : N[c]; }
  void note_(int c) {
    static const char *const T[] = {"r:d=8,o=6,b=180:c", "g:d=8,o=6,b=180:e", "b:d=8,o=6,b=180:g", "y:d=8,o=7,b=180:c"};
    ask.tune = T[c];
  }
 public:
  CardSimon() : NeoApp("cardsimon") { cam = button = carry = true; }
  void start() override { click(); lights_own(true); if (!robot.camera_ok) note = "nocam"; }
  void click() override { seq_.clear(); st_ = PAUSE; t_ = now_ms; lit_ = -1; }     // a new game
  bool busy() const override { return st_ != PLAY; }
  void loop() override {
    static const Rgb C[4] = {lights::RED, lights::GREEN, lights::BLUE, {1, 0.6f, 0}};
    stop_wheels();
    switch (st_) {
      case PAUSE:
        lit_ = -1;
        if (now_ms - t_ < 1200) break;
        seq_.push_back(esp_random() % 4);
        st_ = SHOW; t_ = now_ms; slot_ = -1;
        break;
      case SHOW: {                                 // 0.5 s lit, 0.25 s dark each
        const int s = (now_ms - t_) / 750;
        if (s >= (int) seq_.size()) { st_ = PLAY; at_ = 0; t_ = now_ms; lit_ = -1; reader_.reset(); pic_ = vision::ana_seq; break; }
        if ((now_ms - t_) % 750 < 500) { if (s != slot_) { slot_ = s; lit_ = seq_[s]; note_(lit_); } } else lit_ = -1;
        break;
      }
      case PLAY:
        if (vision::ana_seq != pic_) {
          pic_ = vision::ana_seq;
          const int c = reader_.feed(vision::classify_colour((int) vision::col_r, (int) vision::col_g, (int) vision::col_b));
          if (c >= 0) {
            lit_ = c; t_ = now_ms;
            if (c != seq_[at_]) st_ = WRONG;
            else { note_(c); if (++at_ == (int) seq_.size()) { st_ = RIGHT; best_ = std::max(best_, (int) seq_.size()); ask.tune = "win:d=16,o=6,b=200:c,e,g,c7"; } }
          }
        }
        if (st_ == PLAY && now_ms - t_ > 12000) st_ = WRONG;
        if (st_ == WRONG) { t_ = now_ms; ask.tune = "lose:d=8,o=4,b=120:g,e,c"; }
        break;
      case WRONG: lit_ = (now_ms - t_) / 250 % 2 ? -1 : 0; if (now_ms - t_ > 2500) click(); break;
      case RIGHT: if (now_ms - t_ > 1000) { st_ = PAUSE; t_ = now_ms; } break;
    }
    px_clear();                                    // the front stays dark: its light would tint the cards
    if (lit_ >= 0) { px_ring(lights::R_RL, C[lit_]); px_ring(lights::R_RR, C[lit_]); if (st_ == SHOW) { px_ring(lights::R_FL, C[lit_]); px_ring(lights::R_FR, C[lit_]); } }
    show_text(main_panel(), "SIMON " + std::to_string(seq_.size()), st_ == PLAY ? "your turn: cards!" : st_ == WRONG ? "oops!" : st_ == RIGHT ? "YES!" : "watch me",
              st_ == PLAY || st_ == SHOW ? name_(lit_) : "", "best " + std::to_string(best_));
    show_panel_eyes(side_panel(), st_ == WRONG ? eyes::TIRED : st_ == RIGHT ? eyes::HAPPY : eyes::NORMAL);
  }
  void telemetry(Json &j) override {
    j.integer("round", seq_.size()).integer("at", at_).integer("best", best_).str("col", name_(lit_))
     .str("st", st_ == PLAY ? "yourturn" : st_ == WRONG ? "wrong" : st_ == RIGHT ? "right" : "watch");
  }
};

// ---------- 35. Wi-Fi treasure: hide and seek with radio waves
// No name = this robot is the treasure (it calls out on the network 4 times a second). The last 6 characters of
// another robot's Wi-Fi address (or a phone's) = hunt it: the radio listens to that one device and shows how strong.
namespace treasure {
static volatile uint8_t tgt[3] = {0, 0, 0};
static volatile int rssi_sum = 0, rssi_n = 0;
static bool listening = false;
static int sock = -1;
static void IRAM_ATTR on_frame(void *buf, wifi_promiscuous_pkt_type_t) {
  const auto *pkt = (const wifi_promiscuous_pkt_t *) buf;
  if (pkt->rx_ctrl.sig_len < 16) return;
  const uint8_t *a2 = pkt->payload + 10;           // frame control 2, duration 2, address 1 (6): then who sent it
  if (a2[3] != tgt[0] || a2[4] != tgt[1] || a2[5] != tgt[2]) return;
  rssi_sum = rssi_sum + pkt->rx_ctrl.rssi;
  rssi_n = rssi_n + 1;
}
inline bool parse(const std::string &s, uint8_t out[3]) {   // "86384c", "3c:71:bf:86:38:4c": the last 6 hex digits
  std::string hex;
  for (char c : s) if (isxdigit((unsigned char) c)) hex += c;
  if (hex.size() < 6) return false;
  hex = hex.substr(hex.size() - 6);
  for (int i = 0; i < 3; i++) out[i] = (uint8_t) strtol(hex.substr(i * 2, 2).c_str(), nullptr, 16);
  return true;
}
inline bool listen(const uint8_t t[3]) {
  tgt[0] = t[0]; tgt[1] = t[1]; tgt[2] = t[2];
  rssi_sum = 0; rssi_n = 0;
  if (listening) return true;
  wifi_promiscuous_filter_t f = {};
  f.filter_mask = WIFI_PROMIS_FILTER_MASK_DATA | WIFI_PROMIS_FILTER_MASK_MGMT;
  esp_wifi_set_promiscuous_filter(&f);
  esp_wifi_set_promiscuous_rx_cb(&on_frame);
  listening = esp_wifi_set_promiscuous(true) == ESP_OK;
  return listening;
}
inline int take() {                                // average since the last call, 0 = nothing heard
  const int n = rssi_n, sum = rssi_sum;
  rssi_n = 0; rssi_sum = 0;
  return n ? sum / n : 0;
}
inline void beacon() {
  if (sock < 0) {
    sock = ::lwip_socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) return;
    int yes = 1;
    ::lwip_setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes));
  }
  struct sockaddr_in to = {};
  to.sin_family = AF_INET;
  to.sin_port = htons(9);                          // the "discard" port: nobody answers
  to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
  ::lwip_sendto(sock, "treasure", 8, MSG_DONTWAIT, (struct sockaddr *) &to, sizeof(to));
}
inline void end() {
  if (listening) { esp_wifi_set_promiscuous(false); listening = false; }
  if (sock >= 0) { ::lwip_close(sock); sock = -1; }
}
}  // namespace treasure
class Treasure : public NeoApp {
  std::string want_, me_;
  bool hunt_ = false, mute_ = false, bad_ = false;
  uint32_t send_ = 0, take_ = 0, heard_ = 0, beep_ms_ = 0;
  int dbm_ = 0, n_ = 0;
 public:
  Treasure() : NeoApp("treasure") { joy = button = carry = true; }
  void start() override {
    lights_own(true);
    want_.clear(); hunt_ = bad_ = mute_ = false; dbm_ = n_ = 0; heard_ = 0;
    me_ = esphome::get_mac_address().substr(6);
  }
  void stop() override { treasure::end(); }
  void click() override { mute_ = !mute_; }
  bool busy() const override { return !hunt_; }     // hidden: it must stay on
  void loop() override {
    if (!hunt_) {
      stop_wheels();
      if (now_ms - send_ >= 250) { send_ = now_ms; treasure::beacon(); }
      for (int i = 0; i < 24; i++) lights::app_px[i] = (now_ms / 300 + i) % 2 ? lights::dim(lights::AMBER, 0.4f) : lights::BLACK;
      show_text(main_panel(), "I am the", "TREASURE!", "hide me");
      show_text(side_panel(), "find me:", me_, bad_ ? "(6 letters please)" : "");
      return;
    }
    joy_drive(0.6f);
    if (now_ms - take_ >= 500) {
      take_ = now_ms;
      const int r = treasure::take();
      if (r) { heard_ = now_ms; dbm_ = dbm_ ? (dbm_ * 2 + r) / 3 : r; }
      if (now_ms - heard_ > 4000) dbm_ = 0;        // not heard for 4 s: lost
      n_ = signal_leds(dbm_);
    }
    if (dbm_) px_count(n_, lights::dim(wheel_colour(n_ / 72.0f), 0.5f)); else px_all(Rgb{0.02f, 0.02f, 0.08f});
    if (!mute_ && dbm_ && now_ms - beep_ms_ >= (uint32_t) (1600 - n_ * 60)) { beep_ms_ = now_ms; beep(1500 + n_ * 40, 40); }
    show_big(main_panel(), dbm_ ? std::to_string(dbm_) : "--", "dBm");
    show_text(side_panel(), "hunting", want_, dbm_ ? hot(n_) : "can't hear it");
  }
  void cmd(const std::string &k, const std::string &v) override {
    if (k == "sound") mute_ = v != "1";
    if (k != "find") return;
    uint8_t t[3];
    want_ = v.substr(0, 17);
    bad_ = false; dbm_ = n_ = 0; heard_ = 0;
    treasure::end();
    hunt_ = !want_.empty() && treasure::parse(want_, t);
    if (hunt_) hunt_ = treasure::listen(t); else bad_ = !want_.empty();
  }
  void telemetry(Json &j) override {
    j.str("me", me_).str("want", hunt_ ? want_ : "").integer("dbm", dbm_).integer("n", n_)
     .str("st", bad_ ? "sixletters" : !hunt_ ? "treasure" : dbm_ == 0 ? "lost" : hot(n_));
  }
};

// ------------------------------------------------------------------ the list, switching, the loop
static std::vector<NeoApp *> list;
static NeoApp *cur = nullptr;
static NeoApp *home = nullptr;

inline void switch_to(NeoApp *a) {
  if (a == nullptr) return;
  if (cur != nullptr) cur->stop();
  // back to a clean robot before the next app starts
  robot.drive(0, 0);
  robot.app_l = robot.app_r = 0;
  for (auto &w : robot.app_w) w = 0;
  robot.app_wheels = robot.app_raw = robot.app_hazard = false;
  robot.app_catch_stop = robot.app_stop_event = false;
  robot.app_mood = -1;
  robot.app_tone = 0;
  lights_own(false);
  px_clear();
  ui::app_screen = false;
  ui::panel[0] = ui::panel[1] = Panel();
  siren = false;
  beep_until = 0;
  photo_wanted = false;
  bumper_latch = true;
  note = "";
  es.clear();
  tab.begin("t", 1, 4);
  robot.app_joy = a->joy;
  robot.app_cam = a->cam;
  robot.app_carry = a->carry;
  robot.app_button = a->button;
  robot.app_click = false;
  robot.app_on = a != home;
  if (robot.app_on && robot.demo != D_OFF) { robot.set_demo(D_OFF); ask.demo = D_OFF; }
  cur = a;
  cur->start();
  ESP_LOGI("apps", "App: %s", cur->id);
}
inline bool switch_to(const std::string &id) {
  for (NeoApp *a : list) if (id == a->id) { switch_to(a); return true; }
  return false;
}

// ---- what the web server task hands over to the loop
struct Msg { std::string k, v; int64_t us; };
static std::deque<Msg> inbox;
static float joy_x = 0, joy_y = 0;
static bool joy_new = false;
static std::string state_json = "{}";

inline void handle(const Msg &m) {
  cmd_us = m.us;
  robot.last_use = now_ms;                         // someone uses the robot
  if (m.k == "@app") { if (!switch_to(m.v)) switch_to(home); return; }
  if (m.k == "@stop") {
    if (cur != nullptr && strcmp(cur->id, "estop") == 0) cur->cmd("phone", ""); else if (robot.app_on) { estop("phone"); robot.drive(0, 0); }
    else robot.stop();                              // no app: the button stops a demo and hand driving too
    return;
  }
  if (m.k == "@clear") { es.clear(); return; }
  if (cur != nullptr && m.k == "click") { cur->click(); return; }
  if (cur != nullptr) cur->cmd(m.k, m.v);
}

inline void publish() {
  Board &b = robot.board;
  Json j;
  j.str("app", cur != nullptr ? cur->id : "home").num("bat", battery(), 2).integer("pct", robot.percent()).boolean("usb", b.on_usb)
   .num("vsys", b.v_sys, 2).integer("mm", dist_mm()).str("rs", range_name()).num("p", pitch(), 1).num("r", roll(), 1)
   .num("h", wrap180(heading()), 1).num("gz", b.yaw_rate, 1).num("g", b.accel_g, 2).num("lux", b.light, 0)
   .integer("bump", (b.pressed(B_FRONT_LEFT) ? 1 : 0) | (b.pressed(B_FRONT_RIGHT) ? 2 : 0) | (b.pressed(B_REAR_LEFT) ? 4 : 0) |
                    (b.pressed(B_REAR_RIGHT) ? 8 : 0))
   .integer("btn", (b.pressed(B_USER1) ? 1 : 0) | (b.pressed(B_USER2) ? 2 : 0)).integer("rssi", rssi())
   .integer("up", now_ms / 1000).str("es", es).integer("ml", lroundf(robot.l * 100)).integer("mr", lroundf(robot.r * 100))
   .boolean("cam", robot.camera_ok).str("note", note).integer("logn", tab.size()).boolean("gyro", gyro_ok());
  Json a;
  if (cur != nullptr) cur->telemetry(a);
  j.raw("a", a.done());
  std::string s = j.done();
  std::lock_guard<std::recursive_mutex> g(lock_);
  state_json.swap(s);
}

// called by robot.tick() every 20 ms
inline void tick(uint32_t now, float dt) {
  now_ms = now;
  {
    std::deque<Msg> todo;
    bool jn;
    float jx, jy;
    {
      std::lock_guard<std::recursive_mutex> g(lock_);
      todo.swap(inbox);
      jn = joy_new; jx = joy_x; jy = joy_y; joy_new = false;
    }
    for (const Msg &m : todo) handle(m);
    if (jn) robot.drive(jx, jy);                   // in a joystick app; any other app gives way to it
  }
  if (cur == nullptr) return;
  if (robot.app_on) {
    // safety, before the app moves: kept until Release
    const float fwd = robot.app_wheels ? 0 : (robot.app_l + robot.app_r) / 2;
    if (bumper_latch && ((fwd > 0.05f && board().front_hit()) || (fwd < -0.05f && board().rear_hit()))) estop("bumper");
    if (!cur->carry && gyro_ok() && board().tilt > 45) estop("tilt");
    if (robot.low_batt) estop("battery");
    if (robot.app_stop_event && strcmp(cur->id, "estop") != 0) { robot.app_stop_event = false; estop("button"); }
    if (robot.app_click) { robot.app_click = false; cur->click(); }
    cur->loop();
    // The page asks for news 4 times a second. Silence = phone locked, out of range or page closed: no wheels
    // without someone who can press STOP.
    const bool watched = (int32_t) (now - page_ms) < 3000;
    bool rolling = robot.app_l != 0 || robot.app_r != 0;
    for (float w : robot.app_w) rolling |= w != 0;
    if (rolling && !watched && !cur->unattended()) estop("link");
    if (!es.empty()) { stop_wheels(); for (auto &w : robot.app_w) w = 0; }
    if (cur->busy() || watched) robot.last_use = now;
  }
  robot.app_tone = siren ? ((now / 250) % 2 ? 1400.0f : 700.0f) : now < beep_until ? beep_hz : 0;
  static uint32_t last_pub = 0;
  if (now - last_pub >= 100) { last_pub = now; publish(); }
}

// called by the camera (on_image): keeps a photo, and feeds the picture analysis. True = frame used.
inline bool on_frame(const uint8_t *d, size_t len) {
  if (!robot.app_on || cur == nullptr || !cur->cam) return false;
  if (photo_wanted) { photo_wanted = false; photo_add(d, len); }
  vision::submit(d, len, cur->picture ? vision::JOB_VIEWFINDER : vision::JOB_ANALYSE, robot.standing());
  return true;
}

// ------------------------------------------------------------------ the web server side (its own task)
class Handler : public AsyncWebHandler {
 public:
  bool canHandle(AsyncWebServerRequest *req) const override {
    char b[AsyncWebServerRequest::URL_BUF_SIZE];
    const auto u = req->url_to(b);
    return u.size() >= 4 && strncmp(u.c_str(), "/neo", 4) == 0;
  }
  void handleBody(AsyncWebServerRequest *, uint8_t *data, size_t len, size_t index, size_t total) override {
    if (index == 0) body_.clear();
    if (body_.size() + len <= 4096) body_.append((const char *) data, len);   // a mission program
  }
  void handleRequest(AsyncWebServerRequest *req) override {
    const int64_t us = esp_timer_get_time();
    page_ms = millis();
    char b[AsyncWebServerRequest::URL_BUF_SIZE];
    const auto ref = req->url_to(b);
    const std::string url(ref.c_str(), ref.size());
    std::string body;
    body.swap(body_);
    if (url == "/neo" || url == "/neo/") {
      auto *r = req->beginResponse(200, "text/html; charset=utf-8", (const uint8_t *) NEO_APPS_PAGE, sizeof(NEO_APPS_PAGE) - 1);
      req->send(r);
      return;
    }
    if (url == "/neo/state") { std::string s; { std::lock_guard<std::recursive_mutex> g(lock_); s = state_json; } json_(req, s); return; }
    if (url == "/neo/log") {
      size_t len;
      char *text = tab.csv(len);
      if (text == nullptr) { req->send(503, "text/plain", "out of memory"); return; }
      auto *r = req->beginResponse(200, "text/csv", (const uint8_t *) text, len);
      r->addHeader("Cache-Control", "no-store");
      req->send(r);                                // sent when this returns
      heap_caps_free(text);
      return;
    }
    if (url == "/neo/photo") {
      uint8_t *jpg = nullptr;                      // a copy: the robot may drop the photo meanwhile
      size_t len = 0;
      {
        std::lock_guard<std::recursive_mutex> g(lock_);
        const int i = req->hasArg("i") ? atoi(req->arg("i").c_str()) : -1;
        const int k = i < 0 ? (int) photos.size() - 1 : i;
        if (k >= 0 && k < (int) photos.size()) {
          len = photos[k].len;
          jpg = (uint8_t *) heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
          if (jpg != nullptr) memcpy(jpg, photos[k].buf, len);
        }
      }
      if (jpg == nullptr) { req->send(404, "text/plain", "no photo"); return; }
      req->send(req->beginResponse(200, "image/jpeg", (const uint8_t *) jpg, len));
      heap_caps_free(jpg);
      return;
    }
    {
      std::lock_guard<std::recursive_mutex> g(lock_);
      if (url == "/neo/drive") {
        joy_x = clampf(strtof(req->arg("x").c_str(), nullptr), -1, 1);
        joy_y = clampf(strtof(req->arg("y").c_str(), nullptr), -1, 1);
        joy_new = true;
      } else if (url == "/neo/app") inbox.push_back({"@app", req->arg("id"), us});
      else if (url == "/neo/stop") inbox.push_back({"@stop", "", us});
      else if (url == "/neo/clear") inbox.push_back({"@clear", "", us});
      else if (url == "/neo/cmd") {
        const std::string v = req->hasArg("v") && !req->arg("v").empty() ? req->arg("v") : body;
        if (inbox.size() < 40) inbox.push_back({req->arg("k"), v, us});
      } else { req->send(404, "text/plain", "not found"); return; }
    }
    json_(req, "{\"ok\":true}");
  }

 protected:
  static void json_(AsyncWebServerRequest *req, const std::string &s) {
    auto *r = req->beginResponse(200, "application/json", s);
    r->addHeader("Cache-Control", "no-store");
    req->send(r);
  }
  std::string body_;
};

static void IRAM_ATTR on_io_irq(void *) { io_irq_us = esp_timer_get_time(); }

// once, at the end of the boot
inline void begin() {
  pref = esphome::global_preferences->make_preference<Saved>(esphome::fnv1_hash("neo_apps"));
  if (!pref.load(&saved) || !(saved.cmps > 1 && saved.cmps < 500)) saved = Saved();
  run_pref = esphome::global_preferences->make_preference<LastRun>(esphome::fnv1_hash("neo_battery_run"));
  if (!run_pref.load(&last_run)) last_run = LastRun();
  list = {home = new Home(), new DriveApp(), new TelemetryApp(), new StatusApp(), new LightsApp(), new EstopApp(),
          new DistLab(), new LightLog(), new Incline(), new WifiMap(), new MotorBench(), new SpeedTest(), new Endurance(),
          new Avoid(), new Parking(), new Straight(), new Turns(), new Radar(), new Follow(), new LineFollow(), new Colors(),
          new Guard(), new LiftAlarm(), new Bumps(), new Timelapse(), new Replay(), new Mission(),
          new Chameleon(), new WifiHunt(), new BinClock(), new BinQuiz(), new Life(), new QrApp(), new Pet(), new CardSimon(), new Treasure()};
  switch_to(home);
  robot.app_tick = tick;
  robot.app_end = [] { switch_to(home); };
  // the XL9535 pulls IO13 low when an input changes: the time of a bumper hit, to the microsecond
  gpio_config_t io = {};
  io.pin_bit_mask = 1ULL << PIN_IO_INT;
  io.mode = GPIO_MODE_INPUT;
  io.pull_up_en = GPIO_PULLUP_ENABLE;
  io.intr_type = GPIO_INTR_NEGEDGE;
  gpio_config(&io);
  gpio_install_isr_service(0);                     // already installed is fine
  gpio_isr_handler_add(PIN_IO_INT, on_io_irq, nullptr);
  esphome::web_server_base::global_web_server_base->add_handler(new Handler());
  ESP_LOGI("apps", "%d apps, page on /neo/", (int) list.size() - 1);
}

}  // namespace neo::apps

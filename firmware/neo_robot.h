// neo_robot.h - what the robot does: driving, safety, demos, buttons, battery.
//
// The YAML copies its settings into "cfg", calls robot.tick() every 20 ms and then plays the
// tune / changes the demo that the robot asked for in "ask". Nothing here blocks.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "esp_random.h"
#include "neo_board.h"
#include "neo_eyes.h"
#include "neo_games.h"
#include "neo_lights.h"
#include "neo_vision.h"

namespace neo {

static const char *const TAG = "robot";

enum Demo : int { D_OFF = 0, D_EXPLORER, D_MOTH, D_GUARD, D_FOLLOW, D_LEASH, D_TURTLE, D_SUMO, D_SIMON, D_THEREMIN, D_DANCE, D_MAX,
                  D_LINE, D_CARDS, D_MAZE, D_HUNT, D_CODER, D_JEDI, D_COUNT };
static const char *const DEMO_NAMES[D_COUNT] = {"Ready", "Explorer", "Moth", "Guard dog", "Follow", "Keep distance",
                                                "Turtle", "Sumo", "Simon", "Theremin", "Dance", "Max power",
                                                "Line follower", "Colour cards", "Maze", "Colour hunt", "Card coder", "Jedi"};

struct Config {
  float speed = 0.6f;            // 0..1
  float timeout_s = 1;           // stop when no drive command arrives
  float stop_cm = 12, slow_cm = 45;
  float motor_volts = 3.4f;      // average the 3 V motors may get, before the driver's own drop
  float motor_start = 0.22f;     // duty where the wheels just start to turn
  bool invert[4] = {false, false, false, false};
  bool guard = true;             // slow down and stop in front of obstacles
  bool bumper = true;            // a pressed bumper blocks that direction
  bool straight = true;          // hold the heading with the gyro
  bool auto_dark = true;         // lights on in the dark
  bool eyes_follow = true, eyes_mirror = false;
  bool morse_key = false;        // USER2 is a Morse key
  bool max_buzzer = false;
  int eyes_mood = -1;            // -1 = automatic
  float dark_below = 12;         // light level that counts as dark
  float guard_sens = 15, leash_cm = 25;
  float cm_s = 25, deg_s = 200;  // turtle, without a gyro
  float idle_off_min = 10;       // 0 = never
  int sensor = 0;                // 0 automatic, 1 VL53L0X, 2 HC-SR04P
  int lights = 0;
  bool headlights = false;
  bool line_white = false;       // line follower: a light line on a dark floor
  int hunt = 0;                  // colour hunt: vision::Colour
  std::string program;           // turtle
};
static Config cfg;

struct Ask {                     // requests to the YAML, taken once
  std::string tune;
  int demo = -1;
  int speed = -1;                // percent
  bool photo = false, lights_next = false, prod_test = false, sleep = false, stopped = false;
  std::string turtle;            // status line
  std::string program;           // new Turtle program, from the Card coder (then it is run)
  int motor_start = -1;          // percent, from the motor test bench app
  int invert = -1;               // wheel whose "reversed" switch the motor test bench flips
  int headlights = -1;           // 0 / 1, from the car lights app
};
static Ask ask;

class Robot {
 public:
  Board board;
  float x = 0, y = 0;            // command: x -1 left .. 1 right, y -1 back .. 1 forward
  float l = 0, r = 0;            // what the wheels do now, -1 .. 1
  int demo = D_OFF, state = 0;
  std::string message = "Ready";
  float distance = NAN;          // cm, NAN = nothing in range
  float tof_cm = NAN;            // set by the YAML
  bool tof_ok = false;
  bool link = false, link_lost = false;
  bool fallen = false, low_batt = false, empty = false;
  int alarms = 0;
  int photo = -2;                // 3..1 countdown, 0 flash, -1 photo on screen, -2 idle
  bool camera_ok = false;
  float tone_hz = 0;             // tone wanted now (games), 0 = none
  float pan = 0, tilt = 0, servo3 = 0, servo4 = 0;   // degrees, -90 .. 90
  int next_demo = 0;             // being chosen with USER1
  uint32_t choose_ms = 0;
  uint32_t dizzy_until = 0, happy_until = 0, surprised_until = 0, last_use = 0, test_t0 = 0, going_off = 0;
  // Live map: where the robot thinks it is. x right, y ahead (cm); heading in degrees, + = right, 0 = the start.
  float map_x = 0, map_y = 0, map_h = 0;
  int map_bumps = 0;
  void map_reset() { map_x = map_y = map_h = 0; map_bumps = 0; }
  uint32_t range_seq = 0;        // counts the distance readings (the YAML counts the VL53L0X ones)

  // ---- the apps of the Apps page (neo_apps.h). While one runs (app_on), it drives the wheels itself:
  // no obstacle braking, bumper blocking or gyro straight line here, the app does what it teaches.
  bool app_on = false;
  bool app_joy = false;           // the app is driven with the joystick
  bool app_catch_stop = false;    // stop() is an event for the app (emergency stop app), not the end of it
  bool app_stop_event = false;
  float app_l = 0, app_r = 0;     // left and right wheels, -1 .. 1
  bool app_wheels = false, app_raw = false;   // one value per wheel; raw = without the start lift
  float app_w[4] = {0, 0, 0, 0};
  bool app_lights = false;        // the app draws the NeoPixels (lights::app_px)
  bool app_hazard = false;
  bool app_cam = false;           // the app needs camera frames
  bool app_carry = false;         // the app is made to be carried or tipped (inclinometer, alarms...): no "I fell over"
  bool app_button = false;        // the app uses USER2: a short press is app_click, not the horn
  bool app_click = false;
  int app_mood = -1;              // eyes, -1 = as usual
  float app_tone = 0;             // buzzer, Hz
  void (*app_tick)(uint32_t now, float dt) = nullptr;
  void (*app_end)() = nullptr;    // a person took over: back to the apps' home

  void begin(I2CBus *bus) {
    gpio_reset_pin(GPIO_NUM_4);
    gpio_set_direction(GPIO_NUM_4, GPIO_MODE_INPUT);
    board.begin(bus);
  }

  // ---------------------------------------------------------------- commands
  void drive(float nx, float ny) {               // from a person: a demo gives way
    if (demo != D_OFF && (nx != 0 || ny != 0)) { ask.demo = D_OFF; end_demo_(); }
    if (app_on && !app_joy && (nx != 0 || ny != 0) && app_end) app_end();   // so does an app
    go_(nx, ny);
    if (nx != 0 || ny != 0) last_use = clock_();
  }
  void stop() {
    if (demo != D_OFF) { ask.demo = D_OFF; end_demo_(); }
    if (app_on) { if (app_catch_stop) app_stop_event = true; else if (app_end) app_end(); }
    go_(0, 0);
    test_wheel_ = -1;
    gesture_ = 0;
    ask.stopped = true;
  }
  void link_dropped() {                          // demos are not remote controlled: they go on
    if (demo != D_OFF || (x == 0 && y == 0)) return;
    link_lost = true;
    go_(0, 0);
    link_lost = true;
    ask.stopped = true;
    ask.tune = "lost:d=8,o=5,b=160:g,c";
  }
  void spin_wheel(int w) { test_wheel_ = w; test_wheel_ms_ = clock_(); last_use = test_wheel_ms_; }
  void gesture(int g) { gesture_ = g; gesture_ms_ = clock_(); }     // 1 nod (yes), 2 shake (no)
  void horn() { ask.tune = "horn:d=8,o=6,b=200:c,8p,4c"; happy_until = clock_() + 1500; }

  void set_demo(int d) {
    const uint32_t now = clock_();
    if (d == demo) return;
    end_demo_();
    if (d != D_OFF && app_on && app_end) app_end();   // a demo and an app never run together
    ask.demo = -1;                               // a "stop" from a moment ago must not end the new demo
    demo = d;
    state = 0;
    t0_ = start_ = now;
    span_ = rnd_(4000, 9000);
    dir_ = (esp_random() & 1) ? 1 : -1;
    front_bump_ = rear_bump_ = 0;
    best_ = prev_ = -1;
    turns_ = 0;
    alarm_ms_ = 0;
    armed_ = now + 5000;                         // 5 s to walk away from the guard dog
    vision::motion_avg = vision::motion_score = 0;
    vision::track_reset = true;
    vision::hunt_target = d == D_HUNT ? cfg.hunt : -1;
    if (d == D_LINE) { vision::line_dark = !cfg.line_white; vision::line_thr_user = 0; }
    seq_ = vision::ana_seq;
    votes_ = laps_ = 0; vote_ = vision::COL_NONE; lap_ms_ = finish_ms_ = lap_best_ = 0;
    cards_.clear(); reader_.reset(); click_ = false;
    last_use = now;
    go_(0, 0);
    message = d == D_OFF ? "Ready" : DEMO_NAMES[d];
    if (d == D_SUMO) ask.tune = "sumo:d=4,o=5,b=60:c,c,c,2c6";
    if (d == D_SIMON) { simon::start(now); ask.tune = "simon:d=16,o=6,b=180:c,e,g,c7"; }
    if (d == D_DANCE) ask.tune = "dance:d=8,o=6,b=250:c,e,g,e,c,e,g,e,d,f,a,f,d,f,a,f,c,e,g,e,c,e,g,e,g,f,e,d,4c,4c7";
    ESP_LOGI(TAG, "Demo: %s", DEMO_NAMES[d]);
  }

  // ---------------------------------------------------------------- every 20 ms
  void tick() {
    const uint32_t now = millis();
    const float dt = clampf((now - last_tick_) / 1000.0f, 0.001f, 0.2f);
    last_tick_ = now;
    in_tick_ = true;
    slot_++;
    board.find_missing(now);
    board.read_inputs();
    if (slot_ % 2 == 0) board.read_imu(l == 0 && r == 0 && now - stopped_ms_ > 800);
    if (slot_ % 3 == 0) board.read_adc();
    const bool sonar = cfg.sensor == 2 || (cfg.sensor == 0 && !tof_ok);
    if (sonar && slot_ % 5 == 0) { board.read_sonar(now); range_seq++; }
    distance = sonar ? board.sonar_cm : tof_cm;

    buttons_(now);
    battery_(now);
    motion_(now);
    morse_(now);
    if (demo != D_OFF && !going_off) demo_(now);
    if (app_tick != nullptr && !going_off) app_tick(now, dt);
    steer_(now, dt);
    map_(dt);
    servos_(now, dt);
    scene_(now);
    tone_(now);
    in_tick_ = false;
  }

  bool standing() const { return l == 0 && r == 0; }
  bool alarm(uint32_t now) const { return alarm_ms_ != 0 && now - alarm_ms_ < 4500; }
  float lightness() const { return std::isnan(board.light) ? vision::light_level() : board.light; }
  int percent() const { return Board::percent(rest_v_); }
  bool battery_known() const { return !std::isnan(rest_v_) && rest_v_ > 2.5f; }
  uint32_t demo_ms() const { return clock_() - start_; }
  bool camera_wanted() const { return demo == D_GUARD || demo == D_FOLLOW || demo == D_JEDI || demo == D_MAX || analysing() || (app_on && app_cam); }
  // demos that steer by colours or by the line: the picture goes to vision::analyse()
  bool analysing() const { return demo == D_LINE || demo == D_CARDS || demo == D_HUNT || demo == D_CODER; }

  // what the eyes show
  int mood(uint32_t now) const {
    using namespace eyes;
    if (going_off) return SLEEPY;
    if (app_on && app_mood >= 0) return app_mood;
    if (cfg.eyes_mood >= 0) return cfg.eyes_mood;
    if (now < dizzy_until || fallen) return DIZZY;
    if (alarm(now)) return ANGRY;
    if (now < surprised_until) return SURPRISED;
    if (now < happy_until) return HAPPY;
    if (low_batt || link_lost) return TIRED;
    switch (demo) {
      case D_EXPLORER: case D_DANCE: case D_THEREMIN: case D_CARDS: case D_LINE: return HAPPY;
      case D_MOTH: case D_HUNT: return LOVE;
      case D_JEDI: return SURPRISED;
      case D_SUMO: return ANGRY;
      case D_GUARD: return (now / 4000) % 2 ? NORMAL : TIRED;
      case D_SIMON: return simon::state == simon::LOST ? TIRED : simon::state == simon::GOOD ? HAPPY : NORMAL;
      case D_OFF: break;
      default: return NORMAL;
    }
    return now - last_use > 90000 ? SLEEPY : NORMAL;
  }
  // The screens face you, so the robot's right is the screen's left.
  bool look(uint32_t now, float &sx, float &sy) const {
    const bool seen = standing() && cfg.eyes_follow && now - vision::track_ms < 1200 && vision::track_ms != 0;
    if (!standing()) { sx = clampf((r - l) * 0.9f, -1, 1); sy = -(l + r) / 4; }
    else if (seen) { sx = -vision::track_x; sy = vision::track_y * 0.8f; }
    else return false;
    if (cfg.eyes_mirror) sx = -sx;
    return true;
  }

 protected:
  // One time for a whole tick. If a step read the clock again it could get a time after "now",
  // and "now - then" would wrap round to 49 days.
  uint32_t clock_() const { return in_tick_ ? last_tick_ : millis(); }
  bool in_tick_ = false;
  static uint32_t rnd_(uint32_t lo, uint32_t hi) { return lo + esp_random() % (hi - lo); }
  static float ramp_(float cur, float want, float step) {
    // speed up gently; slow down, stop and reverse at once
    if (want == 0 || cur * want < 0) cur = 0;
    if (fabsf(want) <= fabsf(cur)) return want;
    return want > cur ? fminf(cur + step, want) : fmaxf(cur - step, want);
  }
  // The robot's own safety stops the wheels. A running app stays open: it shows why, and keeps its measurements.
  void halt_() {
    if (!app_on) { stop(); return; }
    go_(0, 0);
    test_wheel_ = -1;
    ask.stopped = true;
  }
  void go_(float nx, float ny) {
    x = clampf(nx, -1, 1);
    y = clampf(ny, -1, 1);
    cmd_ms_ = clock_();
    if (nx != 0 || ny != 0) link_lost = false;
  }
  void finish_() { go_(0, 0); ask.demo = D_OFF; end_demo_(); }
  void end_demo_() {
    if (demo == D_SIMON) simon::end();
    demo = D_OFF;
    vision::hunt_target = -1;
    alarm_ms_ = 0;
    tone_hz = 0;
    message = "Ready";
  }

  // ---------------------------------------------------------------- buttons and bumpers
  void buttons_(uint32_t now) {
    static const Input BUMP[4] = {B_FRONT_LEFT, B_FRONT_RIGHT, B_REAR_RIGHT, B_REAR_LEFT};   // ring order
    pad_ = pad_held_ = -1;
    for (int i = 0; i < 4; i++) {
      const bool d = board.pressed(BUMP[i]);
      if (d) pad_held_ = i;
      if (d && !bump_down_[i] && now - bump_ms_[i] > 120) {
        bump_ms_[i] = now;
        pad_ = i;
        last_use = now;
        map_bumps++;
        if (i < 2) front_bump_ |= 1 << i; else rear_bump_ |= 1 << (i - 2);
        if (demo != D_SIMON) {
          surprised_until = now + 1200;
          if (demo != D_SUMO && demo != D_MAX) ask.tune = "bump:d=16,o=5,b=200:c,c";
        }
      }
      bump_down_[i] = d;
    }

    // USER1: stop whatever runs. Otherwise each press picks the next demo; it starts 2 s after the last press.
    const bool u1 = board.pressed(B_USER1);
    if (u1 && !u1_) {
      last_use = now;
      if (demo != D_OFF || !standing()) { stop(); next_demo = 0; ask.tune = "stop:d=16,o=5,b=200:g,c"; }
      else {
        next_demo = next_demo == D_DANCE ? D_LINE : next_demo % (D_COUNT - 1) + 1;   // Max power only from the web page
        choose_ms = now;
        ask.tune = "tick:d=32,o=7,b=200:c";
      }
    }
    u1_ = u1;
    if (next_demo != 0 && !u1 && now - choose_ms > 2000) {
      set_demo(next_demo);
      ask.demo = next_demo;                      // the web page follows
      next_demo = 0;
    }

    // USER2: short = horn, 1 s = next light show, 3 s = quick test. In Morse mode it is the key.
    const bool u2 = board.pressed(B_USER2);
    if (u2 && !u2_) { u2_ms_ = now; last_use = now; if (cfg.morse_key) morse::key_down(now); }
    if (!u2 && u2_) {
      const uint32_t t = now - u2_ms_;
      if (cfg.morse_key) { morse::key_up(now, unit_()); morse_dirty = true; }
      else if (t < 700 && demo == D_CODER) click_ = true;
      else if (t < 700 && app_on && app_button) app_click = true;
      else if (t < 700) horn();
      else if (t < 2500) { ask.lights_next = true; ask.tune = "show:d=16,o=6,b=200:g,c7"; }
      else if (t < 10000) ask.prod_test = true;
    }
    u2_ = u2;

    // Power button SW2: hold 2 s to switch off (it can only be off once the button is released)
    if (board.soft_power && !going_off) {
      const bool p = board.pressed(B_POWER);
      if (!p) { power_ms_ = 0; power_armed_ = true; }        // the press that switched it on does not count
      else if (power_armed_) {
        if (power_ms_ == 0) power_ms_ = now;
        else if (now - power_ms_ > 2000) switch_off(now, "Goodbye!");
      }
    }
    if (going_off && now - going_off > 1500 && !released_) {
      released_ = true;
      if (board.soft_power) board.power_off();
      else ask.sleep = true;                     // slide switch: only deep sleep is possible
    }
  }

 public:
  void switch_off(uint32_t now, const char *why) {
    if (going_off) return;
    stop();
    going_off = now == 0 ? 1 : now;
    released_ = false;
    message = why;
    ask.tune = "bye:d=8,o=6,b=180:g,e,c";
    ESP_LOGW(TAG, "Switching off: %s", why);
  }
  bool morse_dirty = false;
  float wpm = 10;

 protected:
  uint32_t unit_() const { return (uint32_t) (1200 / fmaxf(5, wpm)); }

  // ---------------------------------------------------------------- battery
  void battery_(uint32_t now) {
    if (std::isnan(board.v_sys) || board.v_sys < 2.5f) {     // no ADC, or its divider is not fitted yet
      rest_v_ = NAN; low_batt = empty = false; low_ms_ = empty_ms_ = 0;
      return;
    }
    // the charge is read when the motors rest: under load the voltage sags
    if (standing() && now - stopped_ms_ > 1500) {
      const float v = board.v_bat > 2.5f ? board.v_bat : board.v_sys;
      rest_v_ = std::isnan(rest_v_) ? v : rest_v_ + (v - rest_v_) * 0.01f;
    }
    if (board.on_usb) { low_batt = empty = false; low_ms_ = empty_ms_ = 0; return; }
    if (board.v_sys < 3.4f) { if (low_ms_ == 0) low_ms_ = now; } else if (!low_batt) low_ms_ = 0;
    if (!low_batt && low_ms_ != 0 && now - low_ms_ > 5000) {
      low_batt = true;
      if (demo != D_MAX) halt_();
      message = "Battery low";
      ESP_LOGW(TAG, "Battery low (%.2f V): motors off", board.v_sys);
    }
    if (low_batt && board.v_sys > 3.65f) { low_batt = false; low_ms_ = 0; message = "Ready"; }
    if (low_batt && now - low_beep_ > 30000) { low_beep_ = now; ask.tune = "low:d=16,o=5,b=140:c,p,c"; }
    if (board.v_sys < 3.25f) { if (empty_ms_ == 0) empty_ms_ = now; } else empty_ms_ = 0;
    if (empty_ms_ != 0 && now - empty_ms_ > 10000) { empty = true; switch_off(now, "Battery empty"); }
    // nobody plays with it: save the battery
    if (cfg.idle_off_min > 0 && demo == D_OFF && standing() && now - last_use > (uint32_t) (cfg.idle_off_min * 60000))   // busy apps touch last_use
      switch_off(now, "Asleep");
  }

  // ---------------------------------------------------------------- falls and shakes
  void motion_(uint32_t now) {
    if (!board.imu_ready) { fallen = false; fall_ms_ = up_ms_ = 0; return; }
    if (board.tilt > 55) { if (fall_ms_ == 0) fall_ms_ = now; up_ms_ = 0; }
    else { fall_ms_ = 0; if (board.tilt < 30) { if (up_ms_ == 0) up_ms_ = now; } else up_ms_ = 0; }
    const bool carried = app_on && app_carry;
    if (!fallen && fall_ms_ != 0 && now - fall_ms_ > 300) {
      fallen = true;                               // the wheels stay off in any case
      halt_();
      if (!carried) {
        message = "Help! I fell over";
        ask.tune = "sos:d=16,o=6,b=140:c,c,c,8p,8c,8c,8c,8p,c,c,c";
      }
    }
    if (fallen && up_ms_ != 0 && now - up_ms_ > 500) {
      fallen = false;
      if (!carried) {
        message = "Thank you!";
        happy_until = now + 3000;
        ask.tune = "thanks:d=16,o=6,b=180:c,e,g,c7";
      }
    }
    if (!carried && standing() && board.jerk > 0.9f && now > dizzy_until && now - stopped_ms_ > 1500 && demo != D_SIMON) {
      if (++shakes_ >= 3) {
        shakes_ = 0;
        dizzy_until = now + 3500;
        last_use = now;
        ask.tune = "dizzy:d=16,o=6,b=200:e,d#,e,d#,d,c#,c";
      }
    } else if (now - shake_ms_ > 1500) { shake_ms_ = now; shakes_ = 0; }
  }

  // ---------------------------------------------------------------- Morse
  void morse_(uint32_t now) {
    if (cfg.morse_key && morse::tick(now, unit_(), u2_)) morse_dirty = true;
    if (morse::sending_index < 0 || (int32_t) (now - morse::beat_end) < 0) return;
    if (morse::beat >= morse::beats.size()) { morse::sending_index = -1; morse_on_ = false; return; }
    const morse::Beat &b = morse::beats[morse::beat++];
    morse::beat_end = now + b.units * unit_();
    morse::sending_index = b.char_index;
    morse_on_ = b.on;
  }

 public:
  void morse_send(const std::string &text) {
    morse::prepare(text);
    if (morse::beats.empty()) return;
    morse::sending_index = 0;
    morse::beat_end = clock_() + 300;
    last_use = clock_();
  }

 protected:
  // ---------------------------------------------------------------- from command to wheels
  void steer_(uint32_t now, float dt) {
    if ((x != 0 || y != 0) && now - cmd_ms_ > (uint32_t) (cfg.timeout_s * 1000)) {
      ESP_LOGI(TAG, "No command for %.1f s: stop", cfg.timeout_s);
      if (app_on) go_(0, 0); else stop();        // an app goes on, only the joystick is let go
    }
    if (app_on && test_wheel_ < 0) { app_steer_(now, dt); return; }
    float cx = x, cy = y;
    if (fallen || going_off || (low_batt && demo != D_MAX)) cx = cy = 0;
    const bool rough = demo == D_SUMO || demo == D_MAX;      // these are meant to touch things
    blocked = false;
    if (cfg.guard && !rough && demo != D_LEASH && cy > 0 && !std::isnan(distance)) {
      if (distance < cfg.stop_cm) { cy = 0; blocked = true; }
      else if (distance < cfg.slow_cm) cy *= clampf(0.35f + 0.65f * (distance - cfg.stop_cm) / (cfg.slow_cm - cfg.stop_cm), 0.35f, 1);
    }
    if (cfg.bumper && !rough) {                  // you can still drive away from the obstacle
      // the switch springs back when the robot stops: remember the hit until the command changes
      if (board.front_hit()) front_block_ = true; else if (y <= 0) front_block_ = false;
      if (board.rear_hit()) rear_block_ = true; else if (y >= 0) rear_block_ = false;
      if (cy > 0 && front_block_) { cy = 0; blocked = true; }
      if (cy < 0 && rear_block_) { cy = 0; blocked = true; }
    }
    // hold the heading when driving straight
    if (cfg.straight && board.imu_ready && cy != 0 && fabsf(cx) < 0.04f) {
      if (!holding_ && (now - turn_ms_ > 400 || fabsf(board.yaw_rate) < 25)) { holding_ = true; heading_ = board.yaw; }
      if (demo == D_TURTLE && gyro_turtle_) { holding_ = true; heading_ = goal_; }
      if (holding_) {                            // positive error = drifted left: steer right
        const float err = board.yaw - heading_, way = cy < 0 ? -1 : 1;
        trim_ = clampf(trim_ + err * way * 0.05f * dt, -0.25f, 0.25f);   // learns that one side is weaker
        cx = clampf(err * 0.025f + board.yaw_rate * 0.001f + trim_ * way, -0.35f, 0.35f);
      }
    } else {
      holding_ = false;
      if (cx != 0) turn_ms_ = now;
    }
    float wl = cy + cx, wr = cy - cx;
    const float m = fmaxf(fabsf(wl), fabsf(wr));
    if (m > 1) { wl /= m; wr /= m; }
    const float speed = demo == D_SUMO ? 1 : cfg.speed;
    const bool was = !standing();
    l = ramp_(l, wl * speed, dt * 2.5f);
    r = ramp_(r, wr * speed, dt * 2.5f);
    if (was && standing()) stopped_ms_ = now;

    if (test_wheel_ >= 0) {                      // one wheel for a second, to check its direction
      if (now - test_wheel_ms_ > 1000 || fallen) { test_wheel_ = -1; board.coast(); }
      else for (int i = 0; i < 4; i++) board.wheel((Wheel) i, i == test_wheel_ ? duty_(0.6f) * (cfg.invert[i] ? -1 : 1) : 0);
      return;
    }
    if (standing()) {
      if (now - stopped_ms_ < 600 && stopped_ms_ != 0) board.brake(); else board.coast();
      return;
    }
    const float v[4] = {l, r, l, r};             // FL FR RL RR
    for (int i = 0; i < 4; i++) board.wheel((Wheel) i, duty_(v[i]) * (cfg.invert[i] ? -1 : 1));
  }
  // An app drives: its wheel values go to the motors, only the robot's own safety stays (fallen, switching
  // off, battery low). The same acceleration ramp and motor voltage limit as for driving by hand.
  void app_steer_(uint32_t now, float dt) {
    const bool hold = fallen || going_off || (low_batt && demo != D_MAX);
    blocked = false;
    holding_ = false;
    const bool was = !standing();
    if (app_wheels) {                            // one value per wheel (motor test bench)
      float m = 0;
      for (float v : app_w) m = fmaxf(m, fabsf(v));
      l = r = hold ? 0 : m;                      // standing() must know: the gyro calibrates only at rest
      if (was && standing()) stopped_ms_ = now;
      if (!standing()) {
        const float vs = board.v_sys > 2.8f ? board.v_sys : 4.1f, lim = clampf(cfg.motor_volts / vs, 0.3f, 1);
        for (int i = 0; i < 4; i++) {
          const float v = clampf(app_w[i], -1, 1), d = app_raw ? v * lim : duty_(v);
          board.wheel((Wheel) i, d * (cfg.invert[i] ? -1 : 1));
        }
        return;
      }
    } else {
      l = ramp_(l, hold ? 0 : clampf(app_l, -1, 1), dt * 2.5f);
      r = ramp_(r, hold ? 0 : clampf(app_r, -1, 1), dt * 2.5f);
      if (was && standing()) stopped_ms_ = now;
      if (!standing()) {
        const float v[4] = {l, r, l, r};         // FL FR RL RR
        for (int i = 0; i < 4; i++) board.wheel((Wheel) i, duty_(v[i]) * (cfg.invert[i] ? -1 : 1));
        return;
      }
    }
    if (now - stopped_ms_ < 600 && stopped_ms_ != 0) board.brake(); else board.coast();
  }

  // The motors are 3 V types on a 3.4 to 4.8 V rail: limit their average voltage, so the speed is
  // also the same with a full and a half empty battery.
  float duty_(float v) const {
    if (v == 0) return 0;
    const float vs = board.v_sys > 2.8f ? board.v_sys : 4.1f;
    const float d = (cfg.motor_start + (1 - cfg.motor_start) * fabsf(v)) * clampf(cfg.motor_volts / vs, 0.3f, 1);
    return v > 0 ? d : -d;
  }

  // Dead reckoning: the distance from what the wheels are told, the direction from the gyro (without it, from the wheels)
  void map_(float dt) {
    const float k = fmaxf(0.1f, cfg.speed), fwd = (l + r) / 2 / k * cfg.cm_s * dt;
    if (app_on && app_wheels) return;            // wheels in the air (motor test bench)
    if (board.imu_ready) { const float d = board.yaw - map_yaw_; if (fabsf(d) < 45) map_h -= d; map_yaw_ = board.yaw; }
    else { map_yaw_ = NAN; map_h += (l - r) / 2 / k * cfg.deg_s * dt; }
    map_h -= 360 * floorf(map_h / 360);
    const float a = map_h * 0.0174533f;
    map_x += sinf(a) * fwd;
    map_y += cosf(a) * fwd;
  }

  void servos_(uint32_t now, float dt) {
    if (!board.servos_on()) return;
    float gp = 0, gt = 0;
    if (gesture_ != 0) {
      const float t = (now - gesture_ms_) / 1000.0f;
      if (t > 1.6f) gesture_ = 0;
      else if (gesture_ == 1) gt = 25 * sinf(t * 11.8f);
      else gp = 30 * sinf(t * 11.8f);
    }
    if (demo == D_DANCE) { gp = 35 * sinf(now / 240.0f * 1.57f); gt = 15 * sinf(now / 240.0f * 3.14f); }
    const float want[4] = {servo3, servo4, pan + gp, tilt + gt};       // channels 12, 13, 14, 15
    for (int i = 0; i < 4; i++) {
      const float w = clampf(want[i], -90, 90), step = 240 * dt;       // degrees per second
      angle_[i] += clampf(w - angle_[i], -step, step);
      board.servo(12 + i, (int) (1500 + angle_[i] * 10));              // 600 .. 2400 us
    }
  }

  // ---------------------------------------------------------------- demos
  void next_(int s, uint32_t span) { state = s; t0_ = clock_(); span_ = span; }
  void demo_(uint32_t now) {
    const uint32_t t = now - t0_;
    const bool see = !std::isnan(distance);
    const uint8_t front = front_bump_, rear = rear_bump_;
    front_bump_ = rear_bump_ = 0;
    switch (demo) {
      case D_EXPLORER: explorer_(now, t, see, front, rear); break;
      case D_MOTH: moth_(t); break;
      case D_GUARD:
        if (alarm(now)) {                        // lunge forward and back
          const uint32_t a = now - alarm_ms_;
          go_(0, a < 220 ? 1 : a < 440 ? -1 : 0);
          vision::motion_avg = vision::motion_score = 0;     // the lunge moved the camera: learn the scene again
          break;
        }
        go_(0, 0);
        message = now < armed_ ? "Guard: arming" : "Guard: watching";
        if (now < armed_) { vision::motion_score = 0; break; }
        if (vision::motion_score > cfg.guard_sens || front || rear || (see && prev_ > 0 && distance < prev_ - 25)) {
          alarms++;
          alarm_ms_ = now;
          armed_ = now + 9000;
          message = "INTRUDER! #" + std::to_string(alarms);
          ask.tune = "siren:d=8,o=6,b=180:c,g5,c,g5,c,g5,c,g5,c,g5";
        }
        prev_ = see ? (prev_ < 0 ? distance : prev_ * 0.9f + distance * 0.1f) : -1;
        break;
      case D_FOLLOW: case D_JEDI: follow_(now, t, see); break;
      case D_LINE: line_(now, t); break;
      case D_CARDS: colour_cards_(t); break;
      case D_MAZE: maze_(now, t, front); break;
      case D_HUNT: hunt_(t); break;
      case D_CODER: coder_(now, t); break;
      case D_LEASH: {                            // stay in front of your hand
        if (!see || distance > 80) { go_(0, 0); message = "Where are you?"; break; }
        const float e = distance - cfg.leash_cm;
        message = "Hand at " + std::to_string((int) distance) + " cm";
        const bool stuck = (e > 0 && board.front_hit()) || (e < 0 && board.rear_hit());
        go_(0, fabsf(e) < 3 || stuck ? 0 : clampf(e / 25, -0.9f, 0.9f));
        last_use = now;
        break;
      }
      case D_TURTLE: turtle_(now, t); break;
      case D_SUMO: sumo_(now, t, see, front, rear); break;
      case D_SIMON: {
        go_(0, 0);
        const auto before = simon::state;
        simon::tick(now, pad_, pad_held_);
        message = "Simon " + std::to_string(simon::length) + "  best " + std::to_string(simon::best);
        if (simon::state == simon::GOOD && before != simon::GOOD) { happy_until = now + 900; last_use = now; }
        if (simon::state == simon::LOST && before != simon::LOST) message = "Lost at " + std::to_string(simon::length);
        break;
      }
      case D_THEREMIN: {                         // your hand plays a pentatonic scale
        go_(0, 0);
        static const float SCALE[] = {523, 587, 659, 784, 880, 1047, 1175, 1319, 1568, 1760, 2093, 2349, 2637, 3136, 3520};
        if (see && distance < 62) {
          const int i = (int) clampf((distance - 5) / 57 * 15, 0, 14);
          tone_hz = SCALE[14 - i];
          prev_ = (14 - i) / 15.0f;
          message = "Theremin " + std::to_string((int) tone_hz) + " Hz";
          last_use = now;
        } else { tone_hz = 0; prev_ = -1; message = "Theremin: your hand"; }
        break;
      }
      case D_DANCE: {
        static const int8_t MOVE[16][2] = {{-1, 0}, {1, 0}, {-1, 0}, {1, 0}, {0, 1}, {0, -1}, {0, 1}, {0, -1},
                                           {1, 0}, {1, 0}, {1, 0}, {1, 0}, {-1, 0}, {1, 0}, {-1, 0}, {0, 0}};
        const uint32_t i = t / 240;
        if (i >= 16) { finish_(); break; }
        go_(MOVE[i][0] * 0.9f, MOVE[i][1] * 0.8f);
        break;
      }
      case D_MAX: {                              // every load on; a change of direction every 5 s
        static const int8_t MOVE[4][2] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}};
        const uint32_t i = (now - start_) / 5000 % 4;
        go_(MOVE[i][0], MOVE[i][1]);
        tone_hz = cfg.max_buzzer ? 2000 : 0;
        break;
      }
    }
  }

  void explorer_(uint32_t now, uint32_t t, bool see, uint8_t front, uint8_t rear) {
    if (front) {                                 // turn away from the side that was hit
      dir_ = front == 1 ? 1 : front == 2 ? -1 : (esp_random() & 1) ? 1 : -1;
      next_(1, 500);
      return;
    }
    switch (state) {
      case 0:                                    // forward; the guard slows it down near things
        go_(0, 1);
        message = "Explorer: go!";
        if (see && distance < cfg.stop_cm + 12) { dir_ = (esp_random() & 1) ? 1 : -1; next_(2, 2500); }
        else if (t > span_) next_(3, 1300);
        break;
      case 1:                                    // back up
        go_(0, -0.8f);
        message = "Oops!";
        if (t > span_ || rear) next_(2, 2500);
        break;
      case 2:                                    // turn until the way is free
        go_(dir_ * 0.8f, 0);
        message = "Looking for a way";
        if (board.imu_ready && t > 700 && fabsf(board.yaw_rate) < 12) { dir_ = -dir_; next_(1, 400); break; }   // stuck
        if (t > 350 && (see ? distance > 60 : t > 350 + (esp_random() % 600))) next_(0, rnd_(4000, 11000));
        else if (t > span_) next_(1, 500);
        break;
      case 3:                                    // stop and look around, then try somewhere new
        go_(0, 0);
        message = "Hmm...";
        if (t > span_) { dir_ = (esp_random() & 1) ? 1 : -1; next_(4, rnd_(250, 800)); }
        break;
      case 4:
        go_(dir_ * 0.8f, 0);
        if (t > span_) next_(0, rnd_(4000, 11000));
        break;
    }
  }

  void moth_(uint32_t t) {                       // small turns, each time towards the brighter side
    const uint32_t settle = std::isnan(board.light) ? 500 : 420;   // the camera needs time to adapt
    message = "Moth: seeking light";
    switch (state) {
      case 0: go_(0.6f * dir_, 0); if (t > 250) next_(1, settle); break;
      case 1: {
        go_(0, 0);
        if (t < span_) break;
        const float v = lightness();
        if (v >= 0) {
          if (v > best_) best_ = v;
          if (prev_ >= 0 && v < prev_ - 1) { dir_ = -dir_; turns_++; }   // darker: turned past the light
          prev_ = v;
        }
        if (turns_ >= 2 && v >= best_ - 3) { turns_ = 0; next_(2, 800); } else next_(0, 250);
        break;
      }
      case 2: go_(0, 1); if (t > span_ || blocked) { best_ = prev_; next_(0, 250); } break;
    }
  }

  void follow_(uint32_t now, uint32_t t, bool see) {   // turns to what moves in front of the camera
    // Jedi: the same watching, but a hand right in front pushes the robot away (the Force!)
    const bool jedi = demo == D_JEDI;
    message = jedi ? "Jedi: use the Force" : "Follow: wave at me";
    switch (state) {
      case 0: {
        go_(0, 0);
        if (!jedi && see && distance < 14) { next_(3, 300); break; }  // too close: step back
        if (t < 700 || now - vision::track_ms > 300 || vision::track_ms < t0_ + 700) break;
        last_use = now;
        if (fabsf(vision::track_x) > 0.25f) {
          dir_ = vision::track_x > 0 ? 1 : -1;
          next_(1, 120 + (uint32_t) (fabsf(vision::track_x) * 300));
        } else if (vision::track_strength > 0.04f) {
          if (jedi) ask.tune = "force:d=32,o=5,b=200:c6,g,e,c";
          next_(jedi ? 3 : 2, 400);
        }
        break;
      }
      case 1: go_(0.7f * dir_, 0); break;
      case 2: go_(0, 0.7f); break;
      case 3: go_(0, -0.6f); break;
    }
    if (state != 0 && now - t0_ > span_) { go_(0, 0); vision::track_reset = true; next_(0, 0); }   // (not t: the move may just have begun)
  }

  // ---- the demos that look at the floor or at colours (analysing())
  bool new_picture_() { if (vision::ana_seq == seq_) return false; seq_ = vision::ana_seq; return true; }

  // Follows tape on the floor. Steering = where the line is + how fast it moves sideways (that part brakes the
  // swing). Lost: turns to the side it was last seen on. Tape right across the track = finish line, a lap.
  void line_(uint32_t now, uint32_t t) {
    if (new_picture_()) {
      if (vision::line_wide) {
        if (now - finish_ms_ > 2500) {
          char b[40];
          if (lap_ms_ == 0) snprintf(b, sizeof(b), "Line: GO! lap 1");
          else {
            const uint32_t lap = now - lap_ms_;
            laps_++;
            if (lap_best_ == 0 || lap < lap_best_) lap_best_ = lap;
            snprintf(b, sizeof(b), "Lap %d: %.1f s", laps_, lap / 1000.0f);
          }
          message = b;
          ask.tune = lap_ms_ == 0 ? "go:d=16,o=6,b=200:c,g" : "lap:d=16,o=6,b=200:c,e,g,c7";
          lap_ms_ = now;
        }
        finish_ms_ = seen_ = now;                // the strip hides the line: not lost, straight on
        steer_line_ = 0;
      } else if (!std::isnan(vision::line_cx)) {
        const float p = vision::line_cx / vision::ana_w * 2 - 1, d = now - seen_ < 500 ? p - prev_ : 0;
        steer_line_ = clampf(0.8f * p + 0.5f * d, -1, 1);
        prev_ = p;
        dir_ = p > 0 ? 1 : -1;
        seen_ = now;
        if (now - finish_ms_ > 3000) message = "Line: I see it";
      }
    }
    if (seen_ == 0 || seen_ < start_) { go_(0, 0); message = "Line: put me on the line"; return; }
    if (now - seen_ < 500) go_(steer_line_, 0.5f * (1 - 0.5f * fabsf(steer_line_)));   // slower in the bends
    else if (now - seen_ < 6000) { go_(0.45f * dir_, 0); message = "Line: lost, looking"; }
    else { go_(0, 0); message = "Line: put me on the line"; }
  }

  // Programming with paper: cards on the floor are orders. Green = a dash, red = stop 3 s, blue = left, yellow = right.
  void colour_cards_(uint32_t t) {
    using namespace vision;
    switch (state) {
      case 0: {                                  // creep forward, read the floor (the same colour in two pictures)
        go_(0, 0.45f);
        if (t < 300) { new_picture_(); break; }
        if (!new_picture_()) break;
        const int c = classify_colour((int) floor_r, (int) floor_g, (int) floor_b);
        votes_ = c == vote_ ? votes_ + 1 : 1;
        vote_ = c;
        message = "Cards: reading the floor";
        if (c == COL_NONE || votes_ < 2) break;
        votes_ = 0;
        if (c == COL_GREEN) { message = "GREEN: go!"; ask.tune = "g:d=16,o=6,b=200:c,g"; next_(3, 1200); }
        else if (c == COL_RED) { message = "RED: stop"; ask.tune = "r:d=8,o=5,b=160:g,c"; next_(1, 3000); }
        else {
          dir_ = c == COL_YELLOW ? 1 : -1;
          message = c == COL_YELLOW ? "YELLOW: right" : "BLUE: left";
          ask.tune = "t:d=16,o=6,b=200:e,c";
          goal_ = board.yaw - 90 * dir_;         // yaw grows to the left
          next_(2, board.imu_ready ? 5000 : (uint32_t) (90 / fmaxf(1, cfg.deg_s) * 1000) + 150);
        }
        break;
      }
      case 1: go_(0, 0); if (t > span_) next_(4, 900); break;
      case 2: {                                  // a quarter turn, with the gyro when there is one
        const float left = (board.yaw - goal_) * dir_;
        if (t > span_ || (board.imu_ready && left <= fabsf(board.yaw_rate) * 0.09f)) { go_(0, 0); next_(4, 900); break; }
        go_(dir_ * (board.imu_ready && left < 40 ? 0.45f : 0.9f), 0);
        break;
      }
      case 3: go_(0, 1); if (t > span_) next_(4, 300); break;
      case 4: go_(0, 0.45f); if (t > span_) { vote_ = COL_NONE; votes_ = 0; next_(0, 0); } break;   // off the card
    }
  }

  // Right hand on the wall: curve right to find it, a bump = back up and turn left. Solves any maze whose walls join.
  void maze_(uint32_t now, uint32_t t, uint8_t front) {
    if (front || (blocked && state == 0 && y > 0)) {
      if (state != 1) {
        const bool corner = seen_ != 0 && now - seen_ < 2500 && seen_ >= start_;
        seen_ = now;
        turns_ = corner ? 2 : 1;
        message = corner ? "Maze: a corner!" : "Maze: wall, turn left";
        if (!front) ask.tune = "w:d=16,o=5,b=200:c";
        next_(1, 350);
      }
    }
    switch (state) {
      case 0: go_(0.28f, 0.75f); if (t > 800) message = "Maze: hand on the wall"; break;
      case 1: go_(0, -0.8f); if (t > span_) next_(2, turns_ == 2 ? 650 : 380); break;
      case 2: go_(-0.8f, 0); if (t > span_) next_(0, 0); break;
    }
  }

  // Looks, turns towards the chosen colour, steps closer; it fills the view = found.
  void hunt_(uint32_t t) {
    static const char *const NAME[4] = {"red", "green", "blue", "yellow"};
    vision::hunt_target = cfg.hunt;
    switch (state) {
      case 0: {
        go_(0, 0);
        if (t < 350) { new_picture_(); break; }  // a picture taken standing still
        if (!new_picture_()) { if (t > 2500) next_(3, 450); break; }
        if (!vision::hunt_ok) { message = std::string("Where is ") + NAME[cfg.hunt & 3] + "?"; next_(3, 450); break; }
        const float p = vision::hunt_x;
        if (vision::hunt_wide > 0.45f && fabsf(p) < 0.35f) found_();
        else if (fabsf(p) > 0.15f) { dir_ = p > 0 ? 1 : -1; message = p > 0 ? "Hunt: right" : "Hunt: left"; next_(1, 80 + (uint32_t) (fabsf(p) * 280)); }
        else { message = "Hunt: straight ahead"; next_(2, 500); }
        break;
      }
      case 1: go_(0.6f * dir_, 0); if (t > span_) next_(0, 0); break;
      case 2: go_(0, 0.7f); if (blocked) found_(); else if (t > span_) next_(0, 0); break;   // it is right in front
      case 3: go_(0.55f * dir_, 0); if (t > span_) next_(0, 0); break;
      case 4: go_(t < 1200 ? ((t / 150) % 2 ? 0.6f : -0.6f) : 0, 0); if (t > span_) next_(0, 0); break;
    }
  }

  void found_() {
    message = "FOUND IT!";
    ask.tune = "found:d=16,o=6,b=180:c,e,g,c7,g,c7";
    happy_until = clock_() + 3000;
    next_(4, 3000);
  }

  // Show cards to the camera one by one; USER2 (or 12 cards) runs them as a Turtle program.
  void coder_(uint32_t now, uint32_t t) {
    static const char *const TUNE[4] = {"r:d=16,o=6,b=200:c", "g:d=16,o=6,b=200:e", "b:d=16,o=6,b=200:g", "y:d=16,o=7,b=200:c"};
    go_(0, 0);
    if (cards_.empty()) message = "Show me a card";
    if (new_picture_() && t > 800) {
      const int c = reader_.feed(vision::classify_colour((int) vision::col_r, (int) vision::col_g, (int) vision::col_b));
      if (c != vision::COL_NONE) {
        if (!cards_.empty()) cards_ += " ";
        cards_ += card_command(c);
        votes_++;
        message = "Card " + std::to_string(votes_) + ": " + card_command(c);
        ask.tune = TUNE[c];
        last_use = now;
      }
    }
    if (click_ || votes_ >= 12) {
      click_ = false;
      if (votes_ == 0) { message = "Show me a card first"; return; }
      ask.program = cards_;                      // the page shows it, and the turtle runs it
      cfg.program = cards_;
      set_demo(D_TURTLE);
      ask.demo = D_TURTLE;
    }
  }

  void sumo_(uint32_t now, uint32_t t, bool see, uint8_t front, uint8_t rear) {
    if (now - start_ > 63000) {                  // 3 s countdown + 60 s
      ask.tune = "win:d=8,o=6,b=180:c,e,g,c7,p,g,c7";
      finish_();
      return;
    }
    const bool target = front || board.front_hit() || (see && distance < 55);
    message = state == 2 ? "PUSH!" : "SUMO";
    if (state != 0 && rear) { dir_ = rear & 1 ? 1 : -1; next_(3, 420); }   // hit from behind: turn round
    switch (state) {
      case 0: go_(0, 0); if (t > 3000) next_(1, rnd_(900, 1800)); break;
      case 1:                                    // look for the other robot
        go_(0.6f * dir_, 0);
        if (target) { ask.tune = "hit:d=16,o=5,b=200:c,g"; next_(2, 700); }
        else if (t > span_) next_(4, rnd_(300, 700));
        break;
      case 2: go_(0, 1); if (target) t0_ = now; if (now - t0_ > span_) { dir_ = -dir_; next_(1, rnd_(900, 1800)); } break;
      case 3: go_(dir_, 0); if (t > span_) next_(1, rnd_(900, 1800)); break;
      case 4: go_(0, 0.8f); if (target) next_(2, 700); else if (t > span_) { dir_ = (esp_random() & 1) ? 1 : -1; next_(1, rnd_(900, 1800)); } break;
    }
  }

  void turtle_(uint32_t now, uint32_t t) {
    namespace tt = turtle;
    switch (state) {
      case 0:
        go_(0, 0);
        if (!tt::compile(cfg.program)) {
          ask.turtle = "Error: " + tt::error;
          ask.tune = "err:d=4,o=4,b=120:g,c";
          finish_();
          break;
        }
        gyro_turtle_ = board.imu_ready;
        goal_ = board.yaw;
        ask.turtle = "Running: " + std::to_string(tt::steps.size()) + " steps";
        next_(1, 0);
        break;
      case 1: {
        go_(0, 0);
        if (tt::pc >= tt::steps.size()) {
          ask.turtle = "Done: " + std::to_string(tt::steps.size()) + " steps";
          ask.tune = "done:d=16,o=6,b=180:c,e,g,c7";
          finish_();
          break;
        }
        const tt::Step &s = tt::steps[tt::pc];
        ask.turtle = "Running: step " + std::to_string(tt::pc + 1) + "/" + std::to_string(tt::steps.size());   // (the page films one picture per step)
        message = std::to_string(tt::pc + 1) + "/" + std::to_string(tt::steps.size()) + " " + tt::describe(s);
        uint32_t ms = 0;
        gyro_turn_ = false;
        switch (s.op) {
          case tt::FWD: case tt::BACK: ms = (uint32_t) (s.value / fmaxf(1, cfg.cm_s) * 1000); break;
          case tt::LEFT: case tt::RIGHT:
            gyro_turn_ = gyro_turtle_ && board.imu_ready;       // exact with the gyro, by time without
            goal_ += s.op == tt::LEFT ? s.value : -s.value;      // errors do not add up from turn to turn
            ms = (uint32_t) (s.value / fmaxf(1, cfg.deg_s) * 1000);
            if (gyro_turn_) ms = 3000 + (uint32_t) (s.value * 25);        // only a safety limit
            break;
          case tt::WAIT: ms = (uint32_t) s.value; break;
          case tt::BEEP: ask.tune = "tb:d=16,o=6,b=200:c"; ms = 250; break;
          case tt::SPEED: ask.speed = (int) clampf(s.value, 20, 100); break;
        }
        next_(2, ms);
        break;
      }
      case 2: {
        const tt::Step &s = tt::steps[tt::pc];
        const bool turn = s.op == tt::LEFT || s.op == tt::RIGHT;
        bool end = t >= span_;
        float k = 1;
        if (turn && gyro_turn_) {                // brake a little early: the robot turns on for a moment
          const float left = (goal_ - board.yaw) * (s.op == tt::LEFT ? 1 : -1);
          k = left < 40 ? 0.45f : 0.9f;
          if (left <= fabsf(board.yaw_rate) * 0.09f) end = true;
        }
        if (end) { go_(0, 0); next_(3, 300); break; }
        if (s.op == tt::FWD) go_(0, 1);
        else if (s.op == tt::BACK) go_(0, -1);
        else if (s.op == tt::LEFT) go_(-k, 0);
        else if (s.op == tt::RIGHT) go_(k, 0);
        else go_(0, 0);
        break;
      }
      case 3: go_(0, 0); if (t > span_) { tt::pc++; next_(1, 0); } break;
    }
    last_use = now;
  }

  // ---------------------------------------------------------------- lights and tones
  void scene_(uint32_t now) {
    auto &s = lights::scene;
    using S = lights::Scene;
    s.mode = demo == D_DANCE ? (int) lights::PARTY : demo == D_THEREMIN ? (int) lights::RADAR : cfg.lights;
    if (app_on) s.mode = lights::AUTO;           // the apps use the car lights, or draw their own
    s.hazard = app_on && app_hazard;
    s.l = l; s.r = r;
    s.turn = x;
    s.braking = standing() && stopped_ms_ != 0 && now - stopped_ms_ < 700;
    // dark for 3 s, bright again for 3 s: a passing shadow does not count
    const float li = board.light;
    const bool d = cfg.auto_dark && !std::isnan(li) && li < (s.dark ? cfg.dark_below + 5 : cfg.dark_below);
    if (d == s.dark) dark_ms_ = now; else if (now - dark_ms_ > 3000) s.dark = d;
    s.headlights = cfg.headlights;
    s.link = link; s.link_lost = link_lost; s.low_batt = low_batt; s.fallen = fallen;
    s.busy = demo != D_OFF || app_on;
    s.distance = distance;
    for (int i = 0; i < 4; i++) s.bump_ms[i] = bump_ms_[i];
    s.cover = S::NONE;
    s.value = 0;
    if (going_off) { s.cover = S::GAUGE; s.value = 0; }
    else if (photo > 0) { s.cover = S::COUNTDOWN; s.value = photo; }
    else if (photo == 0) s.cover = S::FLASH;
    else if (test_t0 != 0 && now - test_t0 < 2800) { s.cover = S::TEST; s.value = (now - test_t0) / 700; }
    else if (fallen && !(app_on && app_carry)) s.cover = S::SOS;
    else if (app_on && app_lights) s.cover = S::APP;
    else if (demo == D_MAX) s.cover = S::FULL;
    else if (alarm(now)) s.cover = S::SIREN;
    else if (morse::sending_index >= 0) { s.cover = S::MORSE; s.value = morse_on_; }
    else if (demo == D_SIMON) { s.cover = S::SIMON; s.lit = simon::lit; }
    else if (demo == D_SUMO && state == 0) { s.cover = S::COUNTDOWN; s.value = 3 - (now - start_) / 1000; }
    else if (demo == D_THEREMIN) { s.cover = S::HUE; s.value = prev_; }
    else if (now < 6000 && battery_known()) { s.cover = S::GAUGE; s.value = percent() / 100.0f; }
  }
  void tone_(uint32_t now) {
    if (app_on) { tone_hz = app_tone; return; }
    if (morse::sending_index >= 0) tone_hz = morse_on_ ? 750 : 0;
    else if (cfg.morse_key && demo == D_OFF) tone_hz = u2_ ? 750 : 0;
    else if (demo == D_SIMON) tone_hz = simon::beep_hz;
    else if (demo != D_THEREMIN && demo != D_MAX) tone_hz = 0;
  }

 public:
  bool blocked = false;                          // something stops the way

 protected:
  uint32_t last_tick_ = 0, slot_ = 0, cmd_ms_ = 0, stopped_ms_ = 0, turn_ms_ = 0;
  uint32_t t0_ = 0, start_ = 0, span_ = 0, armed_ = 0, alarm_ms_ = 0;
  int dir_ = 1, turns_ = 0;
  float best_ = -1, prev_ = -1;
  bool holding_ = false, gyro_turn_ = false;
  uint32_t seq_ = 0, seen_ = 0, lap_ms_ = 0, finish_ms_ = 0, lap_best_ = 0;   // line follower, maze
  int votes_ = 0, vote_ = -1, laps_ = 0;
  float steer_line_ = 0, map_yaw_ = NAN;
  std::string cards_;
  vision::CardReader reader_;
  bool click_ = false;
  float heading_ = 0, goal_ = 0, trim_ = 0;
  bool gyro_turtle_ = false, front_block_ = false, rear_block_ = false;
  int pad_ = -1, pad_held_ = -1;
  bool bump_down_[4] = {}, u1_ = false, u2_ = false, power_armed_ = false, released_ = false, morse_on_ = false;
  uint32_t bump_ms_[4] = {}, u2_ms_ = 0, power_ms_ = 0;
  uint8_t front_bump_ = 0, rear_bump_ = 0;       // hits since the demo last looked: bit 0 = left (front) / right (rear)
  float rest_v_ = NAN;
  uint32_t low_ms_ = 0, empty_ms_ = 0, low_beep_ = 0, fall_ms_ = 0, up_ms_ = 0, shake_ms_ = 0, dark_ms_ = 0;
  int shakes_ = 0;
  int test_wheel_ = -1, gesture_ = 0;
  uint32_t test_wheel_ms_ = 0, gesture_ms_ = 0;
  float angle_[4] = {};
};

static Robot robot;

}  // namespace neo

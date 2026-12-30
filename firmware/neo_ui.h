// neo_ui.h - what the two OLED screens show. side: -1 = the screen on the left when you look at
// the robot, 1 = the other one.
#pragma once

#include <string>

#include "esphome/components/display/display.h"
#include "neo_robot.h"

namespace neo::ui {

using esphome::display::BaseFont;
using esphome::display::COLOR_OFF;
using esphome::display::COLOR_ON;
using esphome::display::Display;
using esphome::display::TextAlign;

struct Info {                                     // filled by the YAML
  BaseFont *small = nullptr, *big = nullptr;
  std::string ip = "connecting...", date;
  int rssi = 0, hour = -1, minute = 0, second = 0;
  bool eyes = true, viewfinder = false, clock = false;
  int max_minutes = 0;
  std::string test[8];                            // production test: 4 lines per screen
  uint32_t test_until = 0;
  void (*qr)(Display &it, const std::string &text) = nullptr;   // draws a QR code (set by the YAML)
};
static Info info;

// What an app of the Apps page shows (neo_apps.h): one panel per screen.
// panel[0] is the screen on the left when you look at the robot: read first, so it gets the main value.
struct Panel {
  enum Kind : uint8_t { EYES, TEXT, BIG, LEVEL, BARS, DRAW } kind = EYES;
  std::string line[4];                            // TEXT: four lines
  std::string big, caption;                       // BIG: a number (digits, - . %) and a word under it
  float pitch = 0, roll = 0;                      // LEVEL: a bubble level, degrees
  float bar[4] = {0, 0, 0, 0}, bar_max = 1;       // BARS: four bars
  const char *bar_names = "FL FR RL RR";
  void (*draw)(Display &it, int side) = nullptr;  // DRAW: the app draws it
};
static Panel panel[2];
static bool app_screen = false;                   // the running app shows its panels

enum Screen : int { EYES, INFO, VIEWFINDER, CLOCK, PHOTO, MORSE, SIMON, TEST, POWER, CHOOSE, BYE, APP };

inline Screen screen(uint32_t now) {
  const Robot &b = robot;
  if (b.going_off) return BYE;
  if (now < info.test_until) return TEST;
  if (b.app_on && app_screen) return APP;
  if (b.photo > -2) return PHOTO;
  if (b.next_demo != 0) return CHOOSE;
  if (b.demo == D_MAX) return POWER;
  if (cfg.morse_key || morse::sending_index >= 0) return MORSE;
  if (b.demo == D_SIMON && simon::state >= simon::GOOD) return SIMON;
  if (info.viewfinder) return VIEWFINDER;
  if (info.eyes) {                                // the clock shows for 5 s of every 30 when nothing happens
    if (info.clock && info.hour >= 0 && b.demo == D_OFF && b.standing() && (now / 1000) % 30 >= 25) return CLOCK;
    return EYES;
  }
  return INFO;
}

inline void bits(Display &it, const uint8_t *b) {
  for (int y = 0; y < vision::VF_H && y < it.get_height(); y++)
    for (int x = 0; x < vision::VF_W; x++)
      if (vision::bit_at(b, x, y)) it.draw_pixel_at(x, y);
}
inline void line(Display &it, int n, const std::string &s) { it.print(0, n * 16, info.small, s.c_str()); }

inline void draw_panel(Display &it, const Panel &p, int side, uint32_t now) {
  const int W = it.get_width(), H = it.get_height();
  char t[24];
  switch (p.kind) {
    case Panel::EYES: eyes::draw(it, side, robot.mood(now), now); break;
    case Panel::TEXT: for (int k = 0; k < 4; k++) line(it, k, p.line[k]); break;
    case Panel::BIG:
      it.print(W / 2, 24, info.big, COLOR_ON, TextAlign::CENTER, p.big.c_str());
      it.print(W / 2, H, info.small, COLOR_ON, TextAlign::BOTTOM_CENTER, p.caption.c_str());
      break;
    case Panel::DRAW: if (p.draw != nullptr) p.draw(it, side); break;
    case Panel::LEVEL: {                          // bubble: it moves to the high side, like a real one
      const int cx = W / 2, cy = H / 2, R = H / 2 - 2;
      it.circle(cx, cy, R);
      it.circle(cx, cy, 6);
      it.line(cx - R, cy, cx - 8, cy);
      it.line(cx + 8, cy, cx + R, cy);
      const float k = R / 15.0f;                  // 15 degrees reach the edge
      const int bx = cx + (int) clampf(-p.roll * k, -R + 5, R - 5), by = cy + (int) clampf(-p.pitch * k, -R + 5, R - 5);
      it.filled_circle(bx, by, 5);
      snprintf(t, sizeof(t), "%+.1f", p.pitch);
      it.print(0, 0, info.small, t);
      snprintf(t, sizeof(t), "%+.1f", p.roll);
      it.print(W, H, info.small, COLOR_ON, TextAlign::BOTTOM_RIGHT, t);
      break;
    }
    case Panel::BARS: {
      const int bw = W / 4, top = 14, bottom = H - 15;
      for (int i = 0; i < 4; i++) {
        const int h = (int) ((bottom - top) * clampf(p.bar[i] / (p.bar_max > 0 ? p.bar_max : 1), 0, 1));
        it.filled_rectangle(i * bw + 4, bottom - h, bw - 8, h);
        snprintf(t, sizeof(t), "%d", (int) p.bar[i]);
        it.print(i * bw + bw / 2, 0, info.small, COLOR_ON, TextAlign::TOP_CENTER, t);
        snprintf(t, sizeof(t), "%.2s", p.bar_names + 3 * i);
        it.print(i * bw + bw / 2, H, info.small, COLOR_ON, TextAlign::BOTTOM_CENTER, t);
      }
      break;
    }
  }
}

inline void draw(Display &it, int side) {
  const uint32_t now = millis();
  const Robot &b = robot;
  const int W = it.get_width(), H = it.get_height();
  char t[40];
  switch (screen(now)) {
    case EYES: eyes::draw(it, side, b.mood(now), now); break;
    case APP: draw_panel(it, panel[side < 0 ? 0 : 1], side, now); break;
    case BYE:
      if (now - b.going_off < 900) eyes::draw(it, side, eyes::SLEEPY, now);
      else if (side < 0) it.print(W / 2, H / 2, info.small, COLOR_ON, TextAlign::CENTER, b.message.c_str());
      break;
    case INFO:
      if (side < 0) {
        snprintf(t, sizeof(t), "WiFi %d dBm", info.rssi);
        line(it, 0, t);
        line(it, 1, info.ip);
        line(it, 2, b.message);
        snprintf(t, sizeof(t), "L %+4d%%  R %+4d%%", (int) roundf(b.l * 100), (int) roundf(b.r * 100));
        line(it, 3, t);
      } else {
        if (b.battery_known()) snprintf(t, sizeof(t), "Battery %d%% %s", b.percent(), b.board.on_usb ? "USB" : "");
        else snprintf(t, sizeof(t), "Battery ?");
        line(it, 0, t);
        if (std::isnan(b.distance)) snprintf(t, sizeof(t), "Distance ---");
        else snprintf(t, sizeof(t), "Distance %d cm", (int) b.distance);
        line(it, 1, t);
        snprintf(t, sizeof(t), b.board.imu_ready ? "Heading %d" : "No gyro", ((int) -b.board.yaw % 360 + 360) % 360);
        line(it, 2, t);
        snprintf(t, sizeof(t), "Light %d", std::isnan(b.board.light) ? -1 : (int) b.board.light);
        line(it, 3, t);
      }
      break;
    case VIEWFINDER:
      if (side < 0) {
        if (vision::vf_valid) bits(it, vision::vf_bits);
        else line(it, 0, b.camera_ok ? "Viewfinder..." : "Camera off");
      } else {
        line(it, 0, b.message);
        if (!std::isnan(b.distance)) { snprintf(t, sizeof(t), "%d", (int) b.distance); it.print(W / 2, 40, info.big, COLOR_ON, TextAlign::CENTER, t); }
      }
      break;
    case CLOCK:                                   // 12 : 45 over the two screens
      snprintf(t, sizeof(t), "%02d", side < 0 ? info.hour : info.minute);
      it.print(W / 2, 26, info.big, COLOR_ON, TextAlign::CENTER, t);
      if (side < 0) {
        it.print(W / 2, H, info.small, COLOR_ON, TextAlign::BOTTOM_CENTER, info.date.c_str());
        if (info.second % 2 == 0) { it.filled_circle(W - 6, 18, 3); it.filled_circle(W - 6, 36, 3); }
      } else {
        it.filled_rectangle(0, H - 3, W * info.second / 59, 3);
      }
      break;
    case PHOTO:
      if (b.photo > 0) {
        snprintf(t, sizeof(t), "%d", b.photo);
        it.print(W / 2, H / 2, info.big, COLOR_ON, TextAlign::CENTER, t);
        const int rr = H / 2 - 1 - (int) ((now % 1000) * (H / 4) / 1000);
        it.circle(W / 2, H / 2, rr < 4 ? 4 : rr);
      } else if (b.photo == 0) it.filled_rectangle(0, 0, W, H);
      else if (vision::photo_valid) bits(it, vision::photo_bits);
      else line(it, 0, "No photo");
      break;
    case MORSE:
      if (morse::sending_index >= 0) {
        const int i = morse::sending_index;
        const char c = i < (int) morse::sending.size() ? morse::sending[i] : ' ';
        const char *code = morse::encode(c);
        if (side < 0) { snprintf(t, sizeof(t), "%c", c); it.print(W / 2, H / 2, info.small, COLOR_ON, TextAlign::CENTER, t); line(it, 0, "SEND"); }
        else { it.print(W / 2, 16, info.small, COLOR_ON, TextAlign::CENTER, code ? code : ""); it.print(0, 44, info.small, morse::sending.substr(i, 14).c_str()); }
      } else if (side < 0) {
        line(it, 0, "MORSE  " + morse::symbol + "_");
        line(it, 2, "tap = .  hold = -");
        snprintf(t, sizeof(t), "%d wpm", (int) b.wpm);
        line(it, 3, t);
      } else {
        const std::string &s = morse::received;
        const size_t from = s.size() > 42 ? s.size() - 42 : 0;
        for (int k = 0; k < 3 && from + k * 14 < s.size(); k++) line(it, k, s.substr(from + k * 14, 14));
      }
      break;
    case SIMON:
      it.print(W / 2, 0, info.small, COLOR_ON, TextAlign::TOP_CENTER, side < 0 ? (simon::state == simon::LOST ? "LOST" : "YES!") : "BEST");
      snprintf(t, sizeof(t), "%d", side < 0 ? simon::score : simon::best);
      it.print(W / 2, 42, info.big, COLOR_ON, TextAlign::CENTER, t);
      break;
    case TEST:
      for (int k = 0; k < 4; k++) line(it, k, info.test[(side < 0 ? 0 : 4) + k]);
      break;
    case POWER: {                                 // every pixel on draws the most current
      it.filled_rectangle(0, 0, W, H);
      it.filled_rectangle(8, 22, W - 16, 20, COLOR_OFF);
      const uint32_t s = b.demo_ms() / 1000;
      if (side < 0) snprintf(t, sizeof(t), "MAX %u:%02u:%02u", (unsigned) (s / 3600), (unsigned) (s / 60 % 60), (unsigned) (s % 60));
      else snprintf(t, sizeof(t), "%.2f V  %d%%", b.board.v_sys, (int) (cfg.speed * 100));
      it.print(W / 2, 32, info.small, COLOR_ON, TextAlign::CENTER, t);
      break;
    }
    case CHOOSE:
      if (side < 0) it.print(W / 2, H / 2, info.small, COLOR_ON, TextAlign::CENTER, DEMO_NAMES[b.next_demo]);
      else {
        it.print(W / 2, 14, info.small, COLOR_ON, TextAlign::CENTER, "starts in 2 s");
        it.print(W / 2, 38, info.small, COLOR_ON, TextAlign::CENTER, "press = next");
      }
      break;
  }
}

}  // namespace neo::ui

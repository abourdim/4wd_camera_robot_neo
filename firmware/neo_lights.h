// neo_lights.h - the 24 NeoPixels: four rings of six, one at each wheel.
//
// Each frame is drawn from what the robot does: headlights, brake and reverse lights, turn
// signals, bumps, status in the ring centres, glow under the wheels. Other modes are shows.
#pragma once

#include <cmath>
#include <cstdint>

#include "esp_random.h"
#include "esphome/components/light/addressable_light.h"
#include "esphome/core/hal.h"

namespace neo::lights {

using esphome::Color;
using esphome::millis;

// Rings in chain order, seen from above with the camera at the front
enum Ring : uint8_t { R_FL = 0, R_FR, R_RR, R_RL };
enum Spot : uint8_t { CENTRE = 0, FRONT, RIGHT, REAR, LEFT, UNDER };
// place in the ring's six LEDs (from 4wd_camera_robot_neo.kicad_pcb):
//   FL, RR: centre left front right rear under      FR, RL: under right rear left front centre
inline int px(int ring, int spot) {
  static const uint8_t A[6] = {0, 2, 3, 4, 1, 5}, B[6] = {5, 4, 1, 2, 3, 0};
  return ring * 6 + ((ring & 1) ? B[spot] : A[spot]);
}

enum Mode : int { AUTO = 0, WHEELS, RADAR, RAINBOW, COMET, FIRE, OCEAN, TWINKLE, BREATHE, POLICE, PARTY, COLOUR, OFF, MODE_COUNT };

struct Scene {                                    // filled by the robot before every frame
  int mode = AUTO;
  float l = 0, r = 0;                             // wheel speeds -1 .. 1
  float turn = 0;                                 // -1 left .. 1 right
  bool braking = false, dark = false, headlights = false, hazard = false;
  bool link = false, link_lost = false, low_batt = false, fallen = false, busy = false;
  float distance = NAN;                           // cm
  uint32_t bump_ms[4] = {0, 0, 0, 0};             // last hit, by ring
  uint8_t user_r = 255, user_g = 80, user_b = 0;
  float brightness = 0.5f;                        // slider, 0..1
  int max_ma = 500;                               // limit for all LEDs together
  // special effects that cover everything
  enum Cover : uint8_t { NONE, FLASH, COUNTDOWN, SIREN, MORSE, SIMON, GAUGE, HUE, SOS, TEST, FULL, APP } cover = NONE;
  float value = 0;                                // meaning depends on the cover
  int lit = -1;
};
static Scene scene;
static float last_ma = 0;                         // what the last frame draws, estimated

struct Rgb { float r, g, b; };
inline Rgb hsv(float h, float s, float v) {       // h 0..1
  h = (h - floorf(h)) * 6;
  const int i = (int) h;
  const float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
  switch (i) {
    case 0: return {v, t, p};
    case 1: return {q, v, p};
    case 2: return {p, v, t};
    case 3: return {p, q, v};
    case 4: return {t, p, v};
    default: return {v, p, q};
  }
}
inline Rgb mix(Rgb a, Rgb b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
inline Rgb dim(Rgb a, float k) { return {a.r * k, a.g * k, a.b * k}; }
static const Rgb BLACK{0, 0, 0}, WHITE{1, 1, 1}, RED{1, 0, 0}, GREEN{0, 1, 0}, BLUE{0, 0, 1}, AMBER{1, 0.42f, 0}, WARM{1, 0.55f, 0.2f};
static const Rgb SIMON_COL[4] = {{0, 1, 0}, {1, 0, 0}, {1, 0.75f, 0}, {0, 0.2f, 1}};

static Rgb buf[24];
static Rgb app_px[24];                            // drawn by the running app (neo_apps.h), cover APP
inline void all(Rgb c) { for (auto &p : buf) p = c; }
inline void ring(int r, Rgb c) { for (int i = 0; i < 6; i++) buf[r * 6 + i] = c; }
inline void put(int r, int spot, Rgb c) { buf[px(r, spot)] = c; }

inline void draw_auto(const Scene &s, uint32_t now) {
  const bool moving = s.l != 0 || s.r != 0;
  const float fwd = (s.l + s.r) / 2;
  const float breath = 0.5f + 0.5f * sinf(now / 700.0f);
  all(BLACK);
  // status in the middle of every ring
  Rgb st = s.fallen || s.link_lost ? RED : s.low_batt ? dim(RED, (now / 400) % 2 ? 1.0f : 0.1f)
         : !s.link ? dim(BLUE, 0.25f + 0.75f * breath) : s.busy ? Rgb{0.6f, 0, 1} : moving ? AMBER : dim(GREEN, 0.3f + 0.3f * breath);
  for (int r = 0; r < 4; r++) put(r, CENTRE, dim(st, 0.5f));
  // glow under the wheels
  const Rgb glow = s.dark ? dim(WARM, 0.45f) : dim(hsv(now / 24000.0f, 1, 1), 0.25f);
  for (int r = 0; r < 4; r++) put(r, UNDER, glow);
  // headlights and tail lights
  if (s.headlights || s.dark || fwd > 0.05f) {
    const Rgb h = dim(WHITE, s.headlights || s.dark ? 1.0f : 0.45f);
    put(R_FL, FRONT, h);
    put(R_FR, FRONT, h);
    if (s.headlights) { put(R_FL, LEFT, h); put(R_FL, RIGHT, h); put(R_FR, LEFT, h); put(R_FR, RIGHT, h); }
    put(R_RL, REAR, dim(RED, 0.3f));
    put(R_RR, REAR, dim(RED, 0.3f));
  }
  if (fwd < -0.05f) {                             // reversing: white at the back
    put(R_RL, REAR, dim(WHITE, 0.6f));
    put(R_RR, REAR, dim(WHITE, 0.6f));
  }
  if (s.braking) {
    for (int r : {(int) R_RL, (int) R_RR}) { put(r, REAR, RED); put(r, LEFT, RED); put(r, RIGHT, RED); }
  }
  if (s.hazard) {                                 // hazard lights: all four sides blink together
    const bool on = (now / 320) % 2 == 0;
    for (int r = 0; r < 4; r++) put(r, r == R_FL || r == R_RL ? LEFT : RIGHT, on ? AMBER : BLACK);
  } else if (fabsf(s.turn) > 0.3f && moving) {    // turn signals on the outer side
    const bool on = (now / 320) % 2 == 0;
    const int a = s.turn > 0 ? R_FR : R_FL, b = s.turn > 0 ? R_RR : R_RL, side = s.turn > 0 ? RIGHT : LEFT;
    put(a, side, on ? AMBER : BLACK);
    put(b, side, on ? AMBER : BLACK);
  }
  if (!std::isnan(s.distance) && s.distance < 30 && fwd > 0.05f) {   // getting close: inner front LEDs warn
    const Rgb w = mix(RED, AMBER, s.distance / 30);
    put(R_FL, RIGHT, w);
    put(R_FR, LEFT, w);
  }
}

inline void draw_mode(const Scene &s, uint32_t now) {
  static const uint8_t WHEEL_SPOT[4] = {FRONT, RIGHT, REAR, LEFT};
  static float heat[24], spin[4];
  static uint32_t last = 0;
  const float dt = now - last > 200 ? 0.04f : (now - last) / 1000.0f;
  last = now;
  switch (s.mode) {
    default:
    case AUTO: draw_auto(s, now); break;
    case WHEELS:                                  // each ring turns with its wheel
      for (int r = 0; r < 4; r++) {
        const float v = r == R_FL || r == R_RL ? s.l : s.r;
        spin[r] += v * dt * 12;
        spin[r] -= 4 * floorf(spin[r] / 4);
        const Rgb c = v >= 0 ? mix(GREEN, AMBER, v) : mix(BLUE, Rgb{1, 0, 0.6f}, -v);
        for (int k = 0; k < 4; k++) {
          float d = fabsf(k - spin[r]);
          if (d > 2) d = 4 - d;
          put(r, WHEEL_SPOT[k], v == 0 ? dim(GREEN, 0.06f) : dim(c, d < 1.3f ? 1 - d / 1.5f : 0.05f));
        }
        put(r, CENTRE, dim(c, 0.15f + 0.6f * fabsf(v)));
        put(r, UNDER, dim(c, 0.4f * fabsf(v)));
      }
      break;
    case RADAR: {                                 // green far .. red close
      const float d = std::isnan(s.distance) ? 100 : s.distance > 100 ? 100 : s.distance;
      const Rgb c = std::isnan(s.distance) ? Rgb{0, 0.05f, 0.1f} : hsv(d / 100 * 0.33f, 1, 1);
      const float pulse = 0.35f + 0.65f * (0.5f + 0.5f * sinf(now * (0.004f + 0.025f * (1 - d / 100))));
      for (int i = 0; i < 24; i++) buf[i] = dim(c, i < 12 ? pulse : 0.15f * pulse);
      break;
    }
    case RAINBOW:
      for (int r = 0; r < 4; r++) {
        for (int k = 0; k < 4; k++) put(r, WHEEL_SPOT[k], hsv(k / 4.0f + ((r == R_FL || r == R_RL) ? -1 : 1) * (now % 60000) / 2500.0f, 1, 1));
        put(r, CENTRE, hsv(now / 5000.0f, 1, 0.6f));
        put(r, UNDER, hsv(r / 4.0f + now / 4000.0f, 1, 1));
      }
      break;
    case COMET: {                                 // runs round the robot, ring by ring
      const float pos = now % 2400 / 2400.0f * 16;
      static const uint8_t LAP[4][4] = {{REAR, LEFT, FRONT, RIGHT}, {LEFT, FRONT, RIGHT, REAR}, {FRONT, RIGHT, REAR, LEFT}, {RIGHT, REAR, LEFT, FRONT}};
      all(BLACK);
      for (int i = 0; i < 16; i++) {
        float d = pos - i;
        if (d < 0) d += 16;
        put(i / 4, LAP[i / 4][i % 4], dim(hsv(now / 9000.0f, 0.9f, 1), d < 6 ? (1 - d / 6) * (1 - d / 6) : 0));
      }
      break;
    }
    case FIRE:
      for (int i = 0; i < 24; i++) {
        heat[i] += ((esp_random() % 1000) / 1000.0f - heat[i]) * 0.25f;
        const float h = 0.25f + 0.75f * heat[i];
        buf[i] = {h, h * h * 0.38f, h * h * h * 0.03f};
      }
      break;
    case OCEAN:
      for (int i = 0; i < 24; i++) {
        const float w = 0.5f + 0.5f * sinf(now / 600.0f + i * 0.7f) * sinf(now / 1100.0f - i * 0.4f);
        buf[i] = {0, 0.1f + 0.45f * w * w, 0.25f + 0.6f * w};
      }
      break;
    case TWINKLE:
      for (int i = 0; i < 24; i++) {
        heat[i] *= 0.93f;
        if (esp_random() % 90 == 0) heat[i] = 1;
        buf[i] = mix(dim(BLUE, 0.05f), WHITE, heat[i]);
      }
      break;
    case BREATHE: {
      const float b = 0.08f + 0.92f * powf(0.5f + 0.5f * sinf(now / 900.0f), 2);
      all(dim({s.user_r / 255.0f, s.user_g / 255.0f, s.user_b / 255.0f}, b));
      break;
    }
    case POLICE: {
      const bool left = (now / 260) % 2, blink = (now / 65) % 2;
      for (int r = 0; r < 4; r++) {
        const bool is_left = r == R_FL || r == R_RL;
        ring(r, is_left == left && blink ? (is_left ? RED : BLUE) : BLACK);
      }
      break;
    }
    case PARTY: {
      const uint32_t beat = now / 240;
      for (int r = 0; r < 4; r++) ring(r, hsv(((beat * 7 + r * 5) % 16) / 16.0f, 1, (beat + r) % 2 ? 1 : 0.15f));
      break;
    }
    case COLOUR: all({s.user_r / 255.0f, s.user_g / 255.0f, s.user_b / 255.0f}); break;
    case OFF: all(BLACK); break;
  }
}

inline void draw_cover(const Scene &s, uint32_t now) {
  switch (s.cover) {
    case Scene::NONE: break;
    case Scene::FLASH: case Scene::FULL: all(WHITE); break;
    case Scene::COUNTDOWN:                        // value 3, 2, 1: fewer rings each second
      all(BLACK);
      for (int r = 0; r < 4; r++) if (r <= (int) s.value) ring(r, dim(AMBER, 1 - (now % 1000) / 1400.0f));
      break;
    case Scene::SIREN: { Scene t = s; t.mode = POLICE; draw_mode(t, now); break; }
    case Scene::MORSE: all(s.value > 0 ? WHITE : BLACK); break;
    case Scene::SIMON:
      for (int r = 0; r < 4; r++) ring(r, dim(SIMON_COL[r], r == s.lit ? 1.0f : 0.04f));
      break;
    case Scene::GAUGE: {                          // battery: value 0..1 over the 4 rings
      const Rgb c = hsv(s.value * 0.33f, 1, 1);
      static const uint8_t ORDER[4] = {CENTRE, FRONT, RIGHT, REAR};
      all(BLACK);
      const int n = (int) roundf(s.value * 20);
      for (int i = 0; i < 20; i++) {
        const int spot = i % 5 < 4 ? ORDER[i % 5] : LEFT;
        if (i < n || (i == 0 && (now / 300) % 2)) put(i / 5, spot, c);
      }
      break;
    }
    case Scene::HUE: all(s.value < 0 ? dim(BLUE, 0.1f) : hsv(s.value, 1, 1)); break;
    case Scene::SOS: all((now % 700) < 350 ? RED : BLACK); break;
    case Scene::APP: for (int i = 0; i < 24; i++) buf[i] = app_px[i]; break;
    case Scene::TEST: {                           // value = seconds since the start
      const int k = (int) s.value;
      all(k == 0 ? RED : k == 1 ? GREEN : k == 2 ? BLUE : WHITE);
      break;
    }
  }
}

// Draws one frame. Brightness, a soft curve for the eye, then the current limit.
inline void frame(esphome::light::AddressableLight &it) {
  const Scene &s = scene;
  const uint32_t now = millis();
  if (s.cover == Scene::NONE) {
    draw_mode(s, now);
    if (s.mode != OFF)
      for (int r = 0; r < 4; r++) {               // a hit lights up its corner
        const uint32_t t = now - s.bump_ms[r];
        if (s.bump_ms[r] != 0 && t < 600) ring(r, dim(RED, 1 - t / 600.0f));
      }
  } else {
    draw_cover(s, now);
  }
  const bool full = s.cover == Scene::FLASH || s.cover == Scene::FULL;
  const float k = full ? 1.0f : s.brightness;
  float sum = 0;
  uint8_t out[24][3];
  for (int i = 0; i < 24; i++) {
    const float c[3] = {buf[i].r, buf[i].g, buf[i].b};
    for (int j = 0; j < 3; j++) {
      const float x = c[j] < 0 ? 0 : c[j] > 1 ? 1 : c[j];
      out[i][j] = (uint8_t) (x * x * k * 255 + 0.5f);
      sum += out[i][j];
    }
  }
  float ma = sum / 255 * 12 + 24;                 // 12 mA per colour, about 1 mA each when dark
  const float limit = (float) s.max_ma;
  const float scale = ma > limit ? (limit - 24) / (ma - 24) : 1;
  last_ma = ma > limit ? limit : ma;
  const int n = it.size() < 24 ? it.size() : 24;
  for (int i = 0; i < n; i++)
    it[i] = Color((uint8_t) (out[i][0] * scale), (uint8_t) (out[i][1] * scale), (uint8_t) (out[i][2] * scale));
}

}  // namespace neo::lights

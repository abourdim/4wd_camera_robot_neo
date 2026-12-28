// neo_eyes.h - one big eye on each OLED. Both share the same animation, so they blink and look
// together. All motion is time based: any frame rate works.
//
// side: -1 = the eye on the left when you look at the robot (its right eye), 1 = the other one.
#pragma once

#include <cmath>
#include <cstdint>

#include "esp_random.h"
#include "esphome/components/display/display.h"

namespace neo::eyes {

using esphome::Color;
using esphome::display::COLOR_OFF;
using esphome::display::COLOR_ON;
using esphome::display::Display;

enum Mood : int { NORMAL = 0, HAPPY, ANGRY, TIRED, SURPRISED, LOVE, SLEEPY, DIZZY, MOOD_COUNT };

static float look_x = 0, look_y = 0;              // where the eyes point now, -1 .. 1 (screen directions)
static float target_x = 0, target_y = 0;
static float squeeze = 1;                         // eye height, follows the mood smoothly
static uint32_t next_glance = 0, next_blink = 0, blink_start = 0;
static bool wink = false;

inline uint32_t rnd(uint32_t lo, uint32_t hi) { return lo + esp_random() % (hi - lo); }
inline float frnd() { return (float) (esp_random() % 2001) / 1000.0f - 1.0f; }

inline void rrect(Display &it, int x, int y, int w, int h, int r, Color c) {
  if (w <= 0 || h <= 0) return;
  if (r * 2 + 1 > h) r = (h - 1) / 2;
  if (r * 2 + 1 > w) r = (w - 1) / 2;
  if (r < 1) { it.filled_rectangle(x, y, w, h, c); return; }
  it.filled_rectangle(x + r, y, w - 2 * r, h, c);
  it.filled_rectangle(x, y + r, w, h - 2 * r, c);
  it.filled_circle(x + r, y + r, r, c);
  it.filled_circle(x + w - r - 1, y + r, r, c);
  it.filled_circle(x + r, y + h - r - 1, r, c);
  it.filled_circle(x + w - r - 1, y + h - r - 1, r, c);
}

inline void heart(Display &it, int cx, int cy, int s) {
  const int r = s / 4;
  it.filled_circle(cx - r, cy - r / 2, r);
  it.filled_circle(cx + r, cy - r / 2, r);
  it.filled_triangle(cx - 2 * r, cy - r / 4 + 1, cx + 2 * r, cy - r / 4 + 1, cx, cy + s / 2);
}

// 0 = open .. 1 = closed, for a blink that takes 260 ms
inline float blink_amount(uint32_t now) {
  const uint32_t t = now - blink_start;
  if (t >= 260) return 0;
  const float k = t / 260.0f;
  return k < 0.5f ? k * 2 : (1 - k) * 2;
}

// Once per frame, before both screens are drawn.
// steer: the caller gives a direction (driving, something moves); otherwise the eyes glance around.
inline void animate(int mood, bool steer, float sx, float sy, uint32_t now) {
  if (steer) {
    target_x = sx; target_y = sy;
    next_glance = now + 1500;
  } else if ((int32_t) (now - next_glance) >= 0) {
    const bool centre = (esp_random() % 3) == 0;   // often look back at you
    target_x = centre ? 0 : frnd();
    target_y = centre ? 0 : frnd() * 0.6f;
    next_glance = now + (mood == SLEEPY ? rnd(3000, 6000) : rnd(800, 3500));
  }
  look_x += (target_x - look_x) * 0.45f;
  look_y += (target_y - look_y) * 0.45f;
  const float want = mood == SURPRISED ? 1.12f : mood == ANGRY ? 0.92f : 1.0f;
  squeeze += (want - squeeze) * 0.5f;
  if ((int32_t) (now - next_blink) >= 0) {
    blink_start = now;
    wink = mood == HAPPY && (esp_random() % 5) == 0;
    next_blink = now + ((esp_random() % 5) == 0 ? 340 : rnd(mood == ANGRY ? 4000 : 1800, 6000));
  }
}

inline void draw(Display &it, int side, int mood, uint32_t now) {
  const int W = it.get_width(), H = it.get_height();
  const int inner = -side;                        // direction of the nose on this screen

  if (mood == SLEEPY) {
    const int y = H * 5 / 8 + (int) (2 * sinf(now / 900.0f));   // breathing
    it.filled_rectangle(W / 2 - 30, y, 60, 4);
    if (side > 0) {                               // floating Zz
      const int z = (now / 600) % 3;
      for (int k = 0; k <= z; k++) {
        const int s = 6 + 2 * k, x = W - 44 + k * 14, yy = 22 - k * 8;
        it.line(x, yy, x + s, yy);
        it.line(x + s, yy, x, yy + s);
        it.line(x, yy + s, x + s, yy + s);
      }
    }
    return;
  }
  if (mood == DIZZY) {                            // turning spiral
    const float a0 = side * ((float) (now % 6283) / 160.0f);
    int px = W / 2, py = H / 2;
    for (int k = 1; k <= 44; k++) {
      const float a = a0 + k * 0.42f, r = k * 0.68f;
      const int x = W / 2 + (int) (r * cosf(a)), y = H / 2 + (int) (r * sinf(a));
      it.line(px, py, x, y);
      it.line(px + 1, py, x + 1, y);
      px = x; py = y;
    }
    return;
  }

  const int ew = mood == SURPRISED ? 62 : 58;
  // looking sideways, the far eye gets a little smaller (perspective)
  int eh = (int) (50 * squeeze) - (look_x * side < 0 ? (int) (fabsf(look_x) * 7) : 0);
  const int cx = W / 2 + (int) (look_x * 27), cy = H / 2 + (int) (look_y * 7);
  float b = blink_amount(now);
  if (wink && side > 0) b = 0;                    // a wink closes one eye only
  if (mood == LOVE) {
    heart(it, cx, cy, (int) (58 * (1.0f - 0.5f * b) * (1.0f + 0.06f * sinf(now / 130.0f))));
    return;
  }
  int h = (int) (eh * (1.0f - 0.92f * b));
  if (h < 4) h = 4;
  const int ex = cx - ew / 2, ey = cy - h / 2;
  rrect(it, ex, ey, ew, h, mood == SURPRISED || mood == HAPPY ? ew / 2 : 16, COLOR_ON);
  const int in_x = inner > 0 ? ex + ew + 1 : ex - 1, out_x = inner > 0 ? ex - 1 : ex + ew + 1;

  switch (mood) {
    case HAPPY:                                   // the cheek cuts the bottom: ^ ^
      it.filled_circle(cx, ey + h + ew / 4, ew * 3 / 4, COLOR_OFF);
      break;
    case ANGRY:                                   // brow slanting down to the nose
      it.filled_triangle(out_x, ey - 1, in_x, ey - 1, in_x, ey + h * 5 / 9, COLOR_OFF);
      break;
    case TIRED:                                   // heavy lid, drooping outwards
      it.filled_rectangle(ex - 1, ey - 1, ew + 3, h * 2 / 5 + 1, COLOR_OFF);
      it.filled_triangle(out_x, ey + h * 2 / 5, in_x, ey + h * 2 / 5, out_x, ey + h * 3 / 5, COLOR_OFF);
      break;
    default:                                      // pupil with a spark
      if (h > 26) {
        const int px = cx + (int) (look_x * 9), py = cy + (int) (look_y * 5), pr = mood == SURPRISED ? 7 : 11;
        it.filled_circle(px, py, pr, COLOR_OFF);
        it.filled_circle(px + pr / 3 + 1, py - pr / 3 - 1, pr / 3, COLOR_ON);
      }
      break;
  }
}

}  // namespace neo::eyes

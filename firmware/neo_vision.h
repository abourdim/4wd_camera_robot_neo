// neo_vision.h - what the robot sees with its camera. Ported from demo.h of the 2WD robot.
//
//   picture    : JPEG frame -> 128x64 grey -> dithered 1-bit (viewfinder, photo)
//   tracking   : where something moved in the picture (eyes follow, Follow mode)
//   light      : OV2640 exposure x gain -> light level (when the light sensor is missing)
//   motion     : JPEG frame size jumps -> motion score (guard dog)
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "esp_camera.h"
#include "esp_heap_caps.h"
#include "esphome/core/hal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "img_converters.h"

namespace neo::vision {

using esphome::millis;

// ------------------------------------------------------------------ camera picture
// One JPEG decode feeds three users:
//   gray[]      128x64 auto-contrast grey picture (viewfinder, photo booth)
//   track_*     where something moved, from a 32x16 grid of brightness averages
static const int VF_W = 128, VF_H = 64;          // OLED size
static const int SRC_W = 160, SRC_H = 120;       // 320x240 JPEG decoded at 1/2 scale (picture)
                                                 // or 80x60 at 1/4 scale (tracking only, ~4x faster)
static const int GRID_W = 32, GRID_H = 16;       // motion grid: 4x4 OLED pixels per cell

static uint16_t *vf_rgb = nullptr;               // 160x120 RGB565, in PSRAM
static int16_t gray[VF_W * VF_H];                // last picture, 0..255 after auto contrast
static uint8_t vf_bits[VF_W * VF_H / 8];         // viewfinder, 1 bit per OLED pixel
static uint8_t photo_bits[VF_W * VF_H / 8];      // photo booth picture
static bool vf_valid = false, photo_valid = false;
static uint32_t frames_decoded = 0;

// motion tracking
static uint8_t grid_prev[GRID_W * GRID_H];
static bool grid_valid = false;
static float track_x = 0, track_y = 0;           // -1 .. 1, image left/top = -1
static float track_strength = 0;                 // part of the picture that changed, 0 .. 1
static uint32_t track_ms = 0;                    // millis() of the last valid detection
static bool track_reset = false;                 // set when the robot moved: drop the old grid
static uint32_t decode_ms = 0;                   // how long the last decode took

// Decode a frame into gray[] and update the motion tracking.
// still = false while the robot drives / the camera is covered: the whole
// picture changes then, so the frame only becomes the new reference.
// full = false: 1/4 scale decode, enough for the motion grid (the grey
// picture is then blocky, so only use it for tracking).
inline bool decode_gray(const uint8_t *jpg, size_t len, bool still, uint32_t now, bool full = true) {
  if (jpg == nullptr || len < 100) return false;
  const uint32_t t0 = millis();
  const int sw = full ? SRC_W : SRC_W / 2, sh = full ? SRC_H : SRC_H / 2;
  if (vf_rgb == nullptr) {
    vf_rgb = (uint16_t *) heap_caps_malloc(SRC_W * SRC_H * 2, MALLOC_CAP_SPIRAM);
    if (vf_rgb == nullptr) return false;
  }
  if (!jpg2rgb565(jpg, len, (uint8_t *) vf_rgb, full ? JPG_SCALE_2X : JPG_SCALE_4X)) return false;

  static uint16_t grid_sum[GRID_W * GRID_H];
  memset(grid_sum, 0, sizeof(grid_sum));
  int lo = 255, hi = 0;
  for (int y = 0; y < VF_H; y++) {
    const int sy = y * sh / VF_H;
    for (int x = 0; x < VF_W; x++) {
      const int sx = x * sw / VF_W;
      const uint16_t p = vf_rgb[sy * sw + sx];      // native-endian RGB565 (swap_color_bytes = 0)
      const int r = (p >> 11) << 3, g = ((p >> 5) & 0x3F) << 2, b = (p & 0x1F) << 3;
      const int v = (r * 77 + g * 150 + b * 29) >> 8;
      gray[y * VF_W + x] = (int16_t) v;
      grid_sum[(y / 4) * GRID_W + x / 4] += v;
      if (v < lo) lo = v;
      if (v > hi) hi = v;
    }
  }

  // ---- motion: compare the grid with the previous frame
  uint8_t grid[GRID_W * GRID_H];
  for (int i = 0; i < GRID_W * GRID_H; i++) grid[i] = (uint8_t) (grid_sum[i] / 16);
  if (grid_valid && still && !track_reset) {
    int n = 0;
    float sx = 0, sy = 0, sw = 0;
    for (int gy = 0; gy < GRID_H; gy++)
      for (int gx = 0; gx < GRID_W; gx++) {
        const int i = gy * GRID_W + gx;
        const int d = abs((int) grid[i] - (int) grid_prev[i]);
        if (d < 18) continue;                      // ignore noise and slow light changes
        n++;
        sx += gx * d; sy += gy * d; sw += d;
      }
    track_strength = (float) n / (GRID_W * GRID_H);
    // a few cells = a hand; almost everything = a light change or the robot moved
    if (n >= 3 && track_strength < 0.5f && sw > 0) {
      track_x = (sx / sw) / (GRID_W - 1) * 2 - 1;
      track_y = (sy / sw) / (GRID_H - 1) * 2 - 1;
      track_ms = now;
    }
  }
  memcpy(grid_prev, grid, sizeof(grid));
  grid_valid = true;
  track_reset = false;

  // ---- auto contrast: stretch [lo, hi] to [0, 255]
  const int span = hi - lo < 24 ? 24 : hi - lo;
  for (int i = 0; i < VF_W * VF_H; i++) gray[i] = (int16_t) ((gray[i] - lo) * 255 / span);
  frames_decoded++;
  decode_ms = millis() - t0;
  return true;
}

// Floyd-Steinberg dithering of gray[] into a 1-bit picture (works on a copy)
inline void dither(uint8_t *bits) {
  static int16_t g[VF_W * VF_H];
  memcpy(g, gray, sizeof(g));
  memset(bits, 0, VF_W * VF_H / 8);
  for (int y = 0; y < VF_H; y++) {
    for (int x = 0; x < VF_W; x++) {
      const int i = y * VF_W + x;
      const int old = g[i];
      const int on = old >= 128;
      if (on) bits[i >> 3] |= (uint8_t) (1 << (i & 7));
      const int err = old - (on ? 255 : 0);
      if (x + 1 < VF_W) g[i + 1] += err * 7 / 16;
      if (y + 1 < VF_H) {
        if (x > 0) g[i + VF_W - 1] += err * 3 / 16;
        g[i + VF_W] += err * 5 / 16;
        if (x + 1 < VF_W) g[i + VF_W + 1] += err / 16;
      }
    }
  }
}

inline bool bit_at(const uint8_t *bits, int x, int y) {
  const int i = y * VF_W + x;
  return (bits[i >> 3] >> (i & 7)) & 1;
}
inline bool viewfinder_pixel(int x, int y) { return bit_at(vf_bits, x, y); }

// ------------------------------------------------------------------ background decoder
// Decoding + dithering takes 60-200 ms. Doing it in on_image stalls the main
// loop (OLED, motors, web page), so frames are copied and decoded by a task
// on core 0. The main loop only picks up the results.
enum JobKind : uint8_t { JOB_TRACK = 0, JOB_VIEWFINDER, JOB_PHOTO, JOB_ANALYSE };
static uint8_t *job_buf = nullptr;
static size_t job_cap = 0, job_len = 0;
static bool job_still = false;
static JobKind job_kind = JOB_TRACK;
static volatile bool job_busy = false;
static volatile bool vf_new = false;           // a new viewfinder picture is ready to show
static volatile bool photo_done = false;       // the photo booth picture is ready
static TaskHandle_t job_task = nullptr;

// ------------------------------------------------------------------ for the apps (neo_apps.h)
// JOB_ANALYSE decodes at 1/4 scale (80 x 60) and measures two things:
//   line : where the dark (or light) tape is, in a band across the bottom third of the picture
//   colour : the average colour of the 20 x 20 square in the middle
// The motion grid above runs too: track_strength is the part of the picture that changed.
static volatile uint32_t ana_seq = 0;            // counts the analysed frames
static int line_thr_user = 0;                    // 0 = automatic threshold
static bool line_dark = true;                    // a dark line on a light floor
static float line_cx = NAN;                      // 0 .. ana_w, NAN = no line seen
static int line_thr = 0, ana_w = 80, ana_h = 60;
static float col_r = 0, col_g = 0, col_b = 0;    // 0 .. 255

inline void rgb_at(const uint16_t *p, int &r, int &g, int &b) {
  r = (*p >> 11) << 3; g = ((*p >> 5) & 0x3F) << 2; b = (*p & 0x1F) << 3;
}
inline void analyse(int w, int h) {
  int r, g, b;
  long sr = 0, sg = 0, sb = 0, n = 0;
  for (int y = h / 2 - 10; y < h / 2 + 10; y++)
    for (int x = w / 2 - 10; x < w / 2 + 10; x++) { rgb_at(vf_rgb + y * w + x, r, g, b); sr += r; sg += g; sb += b; n++; }
  col_r = (float) sr / n; col_g = (float) sg / n; col_b = (float) sb / n;
  const int y0 = h * 2 / 3, y1 = h - 2;
  long sum = 0; n = 0;
  for (int y = y0; y < y1; y++)
    for (int x = 0; x < w; x++) { rgb_at(vf_rgb + y * w + x, r, g, b); sum += (r * 77 + g * 150 + b * 29) >> 8; n++; }
  const int mean = n ? (int) (sum / n) : 128;
  line_thr = line_thr_user ? line_thr_user : line_dark ? mean * 6 / 10 : (mean * 14 / 10 > 255 ? 255 : mean * 14 / 10);
  long sx = 0, cnt = 0;
  for (int y = y0; y < y1; y++)
    for (int x = 0; x < w; x++) {
      rgb_at(vf_rgb + y * w + x, r, g, b);
      const int v = (r * 77 + g * 150 + b * 29) >> 8;
      if (line_dark ? v < line_thr : v > line_thr) { sx += x; cnt++; }
    }
  line_cx = cnt > n / 50 && cnt < n * 6 / 10 ? (float) sx / cnt : NAN;   // a few pixels = noise, most = no line
  ana_w = w; ana_h = h;
}

inline void job_loop(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const JobKind kind = job_kind;
    const bool ok = decode_gray(job_buf, job_len, job_still && kind != JOB_PHOTO, millis(), kind != JOB_TRACK && kind != JOB_ANALYSE);
    if (ok && kind == JOB_ANALYSE) { analyse(SRC_W / 2, SRC_H / 2); ana_seq = ana_seq + 1; }
    if (ok && kind == JOB_VIEWFINDER) { dither(vf_bits); vf_valid = true; vf_new = true; }
    if (ok && kind == JOB_PHOTO) { dither(photo_bits); photo_valid = true; }
    if (kind == JOB_PHOTO) photo_done = true;    // also on failure, so the booth goes on
    job_busy = false;
  }
}

// Queue a frame. Returns false (frame skipped) while the previous one is still decoding.
inline bool submit(const uint8_t *jpg, size_t len, JobKind kind, bool still) {
  if (job_busy || jpg == nullptr || len < 100) return false;
  if (job_task == nullptr) {
    xTaskCreatePinnedToCore(job_loop, "cam_decode", 6144, nullptr, 1, &job_task, 0);
    if (job_task == nullptr) return false;
  }
  if (len > job_cap) {
    if (job_buf != nullptr) heap_caps_free(job_buf);
    job_cap = len + 4096;
    job_buf = (uint8_t *) heap_caps_malloc(job_cap, MALLOC_CAP_SPIRAM);
    if (job_buf == nullptr) { job_cap = 0; return false; }
  }
  memcpy(job_buf, jpg, len);
  job_len = len;
  job_kind = kind;
  job_still = still;
  job_busy = true;
  xTaskNotifyGive(job_task);
  return true;
}

// ------------------------------------------------------------------ light meter
// The OV2640 auto-exposure picks a longer exposure and more gain in the dark.
// Brightness ~ 1 / (exposure * gain). Returned on a log scale, 0 (dark) .. ~100.
// Returns -1 if the camera is not running.
inline float light_level() {
  sensor_t *s = esp_camera_sensor_get();
  if (s == nullptr || s->get_reg == nullptr) return -1;
  // bank 1 (sensor) registers: 0x100 | reg
  const int aec_hi = s->get_reg(s, 0x145, 0x3F);   // AEC[15:10]
  const int aec_mid = s->get_reg(s, 0x110, 0xFF);  // AEC[9:2]
  const int aec_lo = s->get_reg(s, 0x104, 0x03);   // AEC[1:0]
  const int gain = s->get_reg(s, 0x100, 0xFF);     // AGC gain
  if (aec_hi < 0 || aec_mid < 0 || aec_lo < 0 || gain < 0) return -1;
  const float exposure = (float) ((aec_hi << 10) | (aec_mid << 2) | aec_lo) + 1.0f;
  // OV2640 gain = (bit7+1)(bit6+1)(bit5+1)(bit4+1)(1 + low nibble / 16)
  const float g = (1 + ((gain >> 7) & 1)) * (1 + ((gain >> 6) & 1)) * (1 + ((gain >> 5) & 1)) *
                  (1 + ((gain >> 4) & 1)) * (1.0f + (gain & 0x0F) / 16.0f);
  const float lvl = 100.0f - 10.0f * log2f(exposure * g);   // ~0 at max exposure x gain
  return lvl < 0 ? 0 : lvl;
}

// ------------------------------------------------------------------ motion
// Compressed JPEG size changes when the scene changes. Keep a slow average and
// return how far this frame is from it, in percent.
static float motion_avg = 0;
static float motion_score = 0;

inline float motion_update(size_t len) {
  if (len == 0) return motion_score;
  if (motion_avg <= 0) motion_avg = (float) len;
  const float diff = fabsf((float) len - motion_avg) * 100.0f / motion_avg;
  motion_avg = motion_avg * 0.9f + (float) len * 0.1f;       // adapts to slow light changes
  motion_score = motion_score * 0.5f + diff * 0.5f;          // smooth single-frame noise
  return motion_score;
}

}  // namespace neo::vision

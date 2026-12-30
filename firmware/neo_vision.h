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
static const int MAX_DEC_PIXELS = 400 * 300;     // the camera sends up to 800x600: decoded at 1/2 scale (picture)
                                                 // or 1/4 scale (tracking, apps: ~4x faster)
static const int GRID_W = 32, GRID_H = 16;       // motion grid: 4x4 OLED pixels per cell

static uint16_t *vf_rgb = nullptr;               // decoded RGB565, in PSRAM
static size_t vf_rgb_cap = 0;                    // its size in bytes
static int dec_w = 80, dec_h = 60;               // size of the last decoded picture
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

// Width and height from the JPEG frame header (SOFn marker)
inline bool jpeg_size(const uint8_t *p, size_t n, int &w, int &h) {
  if (n < 4 || p[0] != 0xFF || p[1] != 0xD8) return false;
  size_t i = 2;
  while (i + 9 < n) {
    if (p[i] != 0xFF) { i++; continue; }
    const uint8_t m = p[i + 1];
    if (m == 0xFF) { i++; continue; }                               // fill byte
    if (m == 0x01 || (m >= 0xD0 && m <= 0xD8)) { i += 2; continue; }  // markers without a length
    if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
      h = (p[i + 5] << 8) | p[i + 6];
      w = (p[i + 7] << 8) | p[i + 8];
      return w > 0 && h > 0;
    }
    if (m == 0xDA || m == 0xD9) return false;                       // scan / end before a frame header
    i += 2 + ((p[i + 2] << 8) | p[i + 3]);
  }
  return false;
}

// Decode a frame into gray[] and update the motion tracking.
// still = false while the robot drives / the camera is covered: the whole
// picture changes then, so the frame only becomes the new reference.
// full = false: 1/4 scale decode, enough for the motion grid (the grey
// picture is then blocky, so only use it for tracking).
inline bool decode_gray(const uint8_t *jpg, size_t len, bool still, uint32_t now, bool full = true) {
  if (jpg == nullptr || len < 100) return false;
  const uint32_t t0 = millis();
  int jw = 0, jh = 0;
  if (!jpeg_size(jpg, len, jw, jh)) return false;
  const int scale = full ? 2 : 4;
  const int sw = (jw + scale - 1) / scale, sh = (jh + scale - 1) / scale;
  if (sw < 24 || sh < 24 || sw * sh > MAX_DEC_PIXELS) return false;
  // jpg2rgb565 is not told the size of the buffer: make sure the whole picture fits, and a row of blocks more
  const size_t need = (size_t) (sw + 16) * (sh + 16) * 2;
  if (need > vf_rgb_cap) {
    if (vf_rgb != nullptr) heap_caps_free(vf_rgb);
    vf_rgb = (uint16_t *) heap_caps_malloc(need, MALLOC_CAP_SPIRAM);
    vf_rgb_cap = vf_rgb != nullptr ? need : 0;
    if (vf_rgb == nullptr) return false;
  }
  if (!jpg2rgb565(jpg, len, (uint8_t *) vf_rgb, full ? JPG_SCALE_2X : JPG_SCALE_4X)) return false;
  dec_w = sw; dec_h = sh;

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
//   colour : the average colour of the square in the middle, of the floor just ahead, and where a colour is (hunt)
// The motion grid above runs too: track_strength is the part of the picture that changed.
static volatile uint32_t ana_seq = 0;            // counts the analysed frames
static int line_thr_user = 0;                    // 0 = automatic threshold
static bool line_dark = true;                    // a dark line on a light floor
static float line_cx = NAN;                      // 0 .. ana_w, NAN = no line seen
static int line_thr = 0, ana_w = 80, ana_h = 60;
static float col_r = 0, col_g = 0, col_b = 0;    // 0 .. 255
static bool line_wide = false;                   // tape right across the picture: the finish line
static float floor_r = 0, floor_g = 0, floor_b = 0;   // the floor just ahead (colour cards)
static volatile int hunt_target = -1;            // colour the Colour hunt looks for, -1 = none
static bool hunt_ok = false;
static float hunt_x = 0, hunt_wide = 0;          // where it is, -1 left .. 1 right, and how much of the width it covers

// A paper card or a toy seen by the camera: red, green, blue, yellow, or none (grey or white, or too dark to tell).
// Same order as "Hunt colour" on the page.
enum Colour : int { COL_NONE = -1, COL_RED = 0, COL_GREEN, COL_BLUE, COL_YELLOW };
inline int classify_colour(int r, int g, int b) {
  const int mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
  if (mx < 50) return COL_NONE;                        // too dark
  if ((mx - mn) * 100 < 35 * mx) return COL_NONE;      // grey, white, beige: not a colour
  if (r * 10 > b * 16 && g * 10 > b * 16 && abs(r - g) * 10 < mx * 3) return COL_YELLOW;
  if (r == mx) return g * 10 < r * 6 ? COL_RED : COL_YELLOW;     // orange paper counts as yellow
  return g == mx ? COL_GREEN : COL_BLUE;
}
// Cards held up to the camera, one at a time: a colour counts once two pictures in a row show it. The same colour
// again only counts after the card was taken away.
struct CardReader {
  int last = COL_NONE, votes = 0, taken = COL_NONE;
  bool away = true;
  void reset() { *this = CardReader(); }
  int feed(int col) {                                  // -> the colour taken now, or COL_NONE
    if (col == COL_NONE) { away = true; votes = 0; last = COL_NONE; return COL_NONE; }
    votes = col == last ? votes + 1 : 1;
    last = col;
    if (votes < 2 || (!away && col == taken)) return COL_NONE;
    away = false; taken = col;
    return col;
  }
};

inline void rgb_at(const uint16_t *p, int &r, int &g, int &b) {
  r = (*p >> 11) << 3; g = ((*p >> 5) & 0x3F) << 2; b = (*p & 0x1F) << 3;
}
inline void analyse(int w, int h) {
  int r, g, b;
  long sr = 0, sg = 0, sb = 0, n = 0;
  const int q = w / 8;                               // half the side of the square (10 pixels at 320x240)
  for (int y = h / 2 - q; y < h / 2 + q; y++)
    for (int x = w / 2 - q; x < w / 2 + q; x++) { rgb_at(vf_rgb + y * w + x, r, g, b); sr += r; sg += g; sb += b; n++; }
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
  line_wide = cnt >= n * 6 / 10;
  sr = sg = sb = n = 0;                            // the floor just ahead: bottom quarter, middle third
  for (int y = h * 3 / 4; y < h; y++)
    for (int x = w / 3; x < w * 2 / 3; x++) { rgb_at(vf_rgb + y * w + x, r, g, b); sr += r; sg += g; sb += b; n++; }
  floor_r = (float) sr / n; floor_g = (float) sg / n; floor_b = (float) sb / n;
  if (hunt_target >= 0) {                          // columns with several matching pixels make the target
    float tx = 0;
    int cols = 0;
    for (int x = 0; x < w; x++) {
      int hit = 0;
      for (int y = 0; y < h; y++) { rgb_at(vf_rgb + y * w + x, r, g, b); if (classify_colour(r, g, b) == hunt_target) hit++; }
      if (hit * 16 >= h) { tx += x; cols++; }
    }
    hunt_ok = cols * 40 >= w;                      // a few columns: not a speck of noise
    if (hunt_ok) { hunt_x = tx / cols / (w - 1) * 2 - 1; hunt_wide = (float) cols / w; }
  } else hunt_ok = false;
  ana_w = w; ana_h = h;
}

inline void job_loop(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const JobKind kind = job_kind;
    const bool ok = decode_gray(job_buf, job_len, job_still && kind != JOB_PHOTO, millis(), kind != JOB_TRACK && kind != JOB_ANALYSE);
    if (ok && kind == JOB_ANALYSE) { analyse(dec_w, dec_h); ana_seq = ana_seq + 1; }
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

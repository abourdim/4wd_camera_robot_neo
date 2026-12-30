// neo_games.h - Turtle language and Morse code (from the 2WD robot), and the Simon game (new).
#pragma once

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "esp_random.h"

namespace neo {

// ------------------------------------------------------------------ Card coder: a colour is a Turtle command
// (0 red, 1 green, 2 blue, 3 yellow: neo_vision.h Colour)
inline const char *card_command(int col) {
  static const char *const C[4] = {"BEEP", "F20", "L90", "R90"};
  return col >= 0 && col < 4 ? C[col] : "";
}

// ------------------------------------------------------------------ turtle
// Program: commands separated by spaces, commas or new lines, case does not matter.
//   F n / B n   forward / back n cm        L n / R n   turn left / right n degrees
//   W n         wait n ms                  BEEP        short beep
//   SPEED n     set the Speed slider (20..100 %)
//   REPEAT n [ ... ]   repeat the block n times (blocks can be nested)
// The number may be glued to the command (F50) or separate (F 50).
namespace turtle {

enum Op : uint8_t { FWD, BACK, LEFT, RIGHT, WAIT, BEEP, SPEED };
struct Step { Op op; float value; };
static const char *const OP_NAMES[] = {"F", "B", "L", "R", "W", "BEEP", "SPEED"};

static std::vector<Step> steps;
static size_t pc = 0;
static std::string error;

inline std::vector<std::string> tokenize(const std::string &src) {
  std::vector<std::string> out;
  std::string cur;
  auto flush = [&]() { if (!cur.empty()) { out.push_back(cur); cur.clear(); } };
  for (char c : src) {
    if (c == '[' || c == ']') { flush(); out.push_back(std::string(1, c)); }
    else if (c == ' ' || c == ',' || c == ';' || c == '\n' || c == '\r' || c == '\t') flush();
    else cur += (char) toupper((unsigned char) c);
  }
  flush();
  return out;
}

inline bool is_number(const std::string &t) {
  if (t.empty()) return false;
  for (char c : t) if (!isdigit((unsigned char) c) && c != '.') return false;
  return true;
}

// parse tokens[i..] until "]" (depth > 0) or the end; append to out
inline bool parse(const std::vector<std::string> &tk, size_t &i, std::vector<Step> &out, int depth) {
  while (i < tk.size()) {
    const std::string t = tk[i++];
    if (t == "]") {
      if (depth > 0) return true;
      error = "']' without '['";
      return false;
    }
    if (t == "REPEAT" || t == "RP") {
      if (i >= tk.size() || !is_number(tk[i])) { error = "REPEAT needs a number"; return false; }
      const int n = atoi(tk[i++].c_str());
      if (i >= tk.size() || tk[i] != "[") { error = "REPEAT n needs [ ... ]"; return false; }
      i++;
      std::vector<Step> block;
      if (!parse(tk, i, block, depth + 1)) return false;
      for (int k = 0; k < n; k++) {
        if (out.size() + block.size() > 400) { error = "program too long (400 steps max)"; return false; }
        out.insert(out.end(), block.begin(), block.end());
      }
      continue;
    }
    // split "F50" into "F" + "50"
    size_t cut = 0;
    while (cut < t.size() && isalpha((unsigned char) t[cut])) cut++;
    const std::string cmd = t.substr(0, cut);
    std::string num = t.substr(cut);
    Op op;
    if (cmd == "F" || cmd == "FD" || cmd == "FORWARD") op = FWD;
    else if (cmd == "B" || cmd == "BK" || cmd == "BACK") op = BACK;
    else if (cmd == "L" || cmd == "LT" || cmd == "LEFT") op = LEFT;
    else if (cmd == "R" || cmd == "RT" || cmd == "RIGHT") op = RIGHT;
    else if (cmd == "W" || cmd == "WAIT") op = WAIT;
    else if (cmd == "BEEP") op = BEEP;
    else if (cmd == "SPEED") op = SPEED;
    else { error = "unknown command '" + t + "'"; return false; }
    if (op != BEEP && num.empty()) {
      if (i < tk.size() && is_number(tk[i])) num = tk[i++];
      else { error = "'" + cmd + "' needs a number"; return false; }
    }
    if (!num.empty() && !is_number(num)) { error = "bad number in '" + t + "'"; return false; }
    if (out.size() >= 400) { error = "program too long (400 steps max)"; return false; }
    out.push_back({op, num.empty() ? 0.0f : (float) atof(num.c_str())});
  }
  if (depth > 0) { error = "missing ']'"; return false; }
  return true;
}

inline bool compile(const std::string &src) {
  steps.clear();
  error.clear();
  pc = 0;
  const auto tk = tokenize(src);
  size_t i = 0;
  if (!parse(tk, i, steps, 0)) { steps.clear(); return false; }
  if (steps.empty()) { error = "empty program"; return false; }
  return true;
}

inline std::string describe(const Step &st) {
  char b[24];
  if (st.op == BEEP) return "BEEP";
  snprintf(b, sizeof(b), "%s %g", OP_NAMES[st.op], st.value);
  return b;
}

}  // namespace turtle

// ------------------------------------------------------------------ morse
namespace morse {

static const char *const LETTERS[26] = {".-",   "-...", "-.-.", "-..",  ".",   "..-.", "--.",  "....", "..",
                                        ".---", "-.-",  ".-..", "--",   "-.",  "---",  ".--.", "--.-", ".-.",
                                        "...",  "-",    "..-",  "...-", ".--", "-..-", "-.--", "--.."};
static const char *const DIGITS[10] = {"-----", ".----", "..---", "...--", "....-",
                                       ".....", "-....", "--...", "---..", "----."};

inline const char *encode(char c) {
  c = (char) toupper((unsigned char) c);
  if (c >= 'A' && c <= 'Z') return LETTERS[c - 'A'];
  if (c >= '0' && c <= '9') return DIGITS[c - '0'];
  if (c == '?') return "..--..";
  if (c == '.') return ".-.-.-";
  if (c == '!') return "-.-.--";
  return nullptr;
}

inline char decode(const std::string &sym) {
  for (int i = 0; i < 26; i++) if (sym == LETTERS[i]) return (char) ('A' + i);
  for (int i = 0; i < 10; i++) if (sym == DIGITS[i]) return (char) ('0' + i);
  if (sym == "..--..") return '?';
  if (sym == ".-.-.-") return '.';
  if (sym == "-.-.--") return '!';
  return '#';                                     // unknown pattern
}

// ---- receiver (the switch is the key)
static std::string symbol;                        // dots and dashes of the letter being keyed
static std::string received;                      // decoded text
static uint32_t down_ms = 0, up_ms = 0;
static bool space_done = true;

inline void key_down(uint32_t now) { down_ms = now; }
inline void key_up(uint32_t now, uint32_t unit) {
  const uint32_t len = now - down_ms;
  symbol += len < unit * 2 ? '.' : '-';           // a dash is 3 units, split at 2
  if (symbol.size() > 7) symbol.erase(0, symbol.size() - 7);
  up_ms = now;
  space_done = false;
}
// call often: closes a letter after 3 silent units, a word after 7.
// Returns true when the received text changed.
inline bool tick(uint32_t now, uint32_t unit, bool key_is_down) {
  if (key_is_down || up_ms == 0) return false;
  const uint32_t gap = now - up_ms;
  if (!symbol.empty() && gap > unit * 3) {
    received += decode(symbol);
    symbol.clear();
    if (received.size() > 60) received.erase(0, received.size() - 60);
    return true;
  }
  if (symbol.empty() && !space_done && gap > unit * 7) {
    received += ' ';
    space_done = true;
    return true;
  }
  return false;
}

// ---- sender: text -> on/off durations in units
struct Beat { bool on; uint8_t units; int16_t char_index; };
static std::vector<Beat> beats;
static size_t beat = 0;
static uint32_t beat_end = 0;
static std::string sending;
static int sending_index = -1;                    // character being sent, for the OLED

inline void prepare(const std::string &text) {
  beats.clear();
  beat = 0;
  beat_end = 0;
  sending = text;
  for (size_t i = 0; i < text.size(); i++) {
    if (text[i] == ' ') { beats.push_back({false, 7, (int16_t) i}); continue; }
    const char *code = encode(text[i]);
    if (code == nullptr) continue;
    for (const char *c = code; *c; c++) {
      beats.push_back({true, (uint8_t) (*c == '.' ? 1 : 3), (int16_t) i});
      beats.push_back({false, 1, (int16_t) i});    // gap inside a letter
    }
    beats.back().units = 3;                        // gap between letters
  }
}

}  // namespace morse

// ------------------------------------------------------------------ Simon
// The four rings show a sequence of colours; repeat it on the four bumpers.
// One more step every round. Pad 0 front left, 1 front right, 2 rear right, 3 rear left
// (the order of the rings on the NeoPixel chain).
namespace simon {

enum State : uint8_t { IDLE, INTRO, SHOW, INPUT_, GOOD, LOST };
static State state = IDLE;
static uint8_t seq[60];
static int length = 0, index = 0, best = 0, score = 0;
static int lit = -1;                              // ring that shines now, -1 = none
static uint32_t t0 = 0;
static float beep_hz = 0;                         // tone to play now, 0 = silence
static const float NOTES[4] = {1319, 1568, 2093, 2637};

inline void go(State s, uint32_t now) { state = s; t0 = now; index = 0; lit = -1; beep_hz = 0; }
inline void add_step() { seq[length++] = (uint8_t) (esp_random() & 3); }
inline void start(uint32_t now) { length = 0; score = 0; add_step(); go(INTRO, now); }
inline void end() { state = IDLE; lit = -1; beep_hz = 0; }

// pad: bumper that was just pressed (0..3), or -1. held: bumper that is down now, or -1.
inline void tick(uint32_t now, int pad, int held) {
  const uint32_t t = now - t0;
  const uint32_t on = length < 5 ? 420 : length < 10 ? 320 : 230, slot = on + 130;   // faster and faster
  switch (state) {
    case IDLE: break;
    case INTRO: if (t > 1500) go(SHOW, now); break;
    case SHOW: {
      const int i = (int) (t / slot);
      if (i >= length) { go(INPUT_, now); break; }
      const bool shine = t % slot < on;
      lit = shine ? seq[i] : -1;
      beep_hz = shine ? NOTES[seq[i]] : 0;
      break;
    }
    case INPUT_:
      lit = held;
      beep_hz = held >= 0 ? NOTES[held] : 0;
      if (pad >= 0) {
        t0 = now;
        if (pad != seq[index]) { go(LOST, now); break; }
        if (++index == length) {
          score = length;
          if (score > best) best = score;
          go(GOOD, now);
        }
      } else if (t > 6000) go(LOST, now);         // too slow
      break;
    case GOOD:
      if (t > 900) {
        if (length >= (int) sizeof(seq)) { go(LOST, now); break; }
        add_step();
        go(SHOW, now);
      }
      break;
    case LOST:
      if (t < 1200) { beep_hz = 220; lit = seq[length > 0 ? length - 1 : 0]; }
      else { beep_hz = 0; lit = -1; }
      if (t > 4000) start(now);
      break;
  }
}

}  // namespace simon
}  // namespace neo

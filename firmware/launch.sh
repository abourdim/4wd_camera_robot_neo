#!/usr/bin/env bash
# launch.sh - the robot firmware and the board tests of the 4WD camera robot neo.
# Adapted from the 2WD robot's launch.sh (same ESPHome folder, nothing to reinstall).
#
#   ./launch.sh            show the menu
#   ./launch.sh robot      the ROBOT firmware: set Wi-Fi, compile, flash over USB (first time)
#   ./launch.sh robot ota  update it over Wi-Fi (also: wifi config compile usb logs open demo clean)
#   ./launch.sh neo        NeoPixel test + GPIO4 blink: compile, flash over USB, watch the steps
#   ./launch.sh neo 6      same, with 6 LEDs soldered
#   ./launch.sh all        same, with all 24 LEDs (4 rings)
#   ./launch.sh blink      blink GPIO4 (white LED of the ESP32-CAM): does the ESP32 run?
#   ./launch.sh tests      ALL board tests in one go: flash if needed, then every test in turn
#   ./launch.sh board      the Tests menu: LEDs, chips, motors, buttons, eyes, sensors, camera...
#   ./launch.sh board motors   one of them (after ./launch.sh board flash)
#   ./launch.sh bright 20  brightness of that blink, in %
#
# Steps: robot neo all blink tests board count bright check install config compile usb logs clean help
#
# Every command is printed (after a ▶) before it runs.
# Overrides: PORT=COM5  ROBOT_IP=192.168.1.42  TEST=blink (for config, compile, usb, logs, clean)  ESPHOME_VERSION=2026.7.3

set -u
cd "$(dirname "$0")" || exit 1

NEO_YAML="neopixel_test.yaml"
use_test() {   # use_test neo|blink|board|robot: which program the build steps work on
  case "$1" in
    blink) YAML="blink_test.yaml"; NAME="neo-blink-test" ;;
    board) YAML="board_test.yaml"; NAME="neo-board-test" ;;
    robot|4wd_camera_robot_neo.yaml) YAML="4wd_camera_robot_neo.yaml"; NAME="neo-robot" ;;
    *)     YAML="$NEO_YAML";       NAME="neo-neopixel-test" ;;
  esac
}
use_test "${TEST:-neo}"
ROBOT="${ROBOT_IP:-neo-robot.local}"   # address of the robot on the network
ESPHOME_VERSION="${ESPHOME_VERSION:-2026.7.3}"
VENV="$HOME/esphome-venv"
PORT="${PORT:-}"

# ---------------------------------------------------------------- Colours
if [ -t 1 ]; then
  OFF=$'\e[0m'; BOLD=$'\e[1m'; DIM=$'\e[2m'
  RED=$'\e[31m'; GREEN=$'\e[32m'; YELLOW=$'\e[33m'; BLUE=$'\e[34m'
  MAGENTA=$'\e[35m'; CYAN=$'\e[36m'; WHITE=$'\e[97m'
else
  OFF=""; BOLD=""; DIM=""; RED=""; GREEN=""; YELLOW=""; BLUE=""
  MAGENTA=""; CYAN=""; WHITE=""
fi

ok()    { printf '%s  ✅ %s%s\n' "$GREEN$BOLD" "$*" "$OFF"; }
bad()   { printf '%s  ❌ %s%s\n' "$RED$BOLD" "$*" "$OFF"; }
warn()  { printf '%s  ⚠️  %s%s\n' "$YELLOW$BOLD" "$*" "$OFF"; }
info()  { printf '%s  👉 %s%s\n' "$CYAN" "$*" "$OFF"; }
title() { printf '\n%s%s %s %s\n\n' "$MAGENTA$BOLD" "━━━" "$*" "━━━$OFF"; }

# Print a command in bright colours, then run it.
show_cmd() {
  local s="" a
  for a in "$@"; do
    case "$a" in *" "*) s+=" \"$a\"" ;; *) s+=" $a" ;; esac
  done
  s="${s//$HOME/\~}"
  printf '%s  ▶%s%s\n' "$BOLD$YELLOW" "$WHITE$s" "$OFF"
}
run() {
  show_cmd "$@"
  "$@"
  local rc=$?
  if [ $rc -ne 0 ]; then bad "That command failed (code $rc)"; fi
  return $rc
}

ask_yes() {   # ask_yes "question" -> 0 for yes
  local a
  read -r -p "${BOLD}${BLUE}  ❓ $1 [y/N] ${OFF}" a
  [[ "$a" =~ ^[yYoO] ]]
}
pause() { read -r -p "${DIM}  Press Enter to go back to the menu...${OFF}" _; }

# ---------------------------------------------------------------- Helpers
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) WINDOWS=1 ;;
  *) WINDOWS=0 ;;
esac

# The Python used to make the ESPHome folder. On Windows it must be a normal
# Windows Python (python.org): MSYS2's own python3 makes a different kind of
# folder, and ESPHome cannot build with it. The Windows Store "python3" stub
# is skipped too (it prints nothing useful).
PY=()
MSYS_PY=""
WINHOME=""
if [ "$WINDOWS" = 1 ]; then
  # The Windows user folder (C:\Users\<name>). An MSYS2 shell may hide
  # USERPROFILE, so ask Windows itself when it is missing.
  if [ -n "${USERPROFILE:-}" ]; then
    WINHOME="$(cygpath -u "$USERPROFILE")"
  else
    WINHOME="$(powershell.exe -NoProfile -Command '[Environment]::GetFolderPath("UserProfile")' 2>/dev/null | tr -d '\r')"
    [ -n "$WINHOME" ] && WINHOME="$(cygpath -u "$WINHOME")"
  fi
  [ -d "$WINHOME" ] || WINHOME="/c/Users/$USER"
  # ESP-IDF / PlatformIO tools refuse to run without these Windows variables
  if [ -z "${USERPROFILE:-}" ] && [ -d "$WINHOME" ]; then
    export USERPROFILE; USERPROFILE="$(cygpath -w "$WINHOME")"
    export LOCALAPPDATA="${LOCALAPPDATA:-$USERPROFILE\\AppData\\Local}"
    export APPDATA="${APPDATA:-$USERPROFILE\\AppData\\Roaming}"
  fi

  try_py() {   # try_py <command...>: keep it if it is a Windows Python
    local plat
    plat="$("$@" -c 'import sysconfig; print(sysconfig.get_platform())' 2>/dev/null | tr -d '\r')"
    case "$plat" in
      win-*) PY=("$@"); return 0 ;;
      ?*)    MSYS_PY="$1" ;;
    esac
    return 1
  }
  # 1. on the PATH (Git Bash usually has these)
  for c in py python python3; do
    command -v "$c" >/dev/null 2>&1 || continue
    if [ "$c" = py ]; then try_py py -3 && break; else try_py "$c" && break; fi
  done
  # 2. the usual python.org install folders (MSYS2 shells don't see them)
  if [ ${#PY[@]} -eq 0 ]; then
    for f in "$WINHOME"/AppData/Local/Programs/Python/Launcher/py.exe \
             $(ls -d "$WINHOME"/AppData/Local/Programs/Python/Python3*/python.exe 2>/dev/null | sort -rV) \
             $(ls -d /c/Program\ Files/Python3*/python.exe 2>/dev/null | sort -rV | tr ' ' '?'); do
      f="${f//\?/ }"
      [ -x "$f" ] || continue
      case "$f" in */py.exe) try_py "$f" -3 && break ;; *) try_py "$f" && break ;; esac
    done
  fi
else
  for c in python3 python; do
    if command -v "$c" >/dev/null 2>&1; then PY=("$c"); break; fi
  done
fi

# The ESPHome folder (venv). On Windows it lives in the Windows user folder,
# so Git Bash and MSYS2 (which have different home folders) share one copy.
# Programs inside it: bin/ on Linux and macOS, Scripts/ on Windows.
if [ "$WINDOWS" = 1 ] && [ -d "$WINHOME" ]; then
  VENV="$WINHOME/esphome-venv"
fi
if [ "$WINDOWS" = 1 ]; then VBIN="$VENV/Scripts"; EXE=".exe"; else VBIN="$VENV/bin"; EXE=""; fi
venv_broken() { [ -d "$VENV" ] && [ ! -x "$VBIN/python$EXE" ]; }

find_esphome() {
  if   [ -x "$VBIN/esphome$EXE" ];         then ESPHOME="$VBIN/esphome$EXE"
  elif command -v esphome >/dev/null 2>&1; then ESPHOME="$(command -v esphome)"
  else ESPHOME=""
  fi
}
find_esphome

# On Windows, Git Bash sets MSYSTEM and puts it back into every program it
# starts ("env -u" can't remove it). The build tools see it and build nothing,
# while ESPHome still says "Successfully compiled". So on Windows, esphome is
# started by a tiny Python step that deletes MSYSTEM first.
NOMSYS='import os, subprocess, sys; os.environ.pop("MSYSTEM", None); sys.exit(subprocess.call(sys.argv[1:]))'
esp_quiet() {   # esp_quiet <args>: run esphome <args>
  if [ "$WINDOWS" = 1 ]; then "$(esphome_python)" -c "$NOMSYS" "$ESPHOME" "$@"
  else "$ESPHOME" "$@"; fi
}
esp_run() {     # esp_run <args>: show "esphome <args>", then run it
  show_cmd esphome "$@"
  [ "$WINDOWS" = 1 ] && printf '%s     (Windows: started without MSYSTEM, so the build really happens)%s\n' "$DIM" "$OFF"
  esp_quiet "$@"
  local rc=$?
  if [ $rc -ne 0 ]; then bad "That command failed (code $rc)"; fi
  return $rc
}

# The Python that ESPHome runs on (it brings pyserial and PlatformIO)
esphome_python() {
  if [ -x "$VBIN/python$EXE" ]; then echo "$VBIN/python$EXE"
  elif [ "$WINDOWS" = 1 ] && [ -x "$(dirname "$(dirname "$ESPHOME")")/python.exe" ]; then
    echo "$(dirname "$(dirname "$ESPHOME")")/python.exe"
  else echo "${PY[0]:-python}"
  fi
}

no_python_help() {
  if [ "$WINDOWS" = 1 ]; then
    [ -n "$MSYS_PY" ] && warn "Only MSYS2's Python was found ($MSYS_PY): ESPHome can't build with it"
    info "Install Python from python.org (tick 'Add python.exe to PATH')"
  else
    info "Run: sudo apt install python3 python3-venv"
  fi
}

need_esphome() {
  if [ -z "$ESPHOME" ]; then
    bad "ESPHome is not installed yet."
    info "Choose 4 (Install) first."
    return 1
  fi
}

need_secrets() {
  [ "$NAME" = neo-robot ] || return 0      # the tests do not use Wi-Fi
  if [ ! -s secrets.yaml ] || grep -q "YourWiFi" secrets.yaml; then
    bad "No Wi-Fi settings yet (secrets.yaml)."
    info "Run: ./launch.sh robot wifi"
    return 1
  fi
}

# Firmware built by PlatformIO, only if newer than every source file: the
# config and any included file.
firmware_file() {
  local f=".esphome/build/$NAME/.pioenvs/$NAME/firmware.factory.bin" src deps=("$YAML" "${YAML%.yaml}.h")
  [ "$NAME" = neo-robot ] && deps+=(neo_*.h page.js help.js drive.js studio.js secrets.yaml)
  [ -f "$f" ] || f=".esphome/build/$NAME/.pioenvs/$NAME/firmware.bin"
  [ -f "$f" ] || return 1
  for src in "${deps[@]}"; do
    [ -f "$src" ] && [ "$src" -nt "$f" ] && return 1
  done
  echo "$f"
}

# USB serial adapters only (skips Intel AMT, Bluetooth and built-in COM ports)
usb_ports() {
  "$(esphome_python)" - 2>/dev/null <<'EOF' | tr -d '\r'
from serial.tools import list_ports
for p in list_ports.comports():
    if p.vid is not None:
        print(f"{p.device}\t{p.description}")
EOF
}

# LEDs soldered so far: the led_count line of the test file
led_count() { sed -n 's/^  led_count: *"\([0-9]*\)".*/\1/p' "$NEO_YAML"; }
set_count() {   # set_count <1..24>
  if ! [[ "$1" =~ ^[0-9]+$ ]] || [ "$((10#$1))" -lt 1 ] || [ "$((10#$1))" -gt 24 ]; then
    bad "Give a number from 1 to 24"; return 1
  fi
  local n=$((10#$1))
  [ "$n" = "$(led_count)" ] && { ok "LEDs to test: $n"; return 0; }
  local tmp; tmp="$(mktemp)" || return 1
  sed "s/^  led_count: *\"[0-9]*\"/  led_count: \"$n\"/" "$NEO_YAML" > "$tmp" && cat "$tmp" > "$NEO_YAML"
  rm -f "$tmp"
  if [ "$(led_count)" = "$n" ]; then ok "LEDs to test: $n"
  else bad "Could not change led_count in $NEO_YAML"; return 1; fi
}

# Blink brightness of the white LED (GPIO4): the max_power line of both test files
blink_pct() { sed -n 's/^    max_power: *\([0-9]*\)%.*/\1/p' "$NEO_YAML"; }
set_bright() {   # set_bright <1..100>
  if ! [[ "$1" =~ ^[0-9]+$ ]] || [ "$((10#$1))" -lt 1 ] || [ "$((10#$1))" -gt 100 ]; then
    bad "Give a number from 1 to 100"; return 1
  fi
  local n=$((10#$1)) f tmp
  for f in "$NEO_YAML" blink_test.yaml; do
    grep -q "^    max_power: *$n%" "$f" && continue
    tmp="$(mktemp)" || return 1
    sed "s/^    max_power: *[0-9]*%/    max_power: $n%/" "$f" > "$tmp" && cat "$tmp" > "$f"
    rm -f "$tmp"
    grep -q "^    max_power: *$n%" "$f" || { bad "Could not change max_power in $f"; return 1; }
  done
  ok "Blink brightness: $n %"
}

# Pick the USB port: PORT=..., the only one found, or a question. Sets PICKED.
pick_port() {
  local lines=() line
  PICKED="$PORT"
  if [ -z "$PICKED" ]; then
    mapfile -t lines < <(usb_ports)
    if [ ${#lines[@]} -eq 0 ]; then
      bad "No USB board found"
      info "Is the board switched ON? J4's USB chip (U5) runs from 3.3 V: no power, no port."
      info "Is the cable in J4 (data), not J2 (charge only)? Some cables only charge."
      return 1
    elif [ ${#lines[@]} -eq 1 ]; then line="${lines[0]}"
    else
      info "Several USB boards found:"
      select line in "${lines[@]}"; do [ -n "$line" ] && break; done
      [ -n "$line" ] || return 1
    fi
    PICKED="${line%%$'\t'*}"
  fi
  ok "Using $PICKED"
}

# ---------------------------------------------------------------- Steps
do_check() {
  title "🔍 Check install"
  local problems=0 v

  printf '%s  OS: %s%s\n' "$DIM" "$(uname -sr)" "$OFF"
  if [ ${#PY[@]} -gt 0 ]; then
    ok "Python found: $("${PY[@]}" -c 'import sys; print("Python %d.%d.%d" % sys.version_info[:3], sys.executable)' 2>&1)"
  else
    bad "No usable Python 3"; no_python_help; problems=$((problems + 1))
  fi

  if venv_broken; then
    bad "The ESPHome folder ${VENV/$HOME/\~} is broken (made by another Python). Install can rebuild it"
    problems=$((problems + 1))
  elif [ -d "$VENV" ]; then ok "ESPHome folder found: ${VENV/$HOME/\~}"
  else warn "No ESPHome folder at ${VENV/$HOME/\~} (Install makes it)"; fi

  if [ -n "$ESPHOME" ]; then
    show_cmd esphome version
    v="$(esp_quiet version 2>/dev/null | sed 's/.*: //; s/.* //' | tr -d '\r')"
    if [ "$v" = "$ESPHOME_VERSION" ]; then ok "ESPHome $v (the right version)"
    else bad "ESPHome is $v, but this board needs $ESPHOME_VERSION"; problems=$((problems + 1)); fi
    if v="$("$(esphome_python)" -c 'import platformio; print(platformio.__version__)' 2>/dev/null | tr -d '\r')"; then
      ok "PlatformIO $v (builds the firmware)"
    else
      bad "PlatformIO is missing (Install adds it)"; problems=$((problems + 1))
    fi
  else
    bad "ESPHome is not installed"; problems=$((problems + 1))
  fi

  if [ "$WINDOWS" = 1 ]; then
    ok "Windows: esphome is started without MSYSTEM, so compiling works"
  elif [ "$(uname -s)" = Darwin ] || id -nG | grep -qw dialout; then ok "You may use USB ports"
  else bad "You are not in the dialout group yet (Install can fix it)"; problems=$((problems + 1)); fi

  local ports; ports="$(usb_ports)"
  if [ -n "$ports" ]; then ok "USB board found:"; printf '%s\n' "$ports" | sed 's/^/        /'
  else
    warn "No USB board plugged in (only needed for the first flash)"
    [ "$WINDOWS" = 1 ] && info "Plugged in but no COM port? Install the CH340 or CP210x driver."
  fi

  local bin; bin="$(firmware_file)"
  if [ -n "$bin" ]; then ok "Fresh firmware: $bin ($(( $(wc -c < "$bin") / 1024 )) kB)"
  else info "No fresh firmware yet (the tests build it)"; fi

  echo
  if [ $problems -eq 0 ]; then ok "Everything is ready! 🎉"
  else warn "$problems thing(s) to fix"; fi
}

do_install() {
  title "📦 Install"
  if [ ${#PY[@]} -eq 0 ]; then
    bad "No usable Python 3"
    no_python_help
    return 1
  fi
  if venv_broken; then
    warn "The ESPHome folder ${VENV/$HOME/\~} is broken: it was made by another Python."
    if ask_yes "Delete it and make a new one?"; then
      run rm -rf "$VENV" || return 1
    else
      return 1
    fi
  fi
  if [ ! -x "$VBIN/python$EXE" ]; then
    run "${PY[@]}" -m venv "$VENV" || { [ "$WINDOWS" = 1 ] || info "Try: sudo apt install python3-venv"; return 1; }
  else
    ok "ESPHome folder already there"
  fi
  run "$VBIN/python$EXE" -m pip install --upgrade pip || return 1
  run "$VBIN/python$EXE" -m pip install "esphome==$ESPHOME_VERSION" platformio || return 1
  find_esphome
  ok "ESPHome $ESPHOME_VERSION + PlatformIO installed"

  if [ "$WINDOWS" = 0 ] && [ "$(uname -s)" != Darwin ] && ! id -nG | grep -qw dialout; then
    echo
    info "To flash over USB you must be in the 'dialout' group. This needs the admin password."
    if ask_yes "Add $USER to dialout now?"; then
      run sudo usermod -aG dialout "$USER" && warn "Log out and log back in for this to work"
    fi
  fi
}

# The robot's web page: ESPHome's script + page.js, help.js, drive.js, studio.js, joined into web_page.js
web_page() {
  [ "$NAME" = neo-robot ] || return 0
  "$(esphome_python)" make_web_js.py || { bad "Could not write web_page.js"; return 1; }
}

do_config() {
  title "🧪 Check config"
  need_esphome || return 1
  need_secrets || return 1
  web_page || return 1
  local log rc
  log="$(mktemp)"
  show_cmd esphome config "$YAML"
  esp_quiet config "$YAML" > "$log" 2>&1
  rc=$?
  if [ $rc -eq 0 ]; then
    ok "The config is valid"
  else
    if grep -q 'Failed config' "$log"; then sed -n '/Failed config/,$p' "$log"
    else tail -n 25 "$log"; fi
    bad "The config has a mistake (see above)"
  fi
  rm -f "$log"
  return $rc
}

do_compile() {
  title "🛠️  Compile"
  need_esphome || return 1
  need_secrets || return 1
  info "The first time takes 5-15 minutes (PlatformIO downloads its tools). Time for a snack 🍪"
  web_page || return 1
  esp_run compile "$YAML" || return 1
  local bin; bin="$(firmware_file)"
  if [ -n "$bin" ]; then
    ok "Firmware ready: $bin ($(( $(wc -c < "$bin") / 1024 )) kB)"
  else
    bad "ESPHome said OK but made no firmware file"
    return 1
  fi
}

ensure_compiled() {
  if [ -n "$(firmware_file)" ]; then return 0; fi
  info "No fresh firmware yet, compiling first."
  do_compile
}

do_count() {
  title "🔢 How many LEDs?"
  local n="${1:-}"
  [ -n "$n" ] || read -r -p "${BOLD}${BLUE}  ❓ LEDs soldered, counted along the chain [$(led_count)]: ${OFF}" n
  set_count "${n:-$(led_count)}"
}

do_bright() {
  title "🔆 Blink brightness"
  local n="${1:-}"
  [ -n "$n" ] || read -r -p "${BOLD}${BLUE}  ❓ White LED brightness in % [$(blink_pct)]: ${OFF}" n
  set_bright "${n:-$(blink_pct)}" || return 1
  info "Flash again (neo or blink) to see it."
}

do_usb() {
  title "🔌 Flash over USB"
  need_esphome || return 1
  ensure_compiled || return 1

  echo
  printf '%s  Through J4, the data USB-C (U5 soldered):%s\n' "$BOLD$WHITE" "$OFF"
  printf '%s   1. 🔌 ESP32-CAM on the board, USB cable in J4%s\n' "$YELLOW" "$OFF"
  printf '%s   2. 🔘 Switch OFF, hold BOOT (SW1), switch ON, let go of BOOT%s\n' "$YELLOW" "$OFF"
  printf '%s      (push button SW2 instead of the slide switch: keep it pressed all the time)%s\n' "$DIM" "$OFF"
  printf '%s  Or on an ESP32-CAM-MB programmer:%s\n' "$BOLD$WHITE" "$OFF"
  printf '%s   Take the ESP32-CAM off the robot board, put it on the programmer%s\n' "$YELLOW" "$OFF"
  read -r -p "${DIM}  Press Enter when ready...${OFF}" _

  pick_port || return 1
  esp_run upload "$YAML" --device "$PICKED" || {
    info "\"Connecting...\" and then an error? Do step 2 again (OFF, hold BOOT, ON, let go)."
    return 1
  }
  ok "Flashed! 🎉"
  printf '%s   Now switch OFF and ON again, without BOOT.%s\n' "$YELLOW$BOLD" "$OFF"
}

do_logs() {
  title "📜 Watch the test steps"
  need_esphome || return 1
  info "The board must be switched ON. Press Ctrl+C to stop."
  pick_port || return 1
  esp_run logs "$YAML" --device "$PICKED"
}

show_expected() {
  local names=(D11 D12 D13 D17 D18 D19 D8 D9 D10 D14 D15 D16 D20 D21 D22 D26 D27 D28 D23 D24 D25 D29 D30 D31)
  local rings=("Front left" "Front right" "Rear right" "Rear left")
  local pos=(centre left front right rear underneath  underneath right rear left front centre
             centre left front right rear underneath  underneath right rear left front centre)
  local cols=("red" "green" "blue" "yellow" "pink") tint=("$RED" "$GREEN" "$BLUE" "$YELLOW" "$MAGENTA") i n
  n="$(led_count)"
  printf '\n%s  The white LED on the ESP32-CAM blinks all the time (%s %% brightness): the program runs.%s\n' "$BOLD$WHITE" "$(blink_pct)" "$OFF"
  printf '%s  No blink: the program does not run. Switch OFF and ON without BOOT, then check 3.3 V on C10 +.%s\n' "$YELLOW" "$OFF"
  printf '\n%s  The NeoPixels repeat this for ever:%s\n' "$BOLD$WHITE" "$OFF"
  printf '   1. LEDs come on one by one, dim white\n   2. all red, then all green, then all blue\n   3. each LED its own colour:\n'
  for (( i = 0; i < n; i++ )); do
    [ $((i % 6)) -eq 0 ] && printf '      %s%s ring%s\n' "$BOLD" "${rings[i / 6]}" "$OFF"
    printf '        LED %-2d  %-4s %-11s %s%s%s\n' $((i + 1)) "${names[i]}" "${pos[i]}" "${tint[i % 5]}" "${cols[i % 5]}" "$OFF"
  done
  printf '      %sSeen from above, camera at the front. "underneath" = bottom side of the board.%s\n' "$DIM" "$OFF"
  printf '\n%s  Dark from one LED to the end: the chain stops there (or that LED is not soldered yet).%s\n' "$YELLOW" "$OFF"
  printf '%s  A dark LED: check it, and pad 2 (DOUT) of the LED just before it in this list.%s\n' "$YELLOW" "$OFF"
  printf '%s  White LED blinks but no NeoPixel at all: R14, D11, and VSYS on D11 pad 1. An LED gets hot: switch OFF, it is rotated.%s\n\n' "$YELLOW" "$OFF"
}

do_neo() {   # do_neo [number of LEDs]
  title "🌈 NeoPixel test + blink"
  use_test neo
  if [ -z "$ESPHOME" ] || venv_broken; then do_install || return 1; fi
  do_count "${1:-}" || return 1
  do_usb || return 1
  show_expected
  if ask_yes "Watch the steps here too? (needs U5 and the cable in J4, board ON)"; then do_logs; fi
}

do_blink() {
  title "💡 Blink test (GPIO4)"
  use_test blink
  if [ -z "$ESPHOME" ] || venv_broken; then do_install || return 1; fi
  do_usb || return 1
  printf '\n%s  The white LED on the ESP32-CAM module: 1 s on, 1 s off, for ever (%s %% brightness).%s\n' "$BOLD$WHITE" "$(blink_pct)" "$OFF"
  printf '   Blinks:       the ESP32-CAM runs. GPIO12 (NeoPixel data) follows: with a multimeter,\n'
  printf '                 look for 0 V / 3.3 V on both ends of R14 and on D11 pad 4.\n'
  printf '   Stays dark:   3.3 V on C10 +? Switched OFF and ON again without BOOT?\n\n'
  if ask_yes "Watch the steps here too? (needs U5 and the cable in J4, board ON)"; then do_logs; fi
}

# ---------------------------------------------------------------- Other board tests
# One program (board_test.yaml) holds them all. The PC sends a letter over USB (J4),
# board_test.py shows what the board answers.
BOARD_PORT=""
board_say() {   # board_say <letter>: 0 pass, 1 fail, 2 a person must judge, 3+ no usable answer
  local rc
  if [ -z "$BOARD_PORT" ]; then pick_port || return 4; BOARD_PORT="$PICKED"; fi
  "$(esphome_python)" -u board_test.py "$BOARD_PORT" "$1"
  rc=$?
  case $rc in
    0|1|2) ;;
    3) bad "The board does not answer on $BOARD_PORT"
       info "Is the board test on it? Flash it first: ./launch.sh board flash (entry 7 of the Tests menu)."
       info "After flashing, switch OFF and ON again without BOOT." ;;
    4) bad "Can't open $BOARD_PORT"
       info "Is the board ON, the cable in J4, and no other program using the port?"
       BOARD_PORT="" ;;
    5) bad "The board restarted during the test: its supply dropped, or there is a short"
       info "Try again on a charged battery, and unplug what this test drives." ;;
    *) bad "Test stopped" ;;
  esac
  return $rc
}

# name|letters|title|what to look for
BOARD_TESTS=(
  "scan|s|🔎 Chips on the I2C bus|"
  "levels|l|🔋 Voltages and light sensor|"
  "buzzer|z|🔔 Buzzer|Did you hear 3 notes?"
  "buttons|b|🔘 USER buttons and bumpers|"
  "motors|1 2 3 4|⚙️  Motors, one by one|Did that wheel, and only that one, turn both ways?"
  "eyes|e|👀 OLED eyes|Did both screens light up fully, left then right?"
  "tof|f|📏 VL53L0X distance sensor (J23)|"
  "sonar|d|🦇 HC-SR04P distance sensor (J24)|"
  "imu|i|🧭 Motion sensor GY-521 (J12)|"
  "servos|v|🦾 Servos M1 (J20) and M2 (J19)|Did both servos move?"
  "camera|c|📷 Camera|"
  "pixels|n|🌈 All 24 NeoPixels|Did all 24 light up, with the right colours?"
)
BOARD_RESULT=""

board_test() {   # board_test <name> [motor number]: sets BOARD_RESULT to pass, fail or none
  local t name keys text ask k rc
  BOARD_RESULT="none"
  for t in "${BOARD_TESTS[@]}"; do
    IFS='|' read -r name keys text ask <<< "$t"
    [ "$name" = "$1" ] && break
    name=""
  done
  if [ -z "$name" ]; then
    bad "Unknown board test: $1"
    info "Tests: $(printf '%s ' "${BOARD_TESTS[@]%%|*}")"
    return 1
  fi
  if [ "$name" = motors ] && [ -n "${2:-}" ]; then
    [[ "$2" =~ ^[1-4]$ ]] || { bad "Motor 1 to 4: 1 front left, 2 front right, 3 rear left, 4 rear right"; return 1; }
    keys="$2"
  fi
  title "$text"
  case "$name" in
    motors) warn "Wheels off the table! Each motor turns 2 s one way, then 2 s the other." ;;
    servos) warn "Keep fingers and wires away from the servo arms." ;;
    tof|sonar) info "Only one of the two distance sensors is fitted: skip the other one." ;;
  esac
  case "$name" in motors|servos) read -r -p "${DIM}  Press Enter when ready...${OFF}" _ ;; esac
  BOARD_RESULT="pass"
  for k in $keys; do
    board_say "$k"; rc=$?
    case $rc in
      0) ok "PASS" ;;
      1) bad "FAIL"; BOARD_RESULT="fail" ;;
      2) if ask_yes "$ask"; then ok "PASS"; else bad "FAIL"; BOARD_RESULT="fail"; fi ;;
      5) BOARD_RESULT="fail"; return 1 ;;
      *) BOARD_RESULT="none"; return 1 ;;
    esac
  done
  [ "$BOARD_RESULT" = pass ]
}

board_flash() {
  use_test board
  do_usb || return 1
  BOARD_PORT=""
  info "Then pick a test. They need the cable in J4 and the board ON."
}

board_ready() {   # is the board test on the board? If not, flash it
  use_test board
  info "USB cable in J4, board ON (push button SW2: keep it pressed)."
  read -r -p "${DIM}  Press Enter when ready...${OFF}" _
  BOARD_PORT=""
  if pick_port; then
    BOARD_PORT="$PICKED"
    if board_say h >/dev/null 2>&1; then ok "The board test is running"; return 0; fi
  fi
  info "The board test is not running yet: flashing it now."
  do_usb || return 1
  read -r -p "${BOLD}${YELLOW}  Switch OFF, then ON again without BOOT. Then press Enter...${OFF}" _
  sleep 2
  BOARD_PORT=""
  board_say h || return 1
  ok "The board test is running"
}

board_tour() {
  title "🧰 All the board tests"
  local t name keys text ask a results=()
  board_ready || return 1
  for t in "${BOARD_TESTS[@]}"; do
    IFS='|' read -r name keys text ask <<< "$t"
    read -r -p "${BOLD}${BLUE}  $text: Enter = test, s = skip, q = stop: ${OFF}" a || break
    case "$a" in
      q|Q) break ;;
      s|S) results+=("➖ $name (skipped)"); continue ;;
    esac
    board_test "$name"
    case "$BOARD_RESULT" in
      pass) results+=("✅ $name") ;;
      fail) results+=("❌ $name") ;;
      *)    results+=("❓ $name (no answer)") ;;
    esac
  done
  title "📋 Result"
  for t in "${results[@]}"; do printf '     %s\n' "$t"; done
  echo
}

board_menu() {   # every test is here
  local c i t name keys text ask first=8
  while true; do
    title "🧰 Tests"
    printf '  %s 1%s  🚀 ALL TESTS (flash if needed, then every test in turn)\n\n' "$RED$BOLD" "$OFF"
    printf '  %sLEDs only: small programs that also work without U5 (%s LEDs, blink %s %%)%s\n' "$DIM" "$(led_count)" "$(blink_pct)" "$OFF"
    printf '  %s 2%s  🌈 NeoPixel test + GPIO4 blink\n' "$YELLOW$BOLD" "$OFF"
    printf '  %s 3%s  🎆 ALL 24 NeoPixels + GPIO4 blink\n' "$YELLOW$BOLD" "$OFF"
    printf '  %s 4%s  💡 Blink only (GPIO4, and GPIO12 for the multimeter)\n' "$YELLOW$BOLD" "$OFF"
    printf '  %s 5%s  🔢 How many LEDs are soldered?\n' "$YELLOW$BOLD" "$OFF"
    printf '  %s 6%s  🔆 Blink brightness\n\n' "$YELLOW$BOLD" "$OFF"
    printf '  %sOne test at a time (flash the board test once, with 7)%s\n' "$DIM" "$OFF"
    printf '  %s 7%s  🔌 Flash the board test\n' "$GREEN$BOLD" "$OFF"
    i=$first
    for t in "${BOARD_TESTS[@]}"; do
      IFS='|' read -r name keys text ask <<< "$t"
      printf '  %s%2d%s  %s\n' "$CYAN$BOLD" "$i" "$OFF" "$text"
      i=$((i + 1))
    done
    printf '\n  %s 0%s  ↩️  Back\n\n' "$WHITE$BOLD" "$OFF"
    read -r -p "${BOLD}  Pick a number: ${OFF}" c || return 0
    case "$c" in
      0|q|Q) return 0 ;;
      1) board_tour ;;  2) do_neo ;;    3) do_neo 24 ;;
      4) do_blink ;;    5) do_count ;;  6) do_bright ;;
      7) board_flash ;;
      *) if [[ "$c" =~ ^[0-9]{1,2}$ ]] && [ "$((10#$c))" -ge "$first" ] && [ "$((10#$c))" -lt "$i" ]; then
           board_test "$(printf '%s' "${BOARD_TESTS[$((10#$c - first))]}" | cut -d'|' -f1)"
         else bad "Pick a number from the list"; fi ;;
    esac
    pause
  done
}

do_board() {   # do_board [flash|tour|<test>] [motor number]
  local before="${YAML%_test.yaml}" rc
  if [ -z "$ESPHOME" ] || venv_broken; then do_install || return 1; fi
  use_test board
  case "${1:-}" in
    "")    board_menu ;;
    flash) board_flash ;;
    tour)  board_tour ;;
    *)     board_test "$1" "${2:-}" ;;
  esac
  rc=$?
  use_test "$before"
  return $rc
}

# ---------------------------------------------------------------- The robot firmware
do_wifi() {
  title "📶 Set Wi-Fi"
  if need_secrets >/dev/null && ! ask_yes "Wi-Fi is already set. Change it?"; then return 0; fi
  info "The ESP32 only works on 2.4 GHz Wi-Fi (not 5 GHz)."
  local ssid pass
  read -r -p "${BOLD}${BLUE}  📶 Wi-Fi name: ${OFF}" ssid
  read -r -s -p "${BOLD}${BLUE}  🔑 Wi-Fi password (hidden): ${OFF}" pass; echo
  if [ -z "$ssid" ]; then bad "The name can't be empty"; return 1; fi
  ssid="${ssid//\\/\\\\}"; ssid="${ssid//\"/\\\"}"
  pass="${pass//\\/\\\\}"; pass="${pass//\"/\\\"}"
  printf 'wifi_ssid: "%s"\nwifi_password: "%s"\n' "$ssid" "$pass" > secrets.yaml
  chmod 600 secrets.yaml 2>/dev/null
  ok "Wi-Fi saved in secrets.yaml (git ignores this file)"
}

ask_robot() {
  local a
  read -r -p "${BOLD}${BLUE}  ❓ Robot address [$ROBOT]: ${OFF}" a
  [ -n "$a" ] && ROBOT="$a"
}

do_ota() {
  title "📡 Update over Wi-Fi"
  need_esphome || return 1
  ensure_compiled || return 1
  ask_robot
  info "Wheels off the table: the robot stops and restarts."
  esp_run upload "$YAML" --device "$ROBOT" || return 1
  ok "Robot updated! 🎉"
}

do_robot_logs() {
  title "📜 Watch the robot's messages"
  need_esphome || return 1
  if ask_yes "Over Wi-Fi? (no = USB cable in J4)"; then
    ask_robot
    info "Press Ctrl+C to stop."
    esp_run logs "$YAML" --device "$ROBOT"
  else
    info "Press Ctrl+C to stop."
    pick_port && esp_run logs "$YAML" --device "$PICKED"
  fi
}

open_url() {
  if   [ "$WINDOWS" = 1 ];                  then run cmd.exe //c start "" "$1"
  elif command -v xdg-open >/dev/null 2>&1; then run xdg-open "$1"
  elif command -v open >/dev/null 2>&1;     then run open "$1"
  else info "Open this in your browser: $1"
  fi
}
do_open() {
  title "🌐 Open the robot's web page"
  ask_robot
  open_url "http://$ROBOT/"
  info "Not found? The address is on the robot's screens when \"Eyes\" is off, and in the messages over USB."
}

urlenc() {   # percent-encode for a URL (spaces, emoji ...)
  "$(esphome_python)" -c 'import sys, urllib.parse; print(urllib.parse.quote(sys.stdin.buffer.read(), safe=""))' <<< "$1" 2>/dev/null \
    | tr -d '\r' | sed 's/%0A$//'
}
do_demo() {
  title "🎮 Demo"
  command -v curl >/dev/null 2>&1 || { bad "curl is needed"; return 1; }
  ask_robot
  local modes=("Off" "Explorer 🤖" "Moth 🦋" "Guard dog 🚨" "Follow 👋" "Keep distance 📏" "Turtle 🐢" "Sumo 🥊" "Simon 🎵" "Theremin 🎶" "Dance 💃"
               "Line follower 🛣️" "Colour cards 🎨" "Maze 🧩" "Colour hunt 🎯" "Card coder 🃏" "Jedi 🖐️") m
  select m in "${modes[@]}"; do [ -n "$m" ] && break; done
  [ -n "${m:-}" ] || return 1
  if curl -s -f -m 5 -X POST -d "" "http://$ROBOT/select/Demo%20mode/set?option=$(urlenc "$m")" >/dev/null; then ok "Demo: $m"
  else bad "No answer from $ROBOT"; return 1; fi
}

robot_first() {   # everything for the first time
  title "🤖 Robot firmware"
  if [ -z "$ESPHOME" ] || venv_broken; then do_install || return 1; fi
  need_secrets >/dev/null || do_wifi || return 1
  do_config && do_usb || return 1
  printf '\n%s  What you should see:%s\n' "$BOLD$WHITE" "$OFF"
  printf '   1. Four notes, the rings show the battery, then breathe\n'
  printf '   2. The eyes open (if the OLEDs are fitted)\n'
  printf '   3. Ring centres: blue = looking for Wi-Fi, green = connected\n\n'
  info "Then: ./launch.sh robot open. First set up the wheels: group \"Wheel setup\" on the page."
}

robot_menu() {
  local c
  while true; do
    title "🤖 Robot firmware"
    printf '  %s1%s  🚀 First time: Wi-Fi, compile, flash over USB\n\n' "$RED$BOLD" "$OFF"
    printf '  %s2%s  📡 Update over Wi-Fi\n' "$CYAN$BOLD" "$OFF"
    printf '  %s3%s  🌐 Open the web page\n' "$YELLOW$BOLD" "$OFF"
    printf '  %s4%s  🎮 Start a demo\n' "$GREEN$BOLD" "$OFF"
    printf '  %s5%s  📜 Watch the messages\n\n' "$GREEN$BOLD" "$OFF"
    printf '  %s6%s  📶 Set Wi-Fi\n' "$YELLOW$BOLD" "$OFF"
    printf '  %s7%s  🧪 Check config\n' "$BLUE$BOLD" "$OFF"
    printf '  %s8%s  🛠️  Compile\n' "$MAGENTA$BOLD" "$OFF"
    printf '  %s9%s  🔌 Flash over USB\n\n' "$RED$BOLD" "$OFF"
    printf '  %s0%s  ↩️  Back\n\n' "$WHITE$BOLD" "$OFF"
    read -r -p "${BOLD}  Pick a number: ${OFF}" c || return 0
    case "$c" in
      0|q|Q) return 0 ;;
      1) robot_first ;; 2) do_ota ;;    3) do_open ;; 4) do_demo ;; 5) do_robot_logs ;;
      6) do_wifi ;;     7) do_config ;; 8) do_compile ;; 9) do_usb ;;
      *) bad "Pick a number from the list" ;;
    esac
    pause
  done
}

do_robot() {   # do_robot [step]
  local before="${YAML%_test.yaml}" rc
  use_test robot
  case "${1:-}" in
    "")      robot_first ;;
    menu)    robot_menu ;;
    wifi)    do_wifi ;;
    config)  do_config ;;
    compile) do_compile ;;
    usb|flash) do_usb ;;
    ota|update) do_ota ;;
    logs)    do_robot_logs ;;
    open|web) do_open ;;
    demo)    do_demo ;;
    clean)   do_clean ;;
    *) bad "Unknown step: robot $1"; info "Steps: wifi config compile usb ota logs open demo clean"; use_test "$before"; return 1 ;;
  esac
  rc=$?
  use_test "$before"
  return $rc
}

do_clean() {
  title "🧹 Clean"
  need_esphome || return 1
  if ask_yes "Delete the build files? (the next compile will be slow)"; then
    local t before="${YAML%_test.yaml}"
    for t in neo blink board robot; do
      use_test "$t"
      [ -d ".esphome/build/$NAME" ] && esp_run clean "$YAML"
    done
    use_test "$before"
    ok "All clean ✨"
  fi
}

do_help() {
  printf 'Usage: %s [step]\n\n' "$0"
  printf 'Steps: robot [step]  neo [LEDs]  all  blink  tests  board [test]  count [LEDs]  bright [%%]  check install config compile usb logs clean\n'
  printf 'Without a step, a menu is shown. Set PORT to pick the USB port, for example PORT=COM5.\n'
}

# ---------------------------------------------------------------- Menu
banner() {
  local text="4WD ROBOT NEO" cols=("$RED" "$YELLOW" "$GREEN" "$CYAN" "$BLUE" "$MAGENTA") i out=""
  for (( i = 0; i < ${#text}; i++ )); do
    out+="${cols[i % 6]}${text:i:1}"
  done
  printf '\n  🤖  %s%s%s  🤖\n' "$BOLD" "$out" "$OFF"
  printf '%s  ESPHome %s · %s LEDs soldered · blink %s %%%s\n' "$DIM" "$ESPHOME_VERSION" "$(led_count)" "$(blink_pct)" "$OFF"
}

menu() {
  while true; do
    banner
    printf '\n'
    printf '  %s 1%s  🧰 Tests (LEDs, motors, buttons, eyes, sensors...)\n' "$RED$BOLD" "$OFF"
    printf '  %s 2%s  🤖 Robot firmware (drive it from your phone, demos, eyes, camera)\n\n' "$GREEN$BOLD" "$OFF"
    printf '  %s 3%s  🔍 Check install\n'      "$CYAN$BOLD"    "$OFF"
    printf '  %s 4%s  📦 Install\n'            "$GREEN$BOLD"   "$OFF"
    printf '  %s 5%s  🧹 Clean the build files\n' "$MAGENTA$BOLD" "$OFF"
    printf '  %s 0%s  👋 Quit\n\n'             "$WHITE$BOLD"   "$OFF"
    local c
    read -r -p "${BOLD}  Pick a number: ${OFF}" c || exit 0
    case "$c" in
      1) do_board; continue ;;
      2) do_robot menu; continue ;;
      3) do_check ;;   4) do_install ;;  5) do_clean ;;
      0|q|Q) printf '\n  👋 Bye!\n\n'; exit 0 ;;
      *) bad "Pick a number from the list" ;;
    esac
    pause
  done
}

case "${1:-}" in
  "")      menu ;;
  robot)   do_robot "${2:-}" ;;
  neo)     do_neo "${2:-}" ;;
  all)     do_neo 24 ;;
  blink)   do_blink ;;
  count)   do_count "${2:-}" ;;
  tests)   do_board tour ;;
  board)   do_board "${2:-}" "${3:-}" ;;
  bright)  do_bright "${2:-}" ;;
  check)   do_check ;;
  install) do_install ;;
  config)  do_config ;;
  compile) do_compile ;;
  usb|flash) do_usb ;;
  logs)    do_logs ;;
  clean)   do_clean ;;
  help|-h|--help) do_help ;;
  *) bad "Unknown step: $1"; do_help; exit 1 ;;
esac

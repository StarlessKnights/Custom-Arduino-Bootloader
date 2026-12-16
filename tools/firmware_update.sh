#!/bin/sh
# Build, flash, validate and boot user firmware via the bootloader.

PORT="/dev/cu.usbmodemB43A45371C482"
BAUD="9600"
PYOCD="$HOME/.venvs/pyocd314/bin/pyocd"
TARGET="r7fa4m1ab"
APP_ADDR="0x10000"
IMAGE=".pio/build/user_firmware/firmware.bin"
TOTAL_STEPS=9
BOOTLOADER_ENV="uno_r4_wifi"
ENTER_UPDATE=0

usage() {
  printf 'Usage: %s [-u|--enter-update-mode] [-h|--help]\n' "$0" >&2
  printf '  -u, --enter-update-mode  put the board into update mode first\n' >&2
  printf '                           (pio run -e %s -t enter_update_mode)\n' "$BOOTLOADER_ENV" >&2
}

while [ $# -gt 0 ]; do
  case "$1" in
    -u|--enter-update-mode) ENTER_UPDATE=1 ;;
    -h|--help) usage; exit 0 ;;
    *) usage; printf 'unknown option: %s\n' "$1" >&2; exit 2 ;;
  esac
  shift
done
[ "$ENTER_UPDATE" -eq 1 ] && TOTAL_STEPS=$((TOTAL_STEPS + 1))

# ---------- styling ----------
if [ -t 2 ] && [ -z "${NO_COLOR:-}" ]; then
  BOLD=$(printf '\033[1m');  DIM=$(printf '\033[2m');   RST=$(printf '\033[0m')
  RED=$(printf '\033[31m');  GREEN=$(printf '\033[32m'); YELLOW=$(printf '\033[33m')
  CYAN=$(printf '\033[36m'); MAGENTA=$(printf '\033[35m')
else
  BOLD=; DIM=; RST=; RED=; GREEN=; YELLOW=; CYAN=; MAGENTA=
fi

STEP=0
START=$(date +%s)

banner() {
  printf '\n%s╭──────────────────────────────────────╮%s\n' "$CYAN" "$RST" >&2
  printf '%s│%s  %s⚡ Firmware Update%s                   %s│%s\n' "$CYAN" "$RST" "$BOLD" "$RST" "$CYAN" "$RST" >&2
  printf '%s╰──────────────────────────────────────╯%s\n\n' "$CYAN" "$RST" >&2
}

step() {
  STEP=$((STEP + 1))
  printf '%s[%d/%d]%s %s%s%s\n' "$MAGENTA" "$STEP" "$TOTAL_STEPS" "$RST" "$BOLD" "$*" "$RST" >&2
}
info() { printf '      %s%s%s\n' "$DIM" "$*" "$RST" >&2; }
ok()   { printf '      %s✔%s %s\n' "$GREEN" "$RST" "$*" >&2; }
warn() { printf '      %s!%s %s\n' "$YELLOW" "$RST" "$*" >&2; }
die()  { printf '\n%s✘ ERROR:%s %s\n' "$RED$BOLD" "$RST" "$*" >&2; exit 1; }

cleanup() { exec 3>&- 2>/dev/null; }
trap cleanup EXIT

# ---------- serial helpers ----------
CR=$(printf '\r')

send() { printf '%s\n' "$1" >&3; }

receive() {
  IFS= read -r response <&3 || return 1
  response=${response%"$CR"}
}

receive_ok() {
  while receive; do
    [ "$response" = "OK" ] && return 0
  done
  return 1
}

expect_ok() {
  receive || die "no response from board (timed out)"
  [ "$response" = "OK" ] || die "unexpected response from board: ${response:-<empty>}"
}

ping() {
  send "cm ping"
  expect_ok
}

# ---------- run ----------
banner

# 1. Build
step "Building firmware"
pio run -e user_firmware -t clean >/dev/null 2>&1 || warn "clean step failed, continuing"
build_output=$(pio run -e user_firmware 2>&1)
build_status=$?
printf '%s\n' "$build_output" | sed "s/^/      ${DIM}/; s/\$/${RST}/"
[ "$build_status" -eq 0 ] || die "build failed (exit $build_status)"
ok "build succeeded"

validation_cmd=$(printf '%s\n' "$build_output" |
  sed -n 's/^[[:space:]]*\(cm validate .*\)$/\1/p' |
  tail -n 1)
[ -n "$validation_cmd" ] || die "failed to capture firmware validation command"
info "validation: $validation_cmd"

# Optional: enter update mode
if [ "$ENTER_UPDATE" -eq 1 ]; then
  step "Entering update mode"
  pio run -e "$BOOTLOADER_ENV" -t enter_update_mode >/dev/null 2>&1 \
    || die "enter_update_mode failed (is the debugger connected?)"
  ok "update request sent, board reset"
  # USB CDC re-enumerates after reset; wait for the port to come back
  waited=0
  while [ ! -e "$PORT" ] && [ "$waited" -lt 10 ]; do
    sleep 1
    waited=$((waited + 1))
  done
  sleep 1
fi

# 2. Open serial port
step "Opening ${CYAN}$PORT${RST}${BOLD} @ $BAUD baud"
[ -e "$PORT" ] || die "serial port not found: $PORT"
exec 3<> "$PORT" || die "failed to open $PORT"
# Configure while fd 3 is held open so the settings (esp. the 1s read timeout) persist.
stty -f "$PORT" "$BAUD" raw -echo -echoe -echok min 0 time 10 || die "failed to configure $PORT"
ok "port open"

# 3. Check update mode
step "Checking board is in update mode"
attempt=0
while [ "$attempt" -lt 3 ]; do
  attempt=$((attempt + 1))
  send "cm ping"
  if receive_ok; then
    break
  fi
  warn "no response (attempt $attempt/3)"
done
[ "${response:-}" = "OK" ] || die "board is not responding — is it in update mode?"
ok "board is ready to receive firmware"

# 4. Disable interrupts
step "Disabling interrupts on board"
send "cm disable_interrupts"
expect_ok
ping
ok "interrupts disabled"

# 5. Flash
step "Flashing firmware to ${CYAN}$APP_ADDR${RST}"
"$PYOCD" flash -t "$TARGET" --erase sector "$IMAGE@$APP_ADDR" || die "pyocd flash failed"
ok "flash complete"

# 6. Wait for restart
step "Waiting for board startup"
sleep 2
send "cm ping"
receive_ok || die "board did not respond after flashing"
ok "board is back"

# 7. Validate
step "Validating firmware"
send "$validation_cmd"
expect_ok
ok "image validated"
ping

# 8. Boot
step "Booting firmware"
send "cm boot"
ok "boot command sent"

# 9. Done
step "Done"
elapsed=$(( $(date +%s) - START ))
printf '\n%s✔ Firmware update complete%s %s(%ds)%s\n\n' "$GREEN$BOLD" "$RST" "$DIM" "$elapsed" "$RST" >&2

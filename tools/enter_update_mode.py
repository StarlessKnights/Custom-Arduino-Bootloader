# PlatformIO extra script: adds `pio run -e uno_r4_wifi -t enter_update_mode`.
# Writes the update-request magic to a fixed RAM word over SWD
# and resets; the bootloader then sets the EEPROM boot flag itself.
import os, subprocess
Import("env")

MAGIC = 0xB007F1A9
ADDR = 0x20004000  # must match include/update_request.hpp; survives reset
PYOCD = os.path.expanduser("~/.venvs/pyocd314/bin/pyocd")
TARGET = "r7fa4m1ab"

def enter_update_mode(source, target, env):
    cmd = [PYOCD, "commander", "-t", TARGET,
           "-c", f"write32 0x{ADDR:X} 0x{MAGIC:X}",
           # don't leave halt-on-reset (DEMCR.VC_CORERESET) behind, or the next
           # reset (e.g. the button) halts the core and Serial freezes
           "-c", "write32 0xE000EDFC 0",
           "-c", "reset",
           # release the debugger: clear C_DEBUGEN/C_HALT (DBGKEY 0xA05F)
           "-c", "write32 0xE000EDF0 0xA05F0000"]
    print("+", " ".join(cmd))
    if subprocess.run(cmd).returncode:
        env.Exit(1)

env.AddCustomTarget(
    name="enter_update_mode",
    dependencies="$PROG_PATH",
    actions=[enter_update_mode],
    title="Enter update mode",
    description="Write update request into RAM over SWD and reset",
)

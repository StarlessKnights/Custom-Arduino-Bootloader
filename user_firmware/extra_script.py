Import("env")

# The renesas-ra platform's _bare.py unconditionally adds --specs=nosys.specs and
# LIBS=[c, gcc, m, stdc++]. Also, PIO routes -nostdlib/-nostartfiles from build_flags
# to CCFLAGS only. Fix up the link step here.
env.Replace(LIBS=[])
env.Append(LINKFLAGS=["-nostdlib", "-nostartfiles"])

flags = [f for f in env["LINKFLAGS"] if f != "--specs=nosys.specs"]

env.Replace(LINKFLAGS=flags)


# Print the bootloader command that validates this exact image after flashing it
# at APP_ADDR. Runs on every `pio run`; `pio run -e user_firmware -t validate_cmd`
# reprints it without rebuilding.
import os, zlib

APP_ADDR = 0x10000


def validate_command(env):
    path = os.path.join(env.subst("$BUILD_DIR"), env.subst("${PROGNAME}.bin"))
    with open(path, "rb") as f:
        data = f.read()
    return "cm validate %X %X %08X" % (APP_ADDR, len(data), zlib.crc32(data) & 0xFFFFFFFF)


def print_validate_command(source, target, env):
    print("\n>>> after flashing, send to the bootloader:\n    " + validate_command(env) + "\n")


# on the buildprog alias so it prints even when nothing needed rebuilding
env.AddPostAction("buildprog", print_validate_command)

env.AddCustomTarget(
    name="validate_cmd",
    dependencies="$BUILD_DIR/${PROGNAME}.bin",
    actions=[print_validate_command],
    title="Validate command",
    description="Print the `cm validate` line for the current firmware.bin",
)

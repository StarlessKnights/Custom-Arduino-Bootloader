Import("env")

# The renesas-ra platform's _bare.py unconditionally adds --specs=nosys.specs and
# LIBS=[c, gcc, m, stdc++]. Also, PIO routes -nostdlib/-nostartfiles from build_flags
# to CCFLAGS only. Fix up the link step here.
env.Replace(LIBS=[])
env.Append(LINKFLAGS=["-nostdlib", "-nostartfiles"])

flags = [f for f in env["LINKFLAGS"] if f != "--specs=nosys.specs"]

env.Replace(LINKFLAGS=flags)


# Sign the image: fill in the header block reserved by the linker script (see
# include/app_header.hpp in the bootloader for the layout), so the bootloader will
# accept it. Runs on every `pio run`. Needs a private key from tools/gen_signing_key.py.
import os, struct, hashlib, sys

# keep in sync with include/app_layout.hpp and app.ld
HDR_OFFSET = 0x200
HDR_SIZE = 0x100
APP_MAX_SIZE = 0x2C000
HDR_MAGIC = 0x31474953
HDR_FORMAT = 1
DEFAULT_KEY = os.path.expanduser("~/.config/arduino-bootloader/signing_key.pem")


def load_key(env):
    try:
        from cryptography.hazmat.primitives import serialization
    except ImportError:
        env.Execute("$PYTHONEXE -m pip install cryptography")
        from cryptography.hazmat.primitives import serialization

    path = os.environ.get("FIRMWARE_SIGNING_KEY", DEFAULT_KEY)
    if not os.path.exists(path):
        sys.stderr.write("\nerror: signing key not found at %s\n" % path)
        sys.stderr.write("       run tools/gen_signing_key.py (and reflash the bootloader)\n\n")
        env.Exit(1)
    with open(path, "rb") as f:
        return serialization.load_pem_private_key(f.read(), password=None), path


def sign_image(env, key, key_path):
    bin_path = os.path.join(env.subst("$BUILD_DIR"), env.subst("${PROGNAME}.bin"))
    with open(bin_path, "rb") as f:
        data = bytearray(f.read())

    if len(data) < HDR_OFFSET + HDR_SIZE or len(data) > APP_MAX_SIZE:
        sys.stderr.write("error: image size %d is out of range\n" % len(data))
        env.Exit(1)

    version = int(os.environ.get("FIRMWARE_VERSION", "0"))

    digest = hashlib.sha512(bytes(data[:HDR_OFFSET]) + bytes(data[HDR_OFFSET + HDR_SIZE:])).digest()
    signed = struct.pack("<IIII", HDR_MAGIC, HDR_FORMAT, version, len(data)) + digest
    header = signed + key.sign(signed)
    data[HDR_OFFSET:HDR_OFFSET + HDR_SIZE] = header.ljust(HDR_SIZE, b"\x00")

    with open(bin_path, "wb") as f:
        f.write(data)
    print("\n>>> signed %s (%d bytes, key %s)\n" % (os.path.basename(bin_path), len(data), key_path))


# Don't demand a key just to clean.
if not env.GetOption("clean"):
    _key, _key_path = load_key(env)

    # sign right after the .bin is (re)generated from the elf
    env.AddPostAction(
        "$BUILD_DIR/${PROGNAME}.bin",
        lambda target, source, env: sign_image(env, _key, _key_path),
    )

    # An up-to-date build does not regenerate the .bin, so sign an existing one here too.
    # Signing is deterministic, so this is a no-op unless the key or version changed.
    if os.path.exists(os.path.join(env.subst("$BUILD_DIR"), env.subst("${PROGNAME}.bin"))):
        sign_image(env, _key, _key_path)

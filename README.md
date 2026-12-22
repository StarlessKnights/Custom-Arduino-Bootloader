# Arduino UNO R4 WiFi bootloader

A custom bootloader for the Arduino UNO R4 WiFi (Renesas RA4M1, Cortex-M4). It sits after the factory Arduino DFU loader, checks a signed user image in flash, and either jumps into that image or stays in a serial update loop.

The sample application is bare metal. It has its own vector table, linker script, and C runtime startup, and it does not use the Arduino framework.

It is also my first project in embedded systems 🎉

## Memory map

The RA4M1 has 256 KB of code flash starting at `0x00000000` and 32 KB of SRAM starting at `0x20000000`. The first 16 KB of flash is reserved for the Arduino factory bootloader.

| Region | Address | Size | Role |
|---|---|---|---|
| Factory DFU loader | `0x00000000`–`0x00003FFF` | 16 KB | Ships on the board; used to flash this bootloader over USB |
| This bootloader | `0x00004000`–`0x00013FFF` | 64 KB | Verify, update-mode commands, handoff |
| User firmware | `0x00014000`–`0x0003FFFF` | 176 KB | Signed application image |
| SRAM | `0x20000000`–`0x20007FFF` | 32 KB | Shared by bootloader and application |
| Data flash / EEPROM | `0x40100000` | 8 KB | Boot flag lives in the last 4 bytes |

Layout constants are in [`include/app_layout.hpp`](include/app_layout.hpp). The application linker script is [`user_firmware/linker/app.ld`](user_firmware/linker/app.ld).

The bootloader image is currently about 51 KB, so it fits in the 64 KB slot. The Arduino linker for the `uno_r4_wifi` environment still describes flash as running to the end of the chip, so keep an eye on bootloader size until that slot is enforced in the linker script.

## Boot flow

```
reset
  -> factory Arduino loader at 0x0000
  -> this bootloader at 0x4000
       |
       +-- RAM update request set?     -> set EEPROM flag, enter update mode
       +-- EEPROM flag is update mode? -> enter update mode
       +-- app vectors invalid?        -> enter update mode
       +-- Ed25519 check fails?        -> enter update mode
       +-- otherwise                   -> hand off to app at 0x14000
```

Handoff disables interrupts and SysTick, points `VTOR` at the application vector table, loads the application's initial stack pointer, and branches to its reset handler. That sequence is in [`src/main.cpp`](src/main.cpp) and [`src/app_handoff.S`](src/app_handoff.S).

Update mode is a line-oriented serial console at 9600 baud. It does not write flash itself. The host script talks to the console, programs the application with pyOCD over SWD, then asks the bootloader to validate and boot.

## Signed image format

Each application image reserves a 256-byte header at offset `0x200`, immediately after the vector table. The layout is in [`include/app_header.hpp`](include/app_header.hpp):

| Field | Size | Meaning |
|---|---|---|
| `magic` | 4 | `0x31474953` (`"SIG1"`, little-endian) |
| `format` | 4 | Header format, currently `1` |
| `version` | 4 | Firmware version; signed, not yet used for anti-rollback |
| `length` | 4 | Total image length in bytes, including the header |
| `hash` | 64 | SHA-512 of the image with the 256-byte header block skipped |
| `signature` | 64 | Ed25519 signature over magic, format, version, length, and hash |

The bootloader compiles in a 32-byte public key from `include/signing_pubkey.hpp`. That file is generated locally and is gitignored. The matching private key stays outside the repo.

Before the signature check, the bootloader also sanity-checks the vector table: the initial stack pointer must be 4-byte aligned and inside SRAM, and the reset vector must be a Thumb address inside the application slot.

Ed25519 verification uses [Monocypher](https://monocypher.org/), vendored under [`lib/monocypher`](lib/monocypher). Verification needs more stack than the Arduino core's 1 KB main stack, so it runs on a separate 3 KB stack via [`src/call_on_stack.S`](src/call_on_stack.S).

## Requirements

- Arduino UNO R4 WiFi
- CMSIS-DAP debug probe wired to the board's SWD pins (needed to enter update mode and to flash application images)
- [PlatformIO](https://platformio.org/)
- Python 3 with the `cryptography` package
- [pyOCD](https://pyocd.io/) with the `r7fa4m1ab` target
- A POSIX shell for `tools/firmware_update.sh` (macOS or Linux)

`tools/firmware_update.sh` currently hardcodes:

- serial port `/dev/cu.usbmodemB43A45371C482`
- pyOCD at `$HOME/.venvs/pyocd314/bin/pyocd`

Edit those two values to match your machine before running the script.

## First-time setup

Generate a signing keypair. The private key is written to `~/.config/arduino-bootloader/signing_key.pem` by default, or to `$FIRMWARE_SIGNING_KEY` if that variable is set. The public key is written to `include/signing_pubkey.hpp`.

```sh
python3 tools/gen_signing_key.py
```

The script refuses to overwrite an existing private key unless you pass `--force`. After generating a new key, rebuild and reflash the bootloader so it trusts the new public key.

Build and flash the bootloader through the factory USB loader:

```sh
pio run -e uno_r4_wifi -t upload
```

Build the sample application. The post-build step signs `.pio/build/user_firmware/firmware.bin` with the private key:

```sh
pio run -e user_firmware
```

Set `FIRMWARE_VERSION` if you want a version other than `0` in the signed header.

## Updating firmware

If the board is already running an application, put it into update mode first. That writes a magic word to RAM over SWD and resets; the bootloader then stores the update flag in EEPROM:

```sh
pio run -e uno_r4_wifi -t enter_update_mode
```

Then build, flash, validate, and boot:

```sh
./tools/firmware_update.sh
```

Or do both steps together:

```sh
./tools/firmware_update.sh --enter-update-mode
```

The script:

1. Builds and signs the user firmware
2. Optionally requests update mode over SWD
3. Opens the serial port and pings the bootloader
4. Asks the bootloader to quiesce unused interrupts
5. Flashes the signed image to `0x14000` with pyOCD
6. Asks the bootloader to `validate` the image
7. Asks the bootloader to `boot`

If no valid application is present, the bootloader enters update mode on its own, so the first firmware flash can skip `--enter-update-mode`.

## Serial protocol

Commands are ASCII lines. Every command starts with `cm`. Numbers in replies are hexadecimal. Each command produces exactly one reply line:

- `OK`
- `OK <data>`
- `ERR <code> <message>`

| Command | Effect |
|---|---|
| `cm ping` | Liveness check |
| `cm info` | `ver`, application address, and max application size |
| `cm disable_interrupts` | Stop SysTick and mask NVIC IRQs except serial, `millis()`, and USB |
| `cm validate` | Verify vectors and signature of the image in flash |
| `cm boot` | Re-verify, clear the EEPROM update flag, and jump to the application |
| `cm reboot` | Reset the MCU |

`boot` is rejected unless `validate` has already succeeded in this update session. Error codes:

| Code | Meaning |
|---|---|
| 1 | Unknown command |
| 2 | Bad arguments |
| 3 | Image length out of range |
| 4 | Signature or hash check failed |
| 5 | Invalid vector table, or failed to clear the boot flag |
| 6 | `boot` issued before a successful `validate` |
| 7 | Line longer than 95 characters |

Example session:

```
cm ping
OK
cm info
OK ver=2 app=0x14000 max=0x2C000
cm validate
OK
cm boot
OK
```

## Project layout

```
include/                 Bootloader headers: layout, header format, protocol helpers
src/                     Bootloader sources, including handoff and stack-switch assembly
user_firmware/           Bare-metal sample app, linker script, and signing post-build step
lib/monocypher/          Ed25519 and SHA-512
tools/gen_signing_key.py Generate the Ed25519 keypair
tools/firmware_update.sh Build, SWD-flash, validate, and boot an application
tools/enter_update_mode.py
                         PlatformIO target that requests update mode over SWD
tools/gen_compdb.sh      Merge compile_commands.json for both PlatformIO environments
platformio.ini           Environments: uno_r4_wifi (bootloader), user_firmware (app)
```

clangd users can regenerate the compilation database with:

```sh
./tools/gen_compdb.sh
```

## Current limits

- Application images are programmed over SWD. The serial console validates and boots; it does not erase or write flash.
- Entering update mode from a running application currently requires the debug probe.
- The sample application is a silent counter loop. It does not blink an LED, print, or provide a way back into update mode.
- The signed `version` field is stored and checked as part of the header, and is not yet used to reject older images.
- There is no A/B slot. An interrupted flash can leave the application region unbootable until the next successful update.
- The serial port and pyOCD path in `tools/firmware_update.sh` are machine-specific.

## License

Monocypher is dual-licensed under 2-clause BSD and CC0; see [`lib/monocypher/LICENCE.md`](lib/monocypher/LICENCE.md). The rest of this repository does not yet declare a license.

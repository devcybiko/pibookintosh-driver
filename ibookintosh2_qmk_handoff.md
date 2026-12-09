# iBookintosh2 — QMK RP2350 migration handoff

**Date:** December 7, 2026  
**Host:** `GregsSlabtop` (macOS, Homebrew under `/opt/homebrew`)  
**Status:** RP2350 baseline firmware builds successfully. Custom keyboard migration has not started.

## 1. Objective

Migrate the existing iBookintosh2 keyboard firmware from RP2040 to Raspberry Pi Pico 2 (RP2350A), using the ARM Cortex-M33 architecture. The existing QMK installation did not support the required RP2350 target, so we selected emolitor's experimental QMK port. Preserve the existing custom keyboard functionality, including matrix scanning, MCP23017 integration, touchpad and mouse emulation, subject to inspection of the source.

## 2. Local directory layout

| Path | Purpose |
|---|---|
| `~/git/QMK-RP2040` | Original QMK installation, renamed from `~/git/QMK`; retain as a working reference. |
| `~/git/qmk_firmware` | New experimental QMK checkout, currently on `em-rp2350`. |
| `~/git/ibookintosh2` | Standalone keyboard source copied from `~/git/pibookintosh`. |
| `~/git/pibookintosh` | Original keyboard source. |

The iBookintosh2 directory was created using `cp -R pibookintosh/ ibookintosh2/` from `~/git`. Its observed contents are:

```text
config.h          keyboard.json    rules.mk
pibookintosh.c    pibookintosh.h   qmk_callbacks.c
mcp23017.c        mcp23017.h
pimouse_emu.c     pimouse_emu.h
pitouch.c         pitouch.h
keymaps/          images/          readme.md
```

The contents of these source files have not yet been inspected in this migration session. Do not assume that the internal identifiers, pin assignments or configuration have already been updated for iBookintosh2.

## 3. Completed repository setup

An initial clone of official QMK was removed and replaced with emolitor's fork. The following commands succeeded (historical record; no need to repeat):

```bash
# GregsSlabtop
cd ~/git
git clone git@github.com:emolitor/qmk_firmware.git
cd qmk_firmware
git switch --track origin/em-rp2350
git submodule update --init --recursive
```

The initial default branch was `wireless-2.0`; it was successfully switched to `em-rp2350`, tracking `origin/em-rp2350`.

- Repository: https://github.com/emolitor/qmk_firmware
- Branch: https://github.com/emolitor/qmk_firmware/tree/em-rp2350
- Related upstream discussion: https://github.com/qmk/qmk_firmware/issues/25881
- QMK version reported by the successful build: **0.28.8**.

The exact top-level Git commit was not recorded. Use `git rev-parse HEAD` to capture it for reproducibility. No source modifications to the experimental checkout were made during the documented setup.

### Submodules

All eight submodules and the nested MCUX SDK dependency cloned and checked out successfully. Retain these pinned revisions; do not update them to arbitrary latest versions.

| Path | Commit |
|---|---|
| `lib/chibios` | `61f5799251853804111656f459078bfe62f31ed6` |
| `lib/chibios-contrib` | `5a9ad82b6ba4f649cdb800e8c2bbc9be2d3ce767` |
| `lib/chibios-contrib/ext/mcux-sdk` | `102c27d7cc2aaac87c133702e7829a105e0cb433` |
| `lib/googletest` | `6910c9d9165801d8827d628cb72eb7ea9dd538c5` |
| `lib/lufa` | `549b97320d515bfca2f95c145a67bd13be968faa` |
| `lib/lvgl` | `e19410f8f8a256609da72cff549598e0df6fa4cf` |
| `lib/pico-sdk` | `d0c5cac430cc955b65efa0e899748853d9a80928` |
| `lib/printf` | `c2e3b4e10d281e7f0f694d3ecbd9f320977288cc` |
| `lib/vusb` | `819dbc1e5d5926b17e27e00ca6d3d2988adae04e` |

Notably, `.gitmodules` points `lib/chibios` to `https://github.com/chibios-upstream/chibios` (branch `master`), rather than QMK's ChibiOS fork. The Pico SDK submodule points to `https://github.com/qmk/pico-sdk.git`. Its independent RP2350 compatibility has not been established.

## 4. Verified host toolchain

| Tool | Observed version/path |
|---|---|
| QMK CLI | 1.1.8; `/opt/homebrew/bin/qmk` |
| ARM GCC | 12.3.1 (Arm GNU Toolchain 12.3.Rel1, Build arm-12.35) |
| ARM GCC executable | `/Users/greg/stack/arm-gnu-toolchain-12.3.rel1-darwin-arm64-arm-none-eabi/bin/arm-none-eabi-gcc` |
| Python | 3.15.0 |
| GNU Make | 3.81 |

All of these were present before the baseline build. No toolchain installations or upgrades were needed. Python and Make versions were initially suspected compatibility risks but did not block the baseline build. The shell startup also reports `building for: pico2 / rp2350`. Some unrelated shell initialization warnings were observed (`secrets.env`, `.cargo/env`, `pyenv`, `compdef`); they did not prevent compilation.

## 5. RP2350 support confirmed in the checkout

The following command identified native RP2350 support:

```bash
# GregsSlabtop
cd ~/git/qmk_firmware
git grep -in rp2350 -- keyboards platforms builddefs data
```

| Parameter | ARM target (selected) |
|---|---|
| Processor | `RP2350` |
| Bootloader | `rp2350` |
| Default board | `GENERIC_RP_RP2350` |
| Startup | `rp2350` |
| Linker script | `RP2350_FLASH` |
| UF2 family | `RP2350_ARM_S` |
| Example keyboard | `handwired/onekey/rp2350` |
| RTOS | ChibiOS |

The port also provides `RP2350_RISCV` and `handwired/onekey/rp2350_riscv` for Hazard3. We chose ARM to reuse the existing ARM toolchain; RISC-V was not tested.

Relevant implementation references in the local checkout:

- `keyboards/handwired/onekey/rp2350/keyboard.json`, `config.h`, `readme.md`
- `platforms/chibios/mcu_selection.mk` (RP2350 section)
- `platforms/chibios/boards/GENERIC_RP_RP2350/`
- `platforms/chibios/vendors/RP/RP2350.mk`
- `platforms/chibios/bootloaders/rp2350.c`
- `data/schemas/keyboard.jsonschema`

The port uses an embedded PICOBIN `IMAGE_DEF` rather than the RP2040 second-stage bootloader. The example also defines `RP2350_BOOTLOADER_DOUBLE_TAP_RESET`, `RP2350_BOOTLOADER_DOUBLE_TAP_RESET_LED GP25`, and a `500U` timeout; inspect whether these are appropriate for the custom hardware before adopting them.

## 6. Successful baseline build

Command executed successfully:

```bash
# GregsSlabtop
cd ~/git/qmk_firmware
make handwired/onekey/rp2350:default
```

We deliberately used Make directly from the checkout rather than relying on the QMK CLI's configured home directory.

Observed final output:

```text
Linking: .build/handwired_onekey_rp2350_default.elf                          [OK]
Creating UF2 file for deployment: .build/handwired_onekey_rp2350_default.uf2 [OK]
Copying handwired_onekey_rp2350_default.uf2 to qmk_firmware folder             [OK]
```

Artifacts:

- `~/git/qmk_firmware/handwired_onekey_rp2350_default.uf2`
- `~/git/qmk_firmware/.build/handwired_onekey_rp2350_default.elf`
- `~/git/qmk_firmware/.build/handwired_onekey_rp2350_default.uf2`

The build compiled the QMK core, ARMv8-M startup, RP2350 image definition, ChibiOS kernel, RP2350 HAL, USB HID code, and EEPROM wear leveling code. All reported build operations succeeded.

**Important limitation:** This establishes compile/link/UF2 generation success only. The baseline has not been flashed or tested on hardware. USB enumeration, actual GPIO/I2C behavior, EEPROM persistence, bootloader behavior and other runtime functionality are not validated.

## 7. Current state and immediate next step

The last instruction given to Greg was to inspect the existing keyboard configuration. It has not yet been executed in the recorded conversation.

```bash
# GregsSlabtop
cd ~/git/ibookintosh2
cat keyboard.json config.h rules.mk
```

OpenCode should inspect these files and the custom C sources before modifying anything. It can also inspect the native RP2350 example and board defaults in the experimental checkout.

### Proposed migration approach (not yet performed)

1. Inspect `keyboard.json`, `config.h`, `rules.mk`, custom matrix implementation, QMK callbacks, I2C drivers, touchpad and mouse emulation. Identify RP2040-specific assumptions and direct Pico SDK dependencies.
2. Establish a source integration strategy (copy into `keyboards/ibookintosh2` or another supported mechanism). Keep the standalone source and original RP2040 checkout intact; avoid maintaining two divergent copies without a deliberate plan.
3. Change the processor from `RP2040` to `RP2350` and bootloader from `rp2040` to `rp2350` **if those old values are present**. Use the native RP2350 board defaults unless the actual hardware requires a board override. Review any explicitly selected RP2040 board, reset macros, flash settings or low-level HAL calls.
4. Verify GPIO assignments against the actual iBookintosh2 wiring; do not blindly reuse the old pin map. Inspect I2C instance/pins, MCP23017 initialization and any direct SDK API usage. Check RP2350-specific hardware errata if relevant to the input circuitry.
5. Build the custom keyboard and address compilation failures incrementally. If installed under `keyboards/ibookintosh2` and the keymap is named `default`, the candidate command is `make ibookintosh2:default` from `~/git/qmk_firmware`. Confirm the actual target and keymap first.
6. Flash and test the baseline and custom firmware on the Pico 2. Validate USB enumeration and HID reports, matrix scanning, MCP23017 communication, touchpad and mouse emulation, and other configured features independently. Preserve a known-good UF2 for regression testing.

## 8. Checklist

- [x] Preserve original RP2040 QMK installation
- [x] Create iBookintosh2 source copy
- [x] Clone emolitor's QMK fork
- [x] Switch to `em-rp2350`
- [x] Initialize pinned submodules recursively
- [x] Verify existing host toolchain
- [x] Identify native ARM RP2350 example
- [x] Compile, link and generate baseline UF2
- [ ] Record top-level Git commit
- [ ] Inspect custom keyboard source/configuration
- [ ] Decide source integration strategy
- [ ] Migrate custom keyboard configuration and code
- [ ] Build custom RP2350 firmware
- [ ] Flash and validate hardware operation

## 9. Working conventions for OpenCode

- Greg prefers `vi` over `nano` and one step at a time for interactive troubleshooting.
- Prefix shell command blocks with `# GregsSlabtop` when commands are intended for this host.
- Prefer underscores in new filenames unless a tool's canonical filename requires otherwise.
- Avoid unnecessary upgrades or broad source changes. The baseline build works with the pinned dependencies and existing toolchain.
- Do not assume runtime success from compilation alone. Report actual test results and unresolved issues.

This handoff is based on the terminal output and discussion through the successful baseline build. The custom source, actual wiring, exact top-level Git revision, and hardware runtime behavior remain unverified. The experimental QMK port is not assumed to have complete RP2350 feature parity.

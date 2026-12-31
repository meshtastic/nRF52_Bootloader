# Contributing

Thanks for considering a contribution. This is boot-critical firmware — a
broken bootloader can leave a device needing a hardware programmer to
recover — so a few things here are stricter than a typical repo.

## Before you start

- **Read [`AGENTS.md`](./AGENTS.md) first.** It covers the board abstraction,
  the build, the vendored submodules, and a list of known gotchas. This file
  covers process; that one covers the code.
- **New board support needs real hardware.** `UF2_BOARD_ID`, VID/PID, and
  pin definitions cannot be guessed from a datasheet alone — see
  [Adding a new board](#adding-a-new-board) below.
- **This repo is [MIT-licensed](./LICENSE)** (originally Adafruit
  Industries). By contributing, you agree your changes are under the same
  license.

## Building locally

You need `arm-none-eabi-gcc` and Python 3 installed.

```sh
git submodule update --init --recursive   # lib/nrfx, lib/tinyusb, lib/uf2 — required, not vendored inline

python3 -m venv .venv && source .venv/bin/activate
pip install adafruit-nrfutil uritemplate requests intelhex setuptools

# ARM GCC 12.3.Rel1 is what CI pins (.github/workflows/githubci.yml).
# 13.3.Rel1 also compiles clean; anything newer is unverified here. See
# AGENTS.md's Gotchas section before reaching for a newer toolchain.

make BOARD=wiscore_rak4631_board all
make BOARD=wiscore_rak4631_board copy-artifact   # writes _bin/<board>/
```

Board names are the directory names under `src/boards/`. `tools/build_all.py`
builds every board and prints a pass/fail + size table — run it before
opening a PR; it's the same check CI's board matrix does per-PR, just local.

There is no lint or test suite — for a bootloader, "does it compile for
every board" (CI's job) and real hardware testing are the correctness
signals that exist.

## Adding a new board

The [README's board list](./README.md#boards-supported) says to raise an
issue for a board you'd like supported — that's still the right first step,
and [#4](https://github.com/meshtastic/nRF52_Bootloader/issues/4)
and
[#5](https://github.com/meshtastic/nRF52_Bootloader/issues/5)
are open examples. To actually submit the board yourself:

1. You need the physical hardware to test on — a bootloader that compiles
   but was never flashed is not a contribution, it's a liability.
2. Add `src/boards/<your-board>/board.h` and `board.mk`, following an
   existing board (e.g. `src/boards/wiscore_rak4631_board`) as a template.
   `board.mk` carries the BLE OTA advertising name
   (`CFLAGS += -DDEVICE_NAME='"XXXX_DFU"'`) and, for a board whose firmware
   runs on S140 7.3.0, `SD_VERSION = 7.3.0` (the default is 6.1.1).
3. `UF2_BOARD_ID` must follow the format in the
   [UF2 spec](https://github.com/microsoft/uf2#files-exposed-by-bootloaders).
   If your board has an allocated VID/PID, link to it in the PR. The
   bootloader's self-update check keys on VID/PID alone, so a board that
   reuses another board's pair will accept that board's `update-` UF2 and
   the reverse; say so in the PR if that is the case.
4. Optional `board.h` features, each off unless defined:
   - A DFU screen: `DISPLAY_PIN_SCK` plus the other `DISPLAY_PIN_*` pins and
     `DISPLAY_CONTROLLER_ST7789` or `_ST7735` for an SPI TFT, or
     `DISPLAY_PIN_SDA`/`DISPLAY_PIN_SCL` and `DISPLAY_CONTROLLER_SSD1306` or
     `_SH1106` for a 128x64 I2C OLED (`DISPLAY_I2C_ADDR` names the panel's
     address, 0x3C by default; the bootloader probes it and its sibling).
     Never both buses: `boards.h` rejects it. `DISPLAY_TITLE` is the board name on the first line and
     `BANNER_TEXT` the last line. A board whose OLED is optional still opts
     in; a missing panel only means no picture. `DISPLAY_ROTATE_180` turns
     an I2C OLED picture upside down, for a panel mounted the other way up.
   - `BUTTON_DFU_HOLD` and `BUTTON_DFU_HOLD_MS` for a board with one button
     and no usable RESET button: holding that button through boot enters
     UF2 mode, and the momentary `BUTTON_DFU`/`BUTTON_FRESET` checks are
     skipped. A host eject leaves DFU on every board, which is the only
     way out when there is no reset button. `t1000_e` and
     `mesh_tracker_x1` are the examples.
   - `DFU_INDICATOR_PINS`, a brace list of pins, for a board whose LED
     is not a PWM status LED: the bootloader drives each pin to
     `LED_STATE_ON` as plain GPIO for as long as DFU runs, and
     `board_teardown()` releases them before the application starts.
     `mesh_tracker_x1` lists its three RGB pins, which shows white.
   - `UART_DFU_RX_PIN` and `UART_DFU_TX_PIN`, for serial DFU on a hardware
     UART next to USB. Pick pins with no other device driving them.
     `heltec_t114` is the example.
   - Without `BUTTON_DFU_HOLD`, a `BUTTON_DFU` held through reset enters
     BLE OTA mode, never UF2 mode. `BUTTON_PULL` must match the board's
     wiring or the button reads as never (or always) pressed.
5. Confirm `make BOARD=<your-board> all` succeeds and the resulting UF2
   actually boots the board correctly, not just compiles.
6. Add the board to the [README's board table](./README.md#boards-supported)
   and [BLE advertising names table](./README.md#ble-advertising-names), to
   the board dropdown in `.github/ISSUE_TEMPLATE/bug_report.yml`, and to the
   unreleased section of `changelog.md`.
7. Name in the PR the Meshtastic firmware target (the PlatformIO env) that
   runs on the board and, if it reuses another board's VID/PID, that board.
   The release's `api` entries need both (see [Releasing](#releasing)).
8. The PR template has a checklist for exactly this; fill it in.

CI picks the new directory up on its own, and the required `build-ok` check
covers its build, so no settings change is needed.

## Pull requests

- CI (`.github/workflows/githubci.yml`) builds every board in the matrix on
  every PR. The `master` ruleset requires `build-ok`, which passes only when
  every board built.
- Recent commit history is
  [Conventional Commits](https://www.conventionalcommits.org/)-style
  (`docs:`, `ci:`, `chore:`, etc.); older history (pre-fork) is looser —
  match the newer style going forward.
- Keep PRs scoped to one change. A board addition, a docs fix, and a CI
  tweak are three PRs, not one.

## Releasing

1. Open a docs PR that renames `## Unreleased` in `changelog.md` to the new
   version and updates the README's "Current release" line (#113 is the
   shape), and merge it. A release leaves no `## Unreleased` heading, so the
   first change merged after it adds one at the top of the changelog.
2. Create a GitHub release on that merge commit. The tag is a bare `x.y.z`
   with no `v`, since the Makefile reads the version from it:

   ```sh
   gh release create 2.6.2 --target <merge-sha> --title 2.6.2 --notes-file notes.md --latest
   ```

   Creating the release runs CI's `release` job, which builds every board
   and attaches its `.zip`, `.hex` and `update-*.uf2` plus
   `meshtastic_factory_erase.uf2`. Wait for that run to finish and check
   there are three assets per board directory under `src/boards/` plus the
   erase file.
3. Point the apps at it:
   - Run the [Sync maintenance UF2 manifest](https://github.com/meshtastic/api/actions/workflows/sync-maintenance-uf2.yml)
     workflow in `meshtastic/api` with the tag. It opens a PR that moves
     `data/maintenanceUf2.json` to the new tag and digests. That PR is
     opened by Actions, so no CI runs on it: run
     `pnpm validate:maintenance-uf2` on its branch before merging. The
     Android app reads this manifest from the API.
   - The sync lists a new board's assets as unmapped and adds nothing for
     it. Add its rows to `data/maintenanceUf2.json` by hand in that PR: the
     `Board-ID:` from `INFO_UF2.TXT` on a board running this release's
     bootloader in `otafixByBoardId`, its firmware target in
     `otafixSupportedTargets` (and `otafixBleDfuByTarget` for BLE OTA), and,
     for a board that reuses another board's VID/PID, a `targetOverrides`
     entry under that board's Board-ID, since a device still on that
     bootloader reports its Board-ID. Then rerun
     `pnpm tsx scripts/sync-maintenance-uf2.ts <tag>` on the branch: the sync
     copies only files the manifest names, so this run vendors the new
     board's files and pins them.
   - Meshtastic-Apple bundles its own copy: `bundledReleaseTag` and the
     digests in `Meshtastic/Model/Firmware/MaintenanceUF2.swift`, and the
     `auditedPairings` prefixes in `MeshtasticTests/MaintenanceUF2Tests.swift`,
     all taken from the api PR (Meshtastic-Apple#2980 is the shape).
4. Close the issues the release fixes.

## Code of Conduct and security

This project follows the
[Meshtastic Code of Conduct](./CODE_OF_CONDUCT.md). Report security
vulnerabilities privately per [`SECURITY.md`](./SECURITY.md) — not as a
public issue.

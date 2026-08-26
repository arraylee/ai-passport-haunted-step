# AI PASSPORT Luigi Haunted Step Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a standalone ESP32-C3 turn-based haunted-house game firmware with the confirmed three-button loop, persistent coins/bones, death shop, generated 240×320 art, and a protected-region-safe release.

**Architecture:** A pure-C deterministic game core owns rules and save data. The app translates platform button events into core commands and renders immutable snapshots through a small LVGL UI. The proven AI PASSPORT platform layer is copied and renamed as hardware support only; release scripts independently verify partitions and merged images.

**Tech Stack:** ESP-IDF 5.5.3, C17, LVGL 9.5, ESP Component Manager, CMake/CTest, Python 3 + Pillow, NVS.

**Spec:** `docs/superpowers/specs/2026-08-24-luigi-haunted-step-design.md`

## Global Constraints

- ESP32-C3 revision 1.1, 8 MB Flash, no PSRAM, 240×320 ST7789P3.
- Button indices 0/1/2 are suck, blow, and walk/jump during play.
- Protected range `0x356000..0x359fff` must never be written or erased.
- No device flashing is authorized.
- Persist coins, bones, and high score with versioned CRC-protected state.
- Every new game ensures at least two bones; two coins buy one bone.

---

### Task 1: Pure game state machine

**Files:**
- Create: `components/game/include/haunted/game.h`
- Create: `components/game/src/game.c`
- Create: `components/game/CMakeLists.txt`
- Test: `host_test/test_game.c`

**Interfaces:**
- Produces: `haunted_game_init`, `haunted_game_command`, `haunted_game_snapshot`, `haunted_game_set_next_event`.
- Consumes: no platform APIs.

- [ ] Write tests for new-game bone floor, walking, all correct actions, all wrong actions, revive, quit, shop quantity bounds, multi-buy, and consecutive-event limit.
- [ ] Run CTest and confirm missing symbols fail the suite.
- [ ] Implement the minimum deterministic state machine and run CTest green.
- [ ] Refactor transitions into focused helpers while keeping the suite green.

### Task 2: Save codec and corruption recovery

**Files:**
- Create: `components/core/include/haunted/save.h`
- Create: `components/core/src/save.c`
- Create: `components/core/src/crc32.c`
- Create: `components/core/CMakeLists.txt`
- Test: `host_test/test_save.c`

**Interfaces:**
- Produces: `haunted_save_defaults`, `haunted_save_encode`, `haunted_save_decode`.
- Consumes: `haunted_persistent_t` from the game API.

- [ ] Write failing round-trip, CRC corruption, version mismatch, saturation, and default-recovery tests.
- [ ] Implement a fixed-width little-endian record with magic, version, generation, payload and CRC32.
- [ ] Run the complete host suite green.

### Task 3: Platform and app integration

**Files:**
- Create: `components/platform/**`
- Create: `components/app/include/haunted/app.h`
- Create: `components/app/src/app.c`
- Create: `components/app/CMakeLists.txt`
- Create: `main/main.c`
- Test: `host_test/test_app_policy.c`

**Interfaces:**
- Produces: `haunted_app_run` and platform display/button/NVS/audio functions.
- Consumes: game commands and save codec.

- [ ] Copy only the proven display, button, LVGL, audio, battery, sleep, and NVS adapters, then rename public interfaces.
- [ ] Test button-to-command mapping and wake-input suppression before app code.
- [ ] Implement the app event loop, debounce, save-on-change and inactivity sleep policy.
- [ ] Run the host suite green.

### Task 4: 240×320 UI and assets

**Files:**
- Create: `components/ui/include/haunted/ui.h`
- Create: `components/ui/src/ui.c`
- Create: `components/ui/src/ui_scenes.c`
- Create: `components/ui/src/ui_font_zh_16.c`
- Create: `assets/source/*.png`
- Create: `tools/convert_assets.py`
- Test: `host_test/test_ui_layout.c`
- Test: `host_test/test_assets.py`

**Interfaces:**
- Produces: `haunted_ui_init`, `haunted_ui_render`, generated RGB565/C arrays and asset manifest.
- Consumes: immutable game snapshots.

- [ ] Write layout and asset-contract tests for safe margins, dimensions, IDs, format and capacity.
- [ ] Generate source artwork without baked text, inspect it, and convert once to final-size assets.
- [ ] Implement title, corridor, event, death, shop and summary screens with small-object animations.
- [ ] Run host and asset tests green and inspect representative rendered screenshots.

### Task 5: Build and safe release

**Files:**
- Create: `CMakeLists.txt`
- Create: `sdkconfig.defaults`
- Create: `partitions.csv`
- Create: `scripts/release.py`
- Create: `scripts/verify_web_image.py`
- Create: `README.md`

**Interfaces:**
- Produces: a versioned Web BIN ending before `0x356000`, a split ZIP, manifest, SHA-256 values and capacity report.
- Consumes: final ESP-IDF build outputs and asset outputs.

- [ ] Write verifier tests for valid image, protected-range overlap, malformed partition magic and mismatched hashes.
- [ ] Configure ESP-IDF 5.5.3 for ESP32-C3, 8 MB DIO/80 MHz and USB Serial/JTAG.
- [ ] Run all host tests, asset validation, `git diff --check`, `idf.py build`, and `idf.py size`.
- [ ] Build the release twice, compare hashes for determinism, verify Web BIN boundaries and independently compare ZIP contents with the manifest.
- [ ] Report automated evidence separately from unverified physical-device behavior; do not flash.

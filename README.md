# ESP ERG Monitor

A battery-powered, solder-free ESP32 performance monitor for an air rower, with a SkiErg conversion planned. This repository is a fork of **[ESP Rowing Monitor](https://github.com/Abasz/ESPRowingMonitor)** by [Abasz](https://github.com/Abasz), adapted to one specific machine and one specific board.

> **Credit where it's due.** The rowing physics, stroke detection, BLE services, settings storage, OTA updates and the [WebGUI](https://abasz.github.io/ESPRowingMonitor-WebGUI/) all come from ESP Rowing Monitor. That project in turn builds on the ideas of [Open Rowing Monitor](https://github.com/laberning/openrowingmonitor). This fork adds hardware profiles and a few machine-specific features on top. For how the monitor works, its settings and calibration, read the [upstream README](https://github.com/Abasz/ESPRowingMonitor#readme) and the [docs](docs/). Please report problems with this fork **here**, not upstream.

## Goals

Replace the stock monitor of a white-label, Concept2-style air rower with a modern, open, connected one:

- **Accurate metrics from the flywheel.** The stock sensor is a reed switch on the chain side, which only tells you that the handle moves. Proper power, pace and drag-factor calculation needs flywheel rotation, so an optical sensor reads two existing holes in the flywheel plate.
- **No permanent changes to the machine.** No drilling, no magnets and nothing attached to the flywheel. The sensor and electronics mount on fixed structure.
- **Solder-free.** Off-the-shelf modules, screw terminals and crimped or pre-made connectors only.
- **Battery powered, always ready.** A protected 18650 cell, USB charging, deep sleep when idle, and wake-up the moment the handle is pulled, using the existing reed switch.
- **BLE and a web interface.** Works with apps that support the cycling-power and rowing profiles, and with the upstream WebGUI for settings and diagnostics.
- **One monitor for rowing and skiing.** A later detachable SkiErg double-poling conversion should use the same monitor, with the mode chosen at runtime instead of by reflashing.

Non-goals: native PM5 or Concept2 compatibility, and energy harvesting.

## Hardware

| Part | Role |
|---|---|
| Olimex ESP32-DevKit-LiPo, Rev. D | MCU board with LiPo charger and load sharing |
| Protected 1S 18650 cell | Power |
| Original two-wire reed switch (GPIO27) | Chain travel (100 mm per closure) and deep-sleep wake-up |
| Optical sensor at r = 184 mm (GPIO26) | Flywheel rotation, 2 impulses per revolution |

The pin assignments and settings are in [`olimex-devkit-lipo.board-profile.h`](src/profiles/olimex-devkit-lipo.board-profile.h) and [`openerg.rower-profile.h`](src/profiles/openerg.rower-profile.h). The physics values in the rower profile are **placeholders** until the machine is calibrated.

## Status

| Area | State |
|---|---|
| Board bring-up: USB, flashing, battery operation, charging | Verified on hardware |
| Reed switch: count, debounce, held-closed behaviour | Verified on the machine: 10 closures per metre, no double counts with a 5 ms lockout |
| Firmware base: board profile, rower profile, `openerg-olimex-devkit-lipo` build | Builds and runs; advertises as "ESP ERG Monitor" |
| Deep sleep and wake on reed, including sleeping with the reed held closed | Verified on hardware |
| Chain travel counter on the reed input | In progress |
| Optical flywheel sensor | Hardware not yet fitted; bench test ready |
| Machine calibration (inertia, drag, stroke detection) | Not started |
| SkiErg mode | Concept only |

## Roadmap

1. **Flywheel sensing:** bench-test the optical sensor, mount it safely, and verify exactly two clean impulses per revolution up to full rowing speed.
2. **Chain counter:** count handle travel on the reed input next to the flywheel physics. Then expose it over BLE and use it to cross-check stroke detection and stroke length.
3. **Calibration:** determine flywheel inertia, drag and stroke-detection settings for this machine, following the upstream calibration guide.
4. **Power:** measure idle, active and sleep current, and fit a switched supply for the optical sensor if sleep draw requires it.
5. **Enclosure and mounting:** an insulated, vented, strain-relieved enclosure on fixed structure, clear of all moving parts.
6. **SkiErg mode:** a separate machine profile selectable at runtime, plus the mechanical conversion.
7. **Upstream contributions:** offer generally useful changes, such as the board profile and the log-level override, back to ESP Rowing Monitor.

## Building

Uses [PlatformIO](https://platformio.org/), like upstream:

```sh
pio run -e openerg-olimex-devkit-lipo -t upload
pio device monitor -b 115200
```

The first flash after changing defaults may need `-t erase`. Settings are kept in NVS, and defaults are only written when a key is missing.

## Branches

- `openerg/baseline` (default): this fork's work.
- `master`: an unmodified mirror of upstream `master`, used to merge new upstream releases.

## License

Upstream ESP Rowing Monitor does not include a license file, so its code remains under its author's copyright. This fork exists under GitHub's terms for forking public repositories. It does not relicense or separately distribute upstream code. If upstream adds a license, this fork follows it.

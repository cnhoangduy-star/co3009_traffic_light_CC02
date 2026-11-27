# CO3009 – Two-Road Traffic Light System (XNUCLEO-F103RB)

![host-tests](../../actions/workflows/host-tests.yml/badge.svg)

Course project for *Microprocessors – Microcontrollers (CO3009)*, HCMUT, semester 1 / 2026-2027.
A traffic light controller for a two-road intersection on the XNUCLEO-F103RB (STM32F103RB), built on
an **O(1) cooperative scheduler** with three modes (automatic, manual, timing adjustment) and a
DHT20 temperature/humidity readout on an I2C LCD.

## Features

| Function | Description |
|---|---|
| Automatic mode | `ALL RED 2 s → R1-G2 → R1-A2 → G1-R2 → A1-R2 → …`, durations from `g_time_*` (default R5 G3 A2) |
| Manual mode | Holds the current phase; **SEL** starts the next phase, always through amber |
| Timing adjustment | Edit R/G/A on the LCD, commit only if `RED = GREEN + AMBER` (each 1–99 s) |
| Environment | DHT20 read every 2 s (non-blocking, one-shot read task), shown as `T:28.5C H:65.2%` and logged over UART |
| Safety | Interlock (`lights.c`) rejects any unsafe pair → ALL RED; glitch-free pin writes |
| Scheduler | Sorted array, relative delays, `SCH_Update` O(1), one-shot tasks, lag compensation |

## Buttons

| Button | Automatic | Manual | Timing adjustment |
|---|---|---|---|
| BTN_1 (D7) – MODE | → Manual | → Tuning | Commit (valid → Automatic, invalid → error) |
| BTN_2 (D8) – SEL | – | Next phase | Next field (R → G → A); **hold 1 s = cancel** |
| BTN_3 (D9) – INC | – | – | +1 s (hold: repeat) |
| BTN_4 (D10) – DEC | – | – | −1 s (hold: repeat) |
| USER (PC13) | – | – | Cancel → Automatic (same as holding SEL) |

Tuning mode also returns to Automatic after 30 s without a button press.

## LCD

```
AUTO 1:R05 2:G03     MAN  1:R-- 2:G--     TUNE GREEN = 03s
T:28.5C H:65.2%      T:28.5C H:65.2%      R05 G03 A02 OK
```

## Folder structure

```
.
├── Core/
│   ├── Inc/   board_config.h  global.h  scheduler.h  software_timer.h  button.h
│   │          traffic_light.h led.h lcd.h dht20.h debug_log.h
│   │          lights.h display.h fsm_mode.h fsm_automatic.h fsm_manual.h fsm_tuning.h app.h
│   └── Src/   matching .c files (+ CubeMX-generated main.c, it.c, msp.c ...)
├── tests/     PC unit tests with a simulated board (make test)
├── docs/      specification, diagrams
└── <project>.ioc
```

Layers: **hardware modules** (`button`, `traffic_light`, `led`, `lcd`, `dht20`, `debug_log` – the only
files that call `HAL_*`) → **scheduler + software timer** → **application** (`lights` interlock,
`fsm_*`, `display`, `app`) which never touches the hardware directly.

## Build and flash

1. `git clone https://github.com/<account>/<repo-name>.git`
2. STM32CubeIDE → *File → Open Projects from File System* → select the repo folder.
3. Check: board **NUCLEO-F103RB**, *SYS → Debug: Serial Wire* (also frees PB3/PB4 = D3/D5).
4. Build (*Ctrl+B*) and *Run* to flash.
5. Optional log: serial terminal on the ST-LINK COM port, 115200 8N1.

Board-specific values (light code table, button level, LCD address, tick) live **only** in
`Core/Inc/board_config.h`.

## Host tests (no board needed)

```
cd tests
make            # everything
make test-A     # scheduler, whole-system simulation
make test-B     # software timer, buttons, traffic light
make test-C     # LCD, DHT20, display
make test-perm  # traffic light + system for all 24 possible light code tables
```
Needs `gcc` and `make` (Linux, macOS, WSL or MSYS2). GitHub Actions runs them on every push.

## Operating instructions

Power on → both roads RED for 2 s → automatic cycle. Press **MODE** for manual, **MODE** again for
timing adjustment, **MODE** to save (hold **SEL** 1 s or press **USER** to cancel). LED PA5 blinks at 1 Hz while the
scheduler runs; LED PC9 is on outside automatic mode.


## Timing validation

Each timing is edited independently (1–99 s). Saving requires R = G + A; an invalid save shows `ERR: R != G+A` and remains in Tuning without changing saved timings. See [policy and verification](docs/TIMING_VALIDATION.md).

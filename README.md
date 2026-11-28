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
└── co3009_traffic_light_CC02.ioc
```

Layers: **hardware modules** (`button`, `traffic_light`, `led`, `lcd`, `dht20`, `debug_log` – the only
files that call `HAL_*`) → **scheduler + software timer** → **application** (`lights` interlock,
`fsm_*`, `display`, `app`) which never touches the hardware directly.

## Build and flash

1. `git clone https://github.com/cnhoangduy-star/co3009_traffic_light_CC02.git` *(on Windows, keep the repo in an ASCII-only folder path without accented characters so `arm-none-eabi-gcc` finds headers cleanly)*.
2. STM32CubeIDE → *File → Open Projects from File System* (or *New → STM32 Project from an Existing `.ioc`*) → select `co3009_traffic_light_CC02.ioc`.
3. Verify `.ioc` settings:
   - Board **NUCLEO-F103RB**, *SYS → Debug: Serial Wire* (required for re-flashing and frees `PB3`/`PB4` = `D3`/`D5`).
   - `I2C1` (100 kHz) remapped to `PB8`/`PB9` (`PB6` is used by `BTN_4`).
   - `TIM2`: `APB1 Timer clocks = 64 MHz`, `PSC = 6399`, `ARR = 99` (`10 ms` tick), NVIC `TIM2 global interrupt` enabled.
   - `BTN_1..BTN_4` (`PA8`, `PA9`, `PC7`, `PB6`): `GPIO_Input` with internal **Pull-up**; `USER_BTN` (`PC13`): `GPIO_Input`, No pull; `LED_1` (`PA5`), `LED_2` (`PC9`): Output PP.
4. Connect the Micro-USB cable to the **ST-LINK** port (left Micro-USB on XNUCLEO-F103RB, Grove shield VCC switch at **3.3 V**), build (*Ctrl+B*) and *Run* to flash.
5. Optional debug log: UART2 (`PA2`/`PA3`), `115200 8N1`.

Board-specific values measured on the XNUCLEO-F103RB lab kit live **only** in `Core/Inc/board_config.h`:
- Traffic light 2-bit codes `(A,B)`: `00 = OFF`, `01 = AMBER`, `10 = GREEN`, `11 = RED` (`TL_BOOT_CODE = 3u`, matching `.ioc` initial `HIGH` level).
- I2C devices verified on `PB8`/`PB9`: OhStem LCD at `0x21` (auto-detected via `LCD_I2C_ADDR = 0x00u`) and DHT20 at `0x38`.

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

## Team Responsibilities

| Member | Responsibilities |
|---|---|
| **Mã Trần Minh Quốc** (`minhquoc2712`) | All firmware implementation except Display/I2C: O(1) cooperative scheduler (`scheduler.c`), safety interlock & shared state (`lights.c`, `global.c`), all 4 state machines (`fsm_mode.c`, `fsm_automatic.c`, `fsm_manual.c`, `fsm_tuning.c`), `app.c`, all I/O drivers (`software_timer.c`, `button.c`, `traffic_light.c`, `led.c`, `debug_log.c`), STM32CubeIDE `.ioc` & `main.c`, hardware measurements (`board_config.h`), and live hardware demo video |
| **Nguyễn Hà Hiển** | Display & I2C sensor modules (`lcd.c`, `dht20.c`, `display.c`) |
| **Cao Nguyễn Hoàng Duy** (`cnhoangduy-star`) | Project report (PDF), initial repository skeleton, technical specification, and PC host-test/CI setup |

## Operating instructions

Power on → both roads RED for 2 s → automatic cycle. Press **MODE** for manual, **MODE** again for
timing adjustment, **MODE** to save (hold **SEL** 1 s or press **USER** to cancel). LED PA5 blinks at 1 Hz while the
scheduler runs; LED PC9 is on outside automatic mode.

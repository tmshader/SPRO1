# Country Matcher

An interactive geography reflex and memory game built on the **Seeeduino Nano (ATmega328P)**. Players match illuminated LEDs on a 16-target map/board against corresponding pushbuttons across two game modes, complete with dual-buzzer RTTTL chiptune audio, RGB LED feedback, and a flicker-free 20×4 I²C LCD interface.

---

## Features

* **Two Game Modes (Hardware Rocker Switch Controlled):**
  * **Normal Mode:** Unlimited time to match each country. Displays `CORRECT!` / `WRONG!` feedback with RGB LED indication and a 1-second pause before advancing to the next round.
  * **Time Trials Mode:** Start with 120 seconds (`TIMED_GAMEMODE_START_SECONDS`). Correct answers award **+10s** (`TIMED_GAMEMODE_BONUS_SECONDS`) and advance immediately; wrong answers deduct **10s** (`TIMED_GAMEMODE_PENALTY_SECONDS`).
  * **Safe Mode Switching:** Flipping the hardware mode switch triggers a non-blocking 3-second confirmation countdown (`SWITCH_CONFIRM_SECONDS`) with audio beeps before resetting the game state. Flipping it back cancels the switch cleanly.
* **Dynamic Dual-Buzzer RTTTL Audio:**
  * Non-blocking background music (`SFX_MUSIC`) that automatically shifts into a faster, high-urgency variation (`SFX_LOWTIME`) when Time Trials drops below 30 seconds.
  * Priority sound effects for startup, button feedback, mode confirmation/cancellation, and timeout, with automatic music cooldowns so SFX never clash with background tracks.
* **Interrupt-Driven I/O & Flicker-Free UI:**
  * Uses two `PCF8574` I/O expanders for 16 active-low buttons (with hardware interrupts and 35 ms debounce/hold protection) and two `PCF8574` expanders for 16 indicator LEDs.
  * Overwrites fixed-width 20-character rows in place at 400 kHz I²C to eliminate display flicker.

---

## Hardware & Pinout

### Components
* **Microcontroller:** Seeeduino Nano (ATmega328P, USB Type-C, onboard Grove I²C port)
* **Display:** 20×4 Character LCD with I²C backpack (`jm_LCM2004A_I2C`)
* **I/O Expanders:** 4× `PCF8574` (2 for buttons, 2 for LEDs)
* **Inputs:** 16× Tactile Pushbuttons, 1× SPDT Mode Toggle Switch
* **Outputs:** 16× Country Indicator LEDs, 1× Common-Cathode RGB LED, 2× Piezo Buzzers

### Wiring Table

| Component | Seeeduino Nano Pin / I²C Address | Notes |
| :--- | :--- | :--- |
| **I²C Bus (SDA / SCL)** | `A4` / `A5` *(or Grove I²C port)* | 400 kHz Fast Mode (`Wire.setClock(400000)`) |
| **Button Expander 1** | `0x38` (INT → `D2`) | Countries `0–7` (`INPUT_PULLUP`, active-low) |
| **Button Expander 2** | `0x3B` (INT → `D3`) | Countries `8–15` (`INPUT_PULLUP`, active-low) |
| **LED Expander 1** | `0x39` | Countries `0–7` (active-low sink) |
| **LED Expander 2** | `0x3A` | Countries `8–15` (active-low sink) |
| **Buzzer 1 (Left)** | `D5` | Dual-channel RTTTL output |
| **Buzzer 2 (Right)** | `D6` | Dual-channel RTTTL output |
| **Gamemode Switch** | `D8` | `INPUT_PULLUP` (`HIGH` = Time Trials, `LOW` = Normal) |
| **RGB LED (R / G / B)** | `D11` / `D10` / `D9` | Active-high status feedback |

---

## Project Structure

```text
src/
├── config.hpp       # Pin definitions, I2C addresses, timing constants, RTTTL melodies
├── audio.hpp / .cpp # Dual-buzzer Tone driver, non-blocking RTTTL & music cooldowns
├── io.hpp / .cpp    # 20x4 LCD rendering, RGB LED, PCF8574 button/LED expanders
└── main.cpp         # Core game loop, state machine, and TickTwo timers
```

---

## Building & Uploading

### PlatformIO (Recommended)
1. Install [PlatformIO](https://platformio.org/) (CLI or VS Code extension).
2. Configure `platformio.ini` with `board = nanoatmega328new` (Optiboot bootloader used by the Seeeduino Nano).
3. Build the firmware:
   ```bash
   pio run
   ```
4. Upload to the Seeeduino Nano over USB-C:
   ```bash
   pio run --target upload
   ```

### Dependencies
* [`TickTwo`](https://github.com/sstaub/TickTwo)
* [`jm_PCF8574`](https://github.com/jmparatte/jm_PCF8574)
* [`jm_LCM2004A_I2C`](https://github.com/jmparatte/jm_LCM2004A_I2C)
* [`Tone`](https://github.com/bhagman/Tone)
* [`anyrtttl`](https://github.com/end2endzone/AnyRtttl)

---

## Customization

All game parameters, pin assignments, and RTTTL melodies can be adjusted in `src/config.hpp`:

* `SWITCH_CONFIRM_SECONDS` - Countdown duration when toggling the gamemode switch (default: `3`).
* `TIMED_GAMEMODE_START_SECONDS` - Initial clock for Time Trials (default: `120`).
* `TIMED_GAMEMODE_BONUS_SECONDS` / `TIMED_GAMEMODE_PENALTY_SECONDS` - Time added/removed per answer (default: `10`).
* `TIMED_GAMEMODE_LOW_SECONDS` - Threshold for switching to the fast `SFX_LOWTIME` music (default: `30`).
* `DISABLE_GLOBAL_MUSIC` - Disables the background music completely when provided as a compile-time flag (`-D DISABLE_GLOBAL_MUSIC`).

---

## License

This project is licensed under the **MIT License** - see the [LICENSE](LICENSE) file for details.
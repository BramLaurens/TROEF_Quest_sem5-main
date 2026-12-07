# Debug cleanup – what changed

Drop these 6 files into `src/` (replacing the originals). Originals are untouched in the project root.

## New debug system (global.h)
All serial output is switched in one place, at the top of `global.h`:

| Flag | Default | Prints |
|---|---|---|
| `DEBUG_OBJECTS` | 1 | `[OBJ]` object / sub-object added or removed, per position |
| `DEBUG_BOOT_SCAN` | 1 | `[BOOT]` once at start-up: are mux 0x70/0x71 there, and which positions answer at 0x50 (EEPROM) / 0x20 (IO expander) |
| `DEBUG_LED_VALUES` | 0 | `[LED]` decoded led_array per position + KPIs after each model run |
| `DEBUG_MODEL` | 0 | `[MODEL]` all energy-model prints (old debug_MODEL_* flags) |
| `DEBUG_ESPNOW` | 0 | `[ESPNOW]` traffic with the touch screen |
| `DEBUG_INTERCONNECT` | 0 | `[IC]` Serial2 traffic with the other board |

Prints use a `DBG(flag, ...)` macro (printf style). When the flag is 0 the code is optimised away but still compiled, so it can't break silently (the old `#if debug_EEPROM` blocks contained syntax errors and would not have compiled if switched on).

## Example output with the defaults
```
[BOOT] Troef board starting
[BOOT] MAC address: A8:42:...
[BOOT] ---- I2C scan ----
[BOOT] Mux 0x70: OK | Mux 0x71: OK
[BOOT] Pos 0: EEPROM(0x50) found | IO-expander(0x20) found
[BOOT] Pos 1: EEPROM(0x50) - | IO-expander(0x20) -
...
[OBJ] Pos 0: ADDED   House (id 1)
[OBJ] Pos 0 now: House | sub-objects: none (raw 0b0000000)
[BOOT] Setup done. Waiting for objects to be added/removed...
[OBJ] Pos 0 House: + ADDED   Solar panel 1 (input 4)
[OBJ] Pos 0 now: House | sub-objects: Solar panel 1 (raw 0b0010000)
[OBJ] Pos 3: REMOVED Windmill (id 4)
```
An id of 255 is shown as `READ ERROR (EEPROM returned 0xFF)`; anything else unexpected as `UNKNOWN id`.

Sub-object names (IO-expander pin → meaning, taken from calc_house() / the battery code):
House: 0 Home battery 1, 1 Home battery 2, 2 Heat pump (CV), 3 E-car, 4 Solar panel 1, 5 Solar panel 2, 6 unused.
Community battery (id 3, pos 8): 0–3 Battery 1–4.

## Per file
- **global.h** – debug flags + `DBG` macro; object ids (`house_id` etc.) now defined once here instead of in MODEL.hpp and espnow_iomodule.hpp.
- **EEPROM.hpp** – `Update_HWconfig()` rewritten for readability (same reads, same logic), remembers the previous id/sub-objects per position and calls `report_position_change()` which prints only on change. Added `I2C_boot_scan()`, `object_name()`, `subobject_name()`. Removed the broken debug blocks. `readEEPROM()` itself is NOT changed (see suspect 1).
- **main.cpp** – boot prints shortened; Serial2 prints behind `DEBUG_INTERCONNECT`; the out-of-range kpi/led prints replaced by the optional `[LED]` block. Two small setup-order fixes: `mcp.begin_I2C()` now runs before the first scan, and the LED task is started at the end of setup (it used to start before Wire/LEDs were initialised). Model runs once at boot.
- **MODEL.hpp** – all debug flags tied to `DEBUG_MODEL` (the "nettos" print was on by default and printed 4×24 values every change). Unconditional prints ("Community accus", "Temp ratio" ×2, "ACCU start_charging") moved behind the flag. The two `Serial2.println("netto grids total is...")` lines sent debug text to the OTHER board over the interconnect; now on the debug port behind the flag.
- **espnow_iomodule.hpp** – all "Message sent / heap / Delivery Success" prints behind `DEBUG_ESPNOW` (they printed ~8 lines on every change).
- **LEDS.hpp** – only the unused `DEBUG_LED` define removed.

## Likely reasons the LEDs don't react (not fixed yet)
1. **EEPROM read uses the wrong address format (most likely).** The modules use a 24C08 (per the diagram), which takes a 1-byte memory address. `readEEPROM()` sends 2 bytes (0x00, 0x00). On a 24C08 the second byte is treated as DATA, so every read actually *writes 0 into address 0* (erasing the object id unless the WP pin is tied high) and the read that follows usually fails during the write cycle → returns 0xFF. Object id 255 matches no object, so the model sees an empty board and all LEDs stay off. The new output will show this as `READ ERROR (EEPROM returned 0xFF)`. Fix: send one address byte, like `writeEEPROM()` does. Note: module EEPROMs may already have been overwritten and need re-programming with `Write_HWconfig()`.
2. **`LED_update()` loop variable not initialised:** `for (byte i; i < NUMPIXELS; i++)` → should be `byte i = 0`. With garbage start value the LEDs of a strip may never be written.
3. **Out-of-bounds writes:** `LED_update(9)` and `led_array[9] = ...` (MODEL.hpp ~line 731) use index 9 on arrays of size 9 (`led_array`, `cycle[8]`, `LED_STRIP[8]`), and `external_community[3]` on a size-3 array. This corrupts memory next to those arrays (when the interconnect role pin is HIGH).
4. **Mux wiring vs code:** the diagram shows mux 0x71 hanging off mux 0x70 "Ch 0", while the code deselects 0x70 before talking to 0x71. If 0x71 really sits behind 0x70, position 8 (community battery) can never be reached. The `[BOOT]` scan will show whether 0x71 and position 8 answer.
5. Minor: `community_energy_help()` uses `==` instead of `=` inside a `while`, which would hang forever if its condition were ever true (currently never, because it's fed zeros).

---
# Update 2: LED test commands

Type these in the serial monitor (115200, line ending "Newline" or "Both NL & CR"):

| Command | Does |
|---|---|
| `on` | all LEDs on both strips full white |
| `on R G B` | all LEDs one colour, e.g. `on 255 0 0` |
| `off` | all LEDs off (stays in test mode) |
| `auto` | back to the normal model animation |
| `bright N` | global brightness 0–255 |
| `status` | LED task / RTOS health check |
| `help` | command list |

Power note: 225 + 64 WS2812 LEDs at full white can draw well over 15 A. If the ESP resets or the strip goes weird when you type `on`, the power supply is the problem, so try `bright 40` first or a single colour (`on 255 0 0`).

How it works: the loop only sets a flag; the LED task (Task1) renders the test colour and calls show(). That keeps every strip write on one task, so there's no race between the two cores. In test mode the "led slang" (strip1) is also driven, regardless of IC_PIN_ROLE.

`status` prints how many cycles the LED task ran in the last second (should be about 4–5, and 0 means the task is stuck), how long update+show takes, the task state and free stack, the IC_PIN_ROLE level, and per position the object id and led_array/intensity.

Also fixed in LEDS.hpp: `for (byte i; ...)` → `for (byte i = 0; ...)` in LED_update() (suspect 2).

## RTOS check
The task setup itself looks OK: 10 kB stack, priority 1, `delay(200)` yields, and nothing else blocks it. The setup-order race (the task ran before LED_Setup) was already fixed in update 1. FastLED on core 0 can flicker a bit next to WiFi/ESP-NOW, but that won't keep the LEDs completely dark. The more likely reasons for dark LEDs:
- Brightness comes from the model: `led_array` intensity 0 → colour × 0 = off, *including* the blue indicator LED. If the EEPROM reads 255 (suspect 1), every position counts as empty, so intensity is 0 everywhere and the whole board stays dark even though the LED code runs fine. `status` will show this as intensity 0 for every position.
- The uninitialised loop counter (now fixed).

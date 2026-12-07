#ifndef GLOB_H
#define GLOB_H

#include <Arduino.h>

// =====================================================================
//  DEBUG SETTINGS  (one place for all serial output, 115200 baud)
//  1 = on, 0 = off. Default: only object add/remove events are printed.
// =====================================================================
#define DEBUG_OBJECTS 1      // [OBJ]  object / sub-object added or removed on a position (I2C)
#define DEBUG_BOOT_SCAN 1    // [BOOT] one-time I2C scan of multiplexers and all 9 positions
#define DEBUG_LED_VALUES 0   // [LED]  led_array per position after each model run
#define DEBUG_MODEL 0        // [MODEL] energy profiles / KPI calculations (very verbose)
#define DEBUG_ESPNOW 0       // [ESPNOW] send / receive traffic with the touch screen
#define DEBUG_INTERCONNECT 0 // [IC]   Serial2 traffic with the other board

// Print helper: compiled away when the flag is 0, but still type-checked so
// debug code can't silently rot (the old #if blocks didn't even compile).
#define DBG(flag, ...)                 \
    do                                 \
    {                                  \
        if (flag)                      \
            Serial.printf(__VA_ARGS__); \
    } while (0)

// =====================================================================
//  Model dimensions
// =====================================================================
#define max_variables 2  // [0] = object id (EEPROM), [1] = sub-object bits (IO expander)
#define max_modules 9    // positions 0..7 around the board + 8 in the middle
#define max_subobjects 6

// Object ids as stored in the module EEPROM (byte 0)
#define house_id 1
#define grid_id 2
#define accu_id 3
#define windmill_id 4

#define DEMO_active true
bool demo_update;
bool hour_view = false;
bool congestion_active = false;
byte hour;
bool input_changed = false;

static short led_array[9] = {0}; // 9th is for de led slang (its was added later)

// Interconnect
#define IC_PIN_ROLE 26 // Role Pin (should control RGB strip when high)
#define IC_PIN_RX 16   // UART RX
#define IC_PIN_TX 17   // UART TX
bool external_values_changed = false;

byte state_0 = 2;

#define visualiasation_error B10000000

#endif

#ifndef GLOB_H
#define GLOB_H

#include <Arduino.h>

#define max_variables 2
#define max_modules 9
#define max_subobjects 6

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

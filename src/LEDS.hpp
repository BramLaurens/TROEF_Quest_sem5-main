#ifndef LEDS_P
#define LEDS_P

#include <Arduino.h>
#include <Adafruit_NeoPixel.h> // switched from FastLED_NeoPixel: FastLED sent no data on this ESP32 core (the 'neo' test proved the hardware works)

// LED debug output: see DEBUG_LED_VALUES in global.h
#define indicator true

// First part of NeoPixel REQUIRMENTS
// Pin assignment for the LED strips.
#define RGB_PIN_BD 13 // NeoPixel bus for the board strips.
#define RGB_PIN_IC 12 // NeoPixel bus for the interconnect strip.

byte LED_STRIP[8][21] = {0};

// Number of LEDs
#define NUMPIXELS 28
#define NUMPIXELS_IC 64
#define NUMPIXELS0 225

// Define amount of colored leds that cycle.
#define leds_per_segment 7

// total gap is 1 + define. Do not set gap_between_leds to 0, that will cause problems.
// #define gap 2
#define segment_length 21 // leds_per_segment*(gap+1)

// Adafruit libary required assignment.
// Adafruit_NeoPixel strip0 = Adafruit_NeoPixel(NUMPIXELS0, RGB_PIN_BD, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip0(NUMPIXELS0, RGB_PIN_BD, NEO_GRB + NEO_KHZ800);

// Adafruit_NeoPixel strip1 = Adafruit_NeoPixel(NUMPIXELS, RGB_PIN_IC, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip1(NUMPIXELS_IC, RGB_PIN_IC, NEO_GRB + NEO_KHZ800);

byte cycle[8] = {0};

// Model brightness -> pixel level. The model gives an intensity 0..15 per
// connection; the original code outputs 16 * intensity (max 240), and that
// is still the default (gain 1 = identical to the original behaviour).
// 'gain N' on the serial port multiplies it for testing (capped at 255).
#define LED_DEFAULT_GAIN 1
volatile uint8_t led_gain = LED_DEFAULT_GAIN;
inline uint8_t led_level(byte intensity)
{
    uint16_t v = (uint16_t)16 * intensity * led_gain;
    return v > 255 ? 255 : v;
}

void LED_Setup();
void LED_update_all();
void LED_set(byte strip_id);
void LED_update(byte strip_id);
void LED_show(byte strip_id, byte led_id, byte color, byte intensity);

bool get_bool(short data, byte id);
byte get_red_leds(short data);
byte get_intensity(short data);

void LED_Setup()
{
    // activating all strips.
    strip0.begin();
    strip0.setBrightness(255);
    strip1.begin();            // Led slang
    strip1.setBrightness(255); // Led slang
}

/**
 * Updates all LED modules.
 * This function updates the LED modules by calling the LED_update function for each module,
 */
void LED_update_all()
{
    for (byte i = 0; i < (max_modules - 1); i++)
    {
        LED_update(i);
    }

    strip0.show();

    // Check if the led slang is connected
    if (digitalRead(IC_PIN_ROLE) == HIGH)
    {
        LED_update(9);
        strip1.show();
    }
}

/**
 * Sets the LEDs on a specific strip based on the given parameters.
 *
 * @param strip_id The ID of the LED strip.
 */
void LED_set(byte strip_id)
{
    byte led_segments = 3; // 1 led and 2 gap or 2 led and 1 gap

    bool con = get_bool(led_array[strip_id], 11); // congestion
    bool cap = get_bool(led_array[strip_id], 10); // capacity
    bool mov = get_bool(led_array[strip_id], 9);  // movement
    bool dir = get_bool(led_array[strip_id], 8);  // direction

    byte red_leds = get_red_leds(led_array[strip_id]);
    byte intensity = get_intensity(led_array[strip_id]);
    byte red_leds_set = 0;

    for (byte i = 0; i < 21; i++)
    {
        if (i == 0 && indicator)
        {
            LED_STRIP[strip_id][i] = 3; // first led in strip (indicator led)
        }
        else if ((i % led_segments) == 1) // first active led
        {
            if (red_leds_set < red_leds)
            {
                LED_STRIP[strip_id][i] = 1; // red
                red_leds_set++;
            }
            else
            {
                LED_STRIP[strip_id][i] = 2; // green
            }
        }
        else if (((i % led_segments) == 2) && cap) // second active led
        {
            LED_STRIP[strip_id][i] = LED_STRIP[strip_id][i - 1]; // set led to same as last led;
        }
        else
        {
            LED_STRIP[strip_id][i] = 0;
        }
    }
}

/**
 * Updates the LED strip based on the specified strip ID.
 *
 * @param strip_id The ID of the LED strip to update.
 */
void LED_update(byte strip_id)
{
    bool con = get_bool(led_array[strip_id], 11); // congestion
    bool mov = get_bool(led_array[strip_id], 9);  // movement
    bool dir = get_bool(led_array[strip_id], 8);  // direction

    byte intensity = get_intensity(led_array[strip_id]);
    byte template_id = 0;

    for (char i = 0; i < NUMPIXELS_IC; i++)
    {
        strip1.setPixelColor(i, 255, 0, 0);
    }

    for (byte i = 0; i < NUMPIXELS; i++) // FIX: i was not initialised (undefined start value)
    {
        if (con && ((cycle[strip_id] == 0) || (cycle[strip_id] == 10)))
            LED_show(strip_id, i, 4, 15); // congestion
        else
        {
            template_id = (cycle[strip_id] + i) % segment_length;
            LED_show(strip_id, i, LED_STRIP[strip_id][template_id], intensity); // led
        }
    }

    // next cycle
    if (mov == false) // movement off
    {
        if (dir == false)
        {
            if (cycle[strip_id] < 5)
                cycle[strip_id]++;
            else
            {
                bitWrite(led_array[strip_id], 8, 0);
                cycle[strip_id]--;
            }
        }
        else
        {
            if (cycle[strip_id] > 0)
                cycle[strip_id]--;
            else
            {
                bitWrite(led_array[strip_id], 8, 1);
                cycle[strip_id]++;
            }
        }
    }
    else if (dir == false) // movement towords houses
    {
        if (cycle[strip_id] >= (segment_length - 1))
        {
            cycle[strip_id] = 0;
        }
        else
        {
            cycle[strip_id] = cycle[strip_id] + 1;
        }
    }
    else // movement from houses
    {
        if (cycle[strip_id] == 0)
        {
            cycle[strip_id] = segment_length - 1;
        }
        else
        {
            cycle[strip_id] = cycle[strip_id] - 1;
        }
    }
}

/**
 * Sets the color and intensity of an LED on a specific strip.
 *
 * @param strip_id The ID of the LED strip.
 * @param led_id The ID of the LED on the strip.
 * @param color The color of the LED (0 = off, 1 = green, 2 = red, 3 = blue, 4 = orange).
 * @param intensity The intensity of the LED (0-15).
 */
void LED_show(byte strip_id, byte led_id, byte color, byte intensity)
{
    led_id = led_id + (strip_id * NUMPIXELS) + 1;

    switch (color)
    {
    case 0:
        strip0.setPixelColor(led_id, strip0.Color(0, 0, 0)); // off
        break;
    case 1:
        strip0.setPixelColor(led_id, strip0.Color(led_level(intensity), 0, 0)); // green
        break;
    case 2:
        strip0.setPixelColor(led_id, strip0.Color(0, led_level(intensity), 0)); // red
        break;
    case 3:
        strip0.setPixelColor(led_id, strip0.Color(0, 0, led_level(intensity))); // blue
        break;
    case 4:
        strip0.setPixelColor(led_id, strip0.Color(100, 65, 0)); // orange
        break;
    }
}

/**
 * @brief Retrieves a boolean value from the given data based on the specified ID.
 *
 * @param data The data from which to retrieve the boolean value.
 * @param id The ID specifying the position of the boolean value in the data.
 * @return bool The retrieved boolean value.
 */
bool get_bool(short data, byte id)
{
    return bitRead(data, id);
}

/**
 * @brief Retrieves the number of red LEDs based on the given data.
 *
 * @param data The input data used to determine the number of red LEDs.
 * @return The number of red LEDs.
 */
byte get_red_leds(short data)
{
    short red_leds = data << 8;
    red_leds = red_leds >> 12;
    return red_leds;
}

/**
 * Calculates the intensity of the LED based on the given data.
 *
 * @param data The input data used to calculate the LED intensity.
 * @return The intensity value of the LED.
 */
byte get_intensity(short data)
{
    short intensity = data << 12;
    intensity = intensity >> 12;
    return intensity;
}

// =====================================================================
//  LED TEST MODE (serial commands "on", "off", "auto", "bright", "status")
//  Lets you test the LED hardware without the model. All strip writes and
//  show() calls stay in the LED task (Task1), so the two cores never touch
//  the strips at the same time. The loop() only sets these flags.
// =====================================================================
volatile bool led_test_mode = false;       // true = model animation paused, test colour shown
volatile uint8_t led_test_r = 255, led_test_g = 255, led_test_b = 255;
volatile uint8_t led_brightness = 255;     // global brightness (applied by the LED task)
volatile uint32_t led_task_loops = 0;      // increments every LED task cycle (heartbeat)
volatile uint32_t led_show_us = 0;         // duration of the last show() of both strips

void LED_all_on(uint8_t r, uint8_t g, uint8_t b)
{
    led_test_r = r;
    led_test_g = g;
    led_test_b = b;
    led_test_mode = true;
}

void LED_all_off() { LED_all_on(0, 0, 0); }

void LED_auto() { led_test_mode = false; } // back to normal model animation

// Called from the LED task only.
void LED_test_render()
{
    for (int i = 0; i < NUMPIXELS0; i++)
        strip0.setPixelColor(i, strip0.Color(led_test_r, led_test_g, led_test_b));
    for (int i = 0; i < NUMPIXELS_IC; i++)
        strip1.setPixelColor(i, strip1.Color(led_test_r, led_test_g, led_test_b));

    uint32_t t = micros();
    strip0.show();
    strip1.show(); // in test mode the "led slang" is driven regardless of IC_PIN_ROLE
    led_show_us = micros() - t;
}

// One cycle of the LED task: test colour or normal animation.
void LED_task_cycle()
{
    static uint8_t applied_brightness = 255;
    if (applied_brightness != led_brightness)
    {
        applied_brightness = led_brightness;
        strip0.setBrightness(applied_brightness);
        strip1.setBrightness(applied_brightness);
    }

    if (led_test_mode)
    {
        LED_test_render();
    }
    else
    {
        uint32_t t = micros();
        LED_update_all();
        led_show_us = micros() - t;
    }
    led_task_loops++;
}

#endif

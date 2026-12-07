#include <WiFi.h>
#include <Arduino.h>
#include "global.h"

#include "EEPROM.hpp"
#include "LEDS.hpp"
#include "MODEL.hpp"
#include <esp_now.h>
#include "espnow_iomodule.hpp"

// All debug switches live in global.h

float kpi_values[3] = {0};
byte kpis[3] = {0};
bool Subobjects[max_modules][max_subobjects] = {0};
byte TempHWconfig[max_variables] = {0};

TaskHandle_t Task1;

void Task1code(void *pvParameters);
void print_help();
void print_versions();
void poll_serial_commands();

void setup()
{
    // Debugging Serial port #1
    Serial.begin(115200);
    Serial.println();
    Serial.println("[BOOT] Troef board starting");

    Wire.begin();

    // Interconnect Serial port #2
    Serial2.begin(9600, SERIAL_8N1, IC_PIN_RX, IC_PIN_TX);
    pinMode(IC_PIN_ROLE, INPUT);

    // Set device as a Wi-Fi Station
    WiFi.mode(WIFI_STA);
    Serial.printf("[BOOT] MAC address: %s\n", WiFi.macAddress().c_str());

    // Init ESP-NOW (errors are always printed)
    if (esp_now_init() != ESP_OK)
        Serial.println("[BOOT] ERROR: ESP-NOW init failed");

    esp_now_register_recv_cb(OnDataRecv);
    esp_now_register_send_cb(OnDataSent);

    // Register peer
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    if (esp_now_add_peer(&peerInfo) != ESP_OK)
        Serial.println("[BOOT] ERROR: failed to add ESP-NOW peer");

    I2C_boot_scan();  // one-time overview of what answers on the I2C bus
    mcp.begin_I2C();  // (moved before the first scan: IO expander must be initialised before it is read)
    Update_HWconfig(); // first scan: prints an [OBJ] ADDED line for every object already on the board

    LED_Setup();
    strip0.clear();
    strip0.show();
    strip1.clear();
    strip1.show();

    setup_esp();

    // LED animation task on core 0. Started last so it never touches the
    // strips before LED_Setup() has run.
    xTaskCreatePinnedToCore(
        Task1code, /* Task function. */
        "Task1",   /* name of task. */
        10000,     /* Stack size of task */
        NULL,      /* parameter of the task */
        1,         /* priority of the task */
        &Task1,    /* Task handle to keep track of created task */
        0);        /* pin task to core 0 */

    Serial.println("[BOOT] Setup done. Waiting for objects to be added/removed...");
    print_help();
    input_changed = true; // run the model once with the boot configuration
}

// =====================================================================
//  Serial commands (type in the serial monitor, end with Enter)
//    on            all LEDs full white (both strips)   !! see power note
//    on R G B      all LEDs in one colour, e.g. "on 255 0 0"
//    off           all LEDs off (test mode stays active)
//    auto          back to normal model animation
//    bright N      global brightness 0..255 (also in normal mode)
//    status        LED task / RTOS health check
//    help          this list
// =====================================================================
void print_help()
{
    Serial.println("[CMD] on | on R G B | off | auto | bright N | gain N | status | help");
    Serial.println("[CMD] diagnostics: raw | pin  (pin: reboot the board afterwards)");
}

void print_status()
{
    uint32_t loops1 = led_task_loops;
    delay(1000);
    uint32_t loops2 = led_task_loops;
    Serial.printf("[STATUS] LED mode: %s | brightness %u | gain x%u\n", led_test_mode ? "TEST" : "auto (model)", led_brightness, led_gain);
    Serial.printf("[STATUS] LED task cycles in last 1 s: %u (expect ~4-5; 0 = task stuck/dead)\n", (unsigned)(loops2 - loops1));
    Serial.printf("[STATUS] Last LED update+show took %u us\n", (unsigned)led_show_us);
    Serial.printf("[STATUS] LED task state %d (0 run,1 ready,2 blocked,3 suspended,4 deleted) | stack free %u bytes | loop() on core %d\n",
                  (int)eTaskGetState(Task1), (unsigned)uxTaskGetStackHighWaterMark(Task1), xPortGetCoreID());
    print_versions();
    Serial.printf("[STATUS] IC_PIN_ROLE (led slang) = %d | free heap %u\n", digitalRead(IC_PIN_ROLE), ESP.getFreeHeap());
    for (byte i = 0; i < max_modules; i++)
        Serial.printf("[STATUS] Pos %u: object %u | led_array 0x%03X | intensity %u -> pixel level %u/255\n",
                      i, HWconfig[i][0], (unsigned)(led_array[i] & 0xFFF), get_intensity(led_array[i]), led_level(get_intensity(led_array[i])));
}

// =====================================================================
//  LED hardware diagnostics (bypass the LED task)
// =====================================================================
void print_versions()
{
    Serial.printf("[DIAG] ESP-IDF %s | Arduino core %d.%d.%d | LED library Adafruit_NeoPixel\n", ESP.getSdkVersion(),
                  ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH);
}

// raw: suspend the LED task, then drive both strips straight from here.
void diag_raw()
{
    vTaskSuspend(Task1);
    print_versions();
    Serial.printf("[DIAG] LED task suspended. strip0 pin %u, %u px | strip1 pin %u, %u px\n",
                  strip0.getPin(), strip0.numPixels(), strip1.getPin(), strip1.numPixels());

    const uint32_t colours[] = {strip0.Color(60, 0, 0), strip0.Color(0, 60, 0), strip0.Color(0, 0, 60)};
    const char *names[] = {"RED", "GREEN", "BLUE"};
    for (int k = 0; k < 3; k++)
    {
        strip0.fill(colours[k]);
        strip1.fill(colours[k]);
        uint32_t t = micros();
        strip0.show();
        strip1.show();
        Serial.printf("[DIAG] show() %s, took %u us (225 px should take ~7000 us)\n", names[k], (unsigned)(micros() - t));
        delay(1500);
    }
    Serial.println("[DIAG] Blue stays on. Type 'auto' to resume normal operation.");
}

// pin: hold the data pins at a fixed level so you can measure them with a multimeter
// at the DIN of the FIRST LED of each strip. Reboot afterwards.
void diag_pin()
{
    vTaskSuspend(Task1);
    pinMode(RGB_PIN_BD, OUTPUT);
    pinMode(RGB_PIN_IC, OUTPUT);
    Serial.println("[DIAG] Data pins 13 and 12 HIGH for 10 s: measure DIN of the first LED vs GND (expect ~3.3 V)");
    digitalWrite(RGB_PIN_BD, HIGH);
    digitalWrite(RGB_PIN_IC, HIGH);
    delay(10000);
    Serial.println("[DIAG] Data pins LOW for 10 s (expect ~0 V)");
    digitalWrite(RGB_PIN_BD, LOW);
    digitalWrite(RGB_PIN_IC, LOW);
    delay(10000);
    Serial.println("[DIAG] Pin test done. Reboot the board to return to normal.");
}

void handle_serial_command(String cmd)
{
    cmd.trim();
    cmd.toLowerCase();
    if (cmd.length() == 0)
        return;

    int r, g, b, n;
    if (cmd == "on")
    {
        LED_all_on(255, 255, 255);
        Serial.println("[CMD] All LEDs ON (white, full). Note: ~290 LEDs full white can draw >15 A.");
        Serial.println("[CMD] If the board resets or LEDs go weird, use e.g. 'bright 40' or 'on 255 0 0'.");
    }
    else if (sscanf(cmd.c_str(), "on %d %d %d", &r, &g, &b) == 3)
    {
        LED_all_on(constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
        Serial.printf("[CMD] All LEDs ON (%d,%d,%d)\n", r, g, b);
    }
    else if (cmd == "off")
    {
        LED_all_off();
        Serial.println("[CMD] All LEDs OFF (type 'auto' to return to the model)");
    }
    else if (cmd == "raw")
        diag_raw();
    else if (cmd == "pin")
        diag_pin();
    else if (cmd == "auto")
    {
        vTaskResume(Task1); // in case 'raw' suspended it
        LED_auto();
        input_changed = true; // recalculate model so LEDs get fresh values
        Serial.println("[CMD] Back to normal model animation");
    }
    else if (sscanf(cmd.c_str(), "gain %d", &n) == 1)
    {
        led_gain = constrain(n, 1, 16);
        Serial.printf("[CMD] Model LED gain x%u (pixel level = 16 x intensity x gain, max 255; 1 = original)\n", led_gain);
    }
    else if (sscanf(cmd.c_str(), "bright %d", &n) == 1)
    {
        led_brightness = constrain(n, 0, 255);
        Serial.printf("[CMD] Brightness %u\n", led_brightness);
    }
    else if (cmd == "status")
        print_status();
    else
        print_help();
}

// Non-blocking: collects characters until Enter, OR until no new character
// has arrived for 100 ms (for serial monitors that send no line ending).
#define CMD_IDLE_TIMEOUT_MS 100
void poll_serial_commands()
{
    static String line;
    static uint32_t last_char_ms = 0;
    while (Serial.available())
    {
        char c = Serial.read();
        last_char_ms = millis();
        if (c == '\n' || c == '\r')
        {
            handle_serial_command(line);
            line = "";
        }
        else if (line.length() < 40)
            line += c;
    }
    if (line.length() > 0 && (millis() - last_char_ms) > CMD_IDLE_TIMEOUT_MS)
    {
        handle_serial_command(line);
        line = "";
    }
}

void loop()
{
    poll_serial_commands();
    /////////////////////////////////////////////
    // Serial2 is used to comm with other boards
    // The message always a numerical value representing the current net use of the other board
    // If a message is received, the value should be stored and a response has to be sent
    /////////////////////////////////////////////
    if (Serial2.available())
    {
        if (Serial2.read() == 'S')
        {
            String message = Serial2.readStringUntil('\n');
            int value = message.toFloat();
            DBG(DEBUG_INTERCONNECT, "[IC] Received S: '%s' -> %d\n", message.c_str(), value);
        }
        // external_community[2] = value;
        // external_values_changed = true;
    }

    if (Update_HWconfig() || input_changed || external_values_changed)
    {
        byte HWconfig_compressed[max_modules] = {0};

        for (byte i = 0; i < max_modules; i++)
        {
            HWconfig_compressed[i] = HWconfig[i][0];
        }
        for (byte i = 0; i < max_modules; i++)
        {
            for (byte j = 0; j < max_subobjects; j++)
                Subobjects[i][j] = bitRead(HWconfig[i][1], j);
        }

        model(HWconfig_compressed, Subobjects, led_array, kpis, kpi_values);

#if DEBUG_LED_VALUES
        for (byte i = 0; i < max_modules; i++)
        {
            short v = led_array[i];
            Serial.printf("[LED] Pos %u: raw 0x%03X | red %u | intensity %2u | dir %u | move %u | big %u | congestion %u\n",
                          i, (unsigned)(v & 0xFFF), get_red_leds(v), get_intensity(v),
                          bitRead(v, 8), bitRead(v, 9), bitRead(v, 10), bitRead(v, 11));
        }
        Serial.printf("[KPI] congestion/selfcons %u | cost %u | co2 %u | cost value %.2f\n",
                      kpis[0], kpis[1], kpis[2], kpi_values[1]);
#endif

        for (int i = 0; i < 8; i++)
        {
            LED_set(i);
        }

        esp_send_kpis(HWconfig_compressed, Subobjects, kpis, kpi_values);

        input_changed = false;
        external_values_changed = false;
    }
}

void Task1code(void *pvParameters)
{
    for (;;)
    {
        LED_task_cycle(); // normal animation, or the test colour when in test mode

        delay(200);
    }
}

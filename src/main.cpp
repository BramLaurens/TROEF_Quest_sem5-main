#include <WiFi.h>
#include <Arduino.h>
#include "global.h"

#include "EEPROM.hpp"
#include "LEDS.hpp"
#include "MODEL.hpp"
#include <esp_now.h>
#include "espnow_iomodule.hpp"

#define DEBUG_MAIN false

float kpi_values[3] = {0};
byte kpis[3] = {0};
bool Subobjects[max_modules][max_subobjects] = {0};
byte TempHWconfig[max_variables] = {0};

TaskHandle_t Task1;

void Task1code(void *pvParameters);

void setup()
{

    xTaskCreatePinnedToCore(
        Task1code, /* Task function. */
        "Task1",   /* name of task. */
        10000,     /* Stack size of task */
        NULL,      /* parameter of the task */
        1,         /* priority of the task */
        &Task1,    /* Task handle to keep track of created task */
        0);        /* pin task to core 0 */

    Wire.begin();

    // Debugging Serial port #1
    Serial.begin(115200);

    // Interconnect Serial port #2
    Serial2.begin(9600, SERIAL_8N1, IC_PIN_RX, IC_PIN_TX);
    pinMode(IC_PIN_ROLE, INPUT);

    // Set device as a Wi-Fi Station
    WiFi.mode(WIFI_STA);

    Serial.print("MAC-Adres: ");
    Serial.println(WiFi.macAddress());
    // Init ESP-NOW
    if (esp_now_init() != ESP_OK)
    {
        Serial.println("Error initializing ESP-NOW");
    }
    else
    {
        Serial.println("ESP-NOW Initialized");
    }

    // Once ESPNow is successfully Init, we will register for Send CB to
    // get the status of Trasnmitted packet
    esp_now_register_recv_cb(OnDataRecv);
    esp_now_register_send_cb(OnDataSent);

    // Register peer
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    // Add peer
    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("Failed to add peer");
    }
    else
    {
        Serial.println("Peer added");
    }

    Update_HWconfig();
    mcp.begin_I2C();

    Serial.println("led-setup");
    LED_Setup();

    Serial.println("led-update");

    strip0.clear();
    strip0.show();

    strip1.clear();
    strip1.show();

    Serial.println("setup-done");
    setup_esp();
}

void loop()
{
    /////////////////////////////////////////////
    // Serial2 is used to comm with other boards
    // The message always a numerical value representing the current net use of the other board
    // If a message is received, the value should be stored and a response has to be sent
    /////////////////////////////////////////////
    if (Serial2.available())
    {
        if (Serial2.read() == 'S')
        {
            Serial.println("Received S");
            String message = Serial2.readStringUntil('\n');
            Serial.println(message);

            int value = message.toFloat();
            Serial.println("Received");
            Serial.println(value);
        }
        // external_community[2] = value;
        // external_values_changed = true;
    }

    if (input_changed || Update_HWconfig() || external_values_changed)
    {
        // byte kpis[3] = {0};
        //  float kpi_values[3] = {0};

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

        if (DEBUG_MAIN)
        {
            Serial.println("kpi value 1" + String(kpis[1]));
            Serial.println("kpi value 2" + String(kpis[2]));
            Serial.println("kpi value 3" + String(kpis[3]));
            Serial.println("kpi value 1" + String(kpi_values[1]));
            Serial.println("kpi value 2" + String(kpi_values[2]));
            Serial.println("kpi value 3" + String(kpi_values[3]));
            Serial.println("led array [0] " + String(led_array[0]));
            Serial.println("led array [1] " + String(led_array[1]));
            Serial.println("led array [2] " + String(led_array[2]));
            Serial.println("led array [3] " + String(led_array[3]));
            Serial.println("led array [4] " + String(led_array[4]));
            Serial.println("led array [5] " + String(led_array[5]));
            Serial.println("led array [6] " + String(led_array[6]));
            Serial.println("led array [7] " + String(led_array[7]));
            Serial.println("led array [8] " + String(led_array[8]));
            Serial.println("ledslang =  " + String(led_array[9]));
            Serial.println("Total model detection");
        }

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
        LED_update_all();

        delay(200);
    }
}

#include <Arduino.h>
#include "global.h"
#include <esp_now.h>
#include <WiFi.h>

// object ids (house_id, ...) and DEBUG_ESPNOW live in global.h

#define max_send_attempts 10

void setup_esp();
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status);
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len);
void esp_send_kpis(byte ObjectId[9], bool Subobjects[9][6], byte kpis[3], float kpi_values[3]);

// Touch1 MAC-Adres: A8:42:E3:8F:86:50
// Touch2 MAC-Adres: A8:42:E3:8F:90:B8
// uint8_t broadcastAddress[] = {0xA8, 0x42, 0xE3, 0x8F, 0x86, 0x50}; // Touch1
uint8_t broadcastAddress[] = {0xA8, 0x42, 0xE3, 0x8F, 0x90, 0xB8}; // Touch2

typedef struct struct_message_1
{ // incomming message with kpi values
    byte Type;
    byte KPI_Congestion;
    byte KPI_Cost;
    float Cost;
    byte KPI_Co2;
    byte houses;
    byte windmills;
    byte grids;
    byte transformers;
    byte wps;
    byte accus;
    byte cars;
    byte solarpannels;
} struct_message_1;

typedef struct struct_message_2
{ // outgoing message with time and settings
    byte Type;
    byte Time;
    bool Hour_view;
    bool Congestion_active;
} struct_message_2;

// Create a struct_message called myData
static struct_message_1 myData1;
static struct_message_2 myData2;
esp_now_peer_info_t peerInfo;

// callback when data is sent
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
    DBG(DEBUG_ESPNOW, "[ESPNOW] Send status: %s\n", status == ESP_NOW_SEND_SUCCESS ? "delivered" : "FAILED");
}

void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len)
{
    memcpy(&myData2, incomingData, sizeof(myData2));

    DBG(DEBUG_ESPNOW, "[ESPNOW] Received %d bytes (struct %u), type %u\n", len, (unsigned)sizeof(myData2), myData2.Type);

    if (myData2.Type == 2)
    {
        hour = myData2.Time;
        hour_view = myData2.Hour_view;
        congestion_active = myData2.Congestion_active;

        DBG(DEBUG_ESPNOW, "[ESPNOW] hour %u | hour view %u | congestion %u\n", hour, hour_view, congestion_active);
    }
    input_changed = true;
}

void setup_esp()
{
    esp_err_t result = esp_now_register_send_cb(OnDataSent);
    DBG(DEBUG_ESPNOW, "[ESPNOW] Register send cb: %s (free heap %u)\n", esp_err_to_name(result), ESP.getFreeHeap());

    if (esp_now_register_recv_cb(OnDataRecv) != ESP_OK)
    {
        Serial.println("[BOOT] ERROR: failed to register ESP-NOW receive callback");
        return;
    }
}

void esp_send_kpis(byte ObjectId[9], bool Subobjects[9][6], byte kpis[3], float kpi_values[3])
{
    byte send_errors = 0;

    myData1.Type = 1;
    myData1.Cost = kpi_values[1];

    myData1.KPI_Congestion = kpis[0];
    myData1.KPI_Cost = kpis[1];
    myData1.KPI_Co2 = kpis[2];

    myData1.houses = 0;
    myData1.grids = 0;
    myData1.windmills = 0;
    myData1.cars = 0;
    myData1.solarpannels = 0;
    myData1.wps = 0;
    myData1.accus = 0;

    for (int i = 0; i < 9; i++) // check all modules
    {
        if (ObjectId[i] == house_id)
        {
            myData1.houses++;
            if (Subobjects[i][0])
                myData1.accus++;
            if (Subobjects[i][1])
                myData1.accus++;
            if (Subobjects[i][2])
                myData1.wps++;
            if (Subobjects[i][3])
                myData1.cars++;
            if (Subobjects[i][4])
                myData1.solarpannels++;
            if (Subobjects[i][5])
                myData1.solarpannels++;
        }
        else if (ObjectId[i] == windmill_id)
        {
            myData1.windmills++;
        }
        else if (ObjectId[i] == accu_id)
        {
            if (Subobjects[i][0])
                myData1.accus++;
            if (Subobjects[i][1])
                myData1.accus++;
            if (Subobjects[i][2])
                myData1.accus++;
            if (Subobjects[i][3])
                myData1.accus++;
        }
        else if (ObjectId[i] == grid_id)
        {
            myData1.grids++;
        }
    }
    // Calculate the size of the payload
    size_t payloadSize = sizeof(myData1);

    // Check if the payload size is within the ESP-NOW limit
    if (payloadSize > 250)
    {
        Serial.printf("[ESPNOW] ERROR: payload too large (%u bytes)\n", (unsigned)payloadSize);
    }
    else
    {
        esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *)&myData1, payloadSize);

        if (result == ESP_OK)
            DBG(DEBUG_ESPNOW, "[ESPNOW] KPIs sent: houses %u windmills %u grids %u accus %u solar %u cars %u wp %u\n",
                myData1.houses, myData1.windmills, myData1.grids, myData1.accus, myData1.solarpannels, myData1.cars, myData1.wps);
        else
            DBG(DEBUG_ESPNOW, "[ESPNOW] Send failed: %s\n", esp_err_to_name(result));
    }
    // Send message via ESP-NOW
}
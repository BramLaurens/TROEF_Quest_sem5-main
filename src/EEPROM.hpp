#ifndef EEPROM_H
#define EEPROM_H

#include "global.h"
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X08.h>
#include <Adafruit_MCP23X17.h>
Adafruit_MCP23X17 mcp;

#define MCP_ADDRESS 0x20

#define min_eeprom_adress 0x50
#define max_eeprom_adress 0x57

#define multiplexer0_adress 0x70
#define multiplexer1_adress 0x71

#define subobject_inputs 7 // number of IO-expander pins that are read per module

byte HWconfig[max_modules][max_variables] = {0};
byte NewHWconfig[max_variables] = {0};

void TCA9548A(uint8_t bus);
void writeEEPROM(int deviceaddress, byte eeaddress, byte data);
byte readEEPROM(int deviceaddress, byte eeaddress);
bool Write_HWconfig(byte channel, byte NewHWconfig[max_variables]);
bool Update_HWconfig();
void I2C_boot_scan();

// =====================================================================
//  Debug helpers: human readable names for objects and sub-objects
// =====================================================================

const char *object_name(byte id)
{
    switch (id)
    {
    case 0:
        return "Empty";
    case house_id:
        return "House";
    case grid_id:
        return "Grid/Transformer";
    case accu_id:
        return "Community battery";
    case windmill_id:
        return "Windmill";
    case 0xFF:
        return "READ ERROR (EEPROM returned 0xFF)";
    default:
        return "UNKNOWN id";
    }
}

// Sub-object meaning depends on the object (see calc_house() and the
// community-battery code in MODEL.hpp). Bit = IO-expander pin number.
const char *subobject_name(byte object_id, byte bit)
{
    if (object_id == accu_id)
    {
        static const char *accu_names[] = {"Battery 1", "Battery 2", "Battery 3", "Battery 4"};
        return bit < 4 ? accu_names[bit] : "unused input";
    }
    static const char *house_names[] = {"Home battery 1", "Home battery 2", "Heat pump (CV)",
                                        "E-car", "Solar panel 1", "Solar panel 2", "unused input"};
    return bit < subobject_inputs ? house_names[bit] : "?";
}

void print_subobject_list(byte object_id, byte bits)
{
    bool any = false;
    for (byte b = 0; b < subobject_inputs; b++)
    {
        if (bitRead(bits, b))
        {
            Serial.printf("%s%s", any ? ", " : "", subobject_name(object_id, b));
            any = true;
        }
    }
    if (!any)
        Serial.print("none");
}

// Called once per position per scan, only prints when something changed.
void report_position_change(byte pos, byte old_id, byte old_sub, byte new_id, byte new_sub)
{
#if DEBUG_OBJECTS
    if (old_id == new_id && old_sub == new_sub)
        return;

    if (old_id != new_id)
    {
        if (old_id != 0)
            Serial.printf("[OBJ] Pos %u: REMOVED %s (id %u)\n", pos, object_name(old_id), old_id);
        if (new_id != 0)
            Serial.printf("[OBJ] Pos %u: ADDED   %s (id %u)\n", pos, object_name(new_id), new_id);
    }
    else
    {
        // same object, only sub-objects changed
        byte diff = old_sub ^ new_sub;
        for (byte b = 0; b < subobject_inputs; b++)
        {
            if (bitRead(diff, b))
                Serial.printf("[OBJ] Pos %u %s: %s %s (input %u)\n", pos, object_name(new_id),
                              bitRead(new_sub, b) ? "+ ADDED  " : "- REMOVED", subobject_name(new_id, b), b);
        }
    }

    if (new_id != 0)
    {
        Serial.printf("[OBJ] Pos %u now: %s | sub-objects: ", pos, object_name(new_id));
        print_subobject_list(new_id, new_sub);
        Serial.printf(" (raw 0b%u%u%u%u%u%u%u)\n", bitRead(new_sub, 6), bitRead(new_sub, 5), bitRead(new_sub, 4),
                      bitRead(new_sub, 3), bitRead(new_sub, 2), bitRead(new_sub, 1), bitRead(new_sub, 0));
    }
#endif
}

// =====================================================================
//  I2C multiplexer
//  bus 0..7 -> mux 0x70 channel 0..7 (positions 0..7)
//  bus 8    -> mux 0x71 channel 0    (position 8, middle)
// =====================================================================

void TCA9548A(uint8_t bus)
{
    if (bus < 8)
    {
        Wire.beginTransmission(multiplexer0_adress);
        Wire.write(1 << bus); // send byte to select bus
        Wire.endTransmission();

        Wire.beginTransmission(multiplexer1_adress);
        Wire.write(0); // no channel selected
        Wire.endTransmission();
    }
    else if (bus < 16)
    {
        Wire.beginTransmission(multiplexer0_adress);
        Wire.write(0); // no channel selected
        Wire.endTransmission();

        Wire.beginTransmission(multiplexer1_adress);
        Wire.write(1 << (bus - 8)); // send byte to select bus
        Wire.endTransmission();
    }
    delay(10);
}

// One-time scan at boot: shows which hardware actually answers on the bus.
void I2C_boot_scan()
{
#if DEBUG_BOOT_SCAN
    Serial.println("[BOOT] ---- I2C scan ----");
    Wire.beginTransmission(multiplexer0_adress);
    byte m0 = Wire.endTransmission();
    Wire.beginTransmission(multiplexer1_adress);
    byte m1 = Wire.endTransmission();
    Serial.printf("[BOOT] Mux 0x70: %s | Mux 0x71: %s\n", m0 == 0 ? "OK" : "NOT FOUND", m1 == 0 ? "OK" : "NOT FOUND");

    for (byte pos = 0; pos < max_modules; pos++)
    {
        TCA9548A(pos);
        Wire.beginTransmission(min_eeprom_adress);
        byte ee = Wire.endTransmission();
        Wire.beginTransmission(MCP_ADDRESS);
        byte io = Wire.endTransmission();
        Serial.printf("[BOOT] Pos %u: EEPROM(0x50) %s | IO-expander(0x20) %s\n", pos,
                      ee == 0 ? "found" : "-", io == 0 ? "found" : "-");
    }
    Serial.println("[BOOT] ------------------");
#endif
}

// =====================================================================
//  EEPROM functions
// =====================================================================

void writeEEPROM(int deviceaddress, byte eeaddress, byte data)
{
    Wire.beginTransmission(deviceaddress);
    Wire.write(eeaddress);
    Wire.write(data);
    Wire.endTransmission();

    delay(15);
}

byte readEEPROM(int deviceaddress, byte eeaddress)
{
    Wire.beginTransmission(deviceaddress);

    // NOTE: sends a 2-byte (16-bit) address, but the modules use a 24C08 which
    // has 1-byte addressing (writeEEPROM above uses 1 byte). See notes.
    Wire.write((int)(eeaddress >> 8));   // MSB
    Wire.write((int)(eeaddress & 0xFF)); // LSB
    Wire.endTransmission();

    Wire.requestFrom(deviceaddress, 1);

    byte rdata = 0xFF;
    if (Wire.available())
        rdata = Wire.read();
    return rdata;
}

bool Write_HWconfig(byte channel, byte NewHWconfig[max_variables])
{
    byte error;
    TCA9548A(channel);                         // set i2c bus
    Wire.beginTransmission(min_eeprom_adress); // check if module is available
    error = Wire.endTransmission();
    if (error == 0) // module found
    {
        for (int j = 0; j < max_variables; j++) // check if the value needs to be skipped
        {
            if (NewHWconfig[j] != 255)
                writeEEPROM(min_eeprom_adress, j, NewHWconfig[j]);
        }
        return true; // done writing
    }
    else
    {
        return false; // error no module found
    }
}

/**
 * Scans all 9 positions.
 *  HWconfig[pos][0] = object id read from the module EEPROM
 *  HWconfig[pos][1] = sub-object bits read from the IO expander (bit = pin, 1 = present)
 * Returns true if anything changed. Prints an [OBJ] line per change.
 */
bool Update_HWconfig()
{
    bool ChangeAll = false;

    for (byte i = 0; i < max_modules; i++)
    {
        const byte old_id = HWconfig[i][0];
        const byte old_sub = HWconfig[i][1];

        TCA9548A(i); // set i2c bus

        // Test for a module EEPROM
        Wire.beginTransmission(min_eeprom_adress);
        byte mReadError = Wire.endTransmission();

        // Test for IO Expander
        Wire.beginTransmission(MCP_ADDRESS);
        byte ioReadError = Wire.endTransmission();

        if (mReadError == 0) // module found
        {
            for (int j = 0; j < (max_variables - 1); j++)
                HWconfig[i][j] = readEEPROM(min_eeprom_adress, j); // object id

            if (ioReadError == 0) // module has sub-object inputs
            {
                byte temp_byte = 0;
                for (byte j = 0; j < subobject_inputs; j++)
                {
                    mcp.pinMode(j, INPUT_PULLUP);
                    bitWrite(temp_byte, j, !mcp.digitalRead(j)); // input pulled low = sub-object present
                }
                HWconfig[i][max_variables - 1] = temp_byte;
            }
        }
        else // no module found
        {
            for (int j = 0; j < max_variables; j++)
                HWconfig[i][j] = 0;
        }

        if (HWconfig[i][0] != old_id || HWconfig[i][1] != old_sub)
        {
            ChangeAll = true;
            report_position_change(i, old_id, old_sub, HWconfig[i][0], HWconfig[i][1]);
        }
    }
    return ChangeAll;
}

#endif

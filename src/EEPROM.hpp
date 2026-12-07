#ifndef EEPROM_H
#define EEPROM_H

#include "global.h"
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X08.h>
#include <Adafruit_MCP23X17.h>
Adafruit_MCP23X17 mcp;

#define debug_EEPROM false
#define debug_EEPROM_detailed false
#define debug_IOE false

#define MCP_ADDRESS 0x20

#define min_eeprom_adress 0x50
#define max_eeprom_adress 0x57

#define multiplexer0_adress 0x70
#define multiplexer1_adress 0x71

byte HWconfig[max_modules][max_variables] = {0};
byte NewHWconfig[max_variables] = {0};

void TCA9548A(uint8_t bus);
void writeEEPROM(int deviceaddress, byte eeaddress, byte data);
byte readEEPROM(int deviceaddress, byte eeaddress);
bool Write_HWconfig(byte channel, byte NewHWconfig[max_variables]);
bool Update_HWconfig();

// EEPROM functions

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

bool Update_HWconfig()
{
    byte mReadError;  // Error code for reading EEPROM
    byte ioReadError; // Error code for reading IO Expander
    bool ChangeAll = false;
    bool Change[max_modules] = {0};
    byte New_HWconfig;

    for (byte i = 0; i < max_modules; i++)
    {
        TCA9548A(i); // set i2c bus

#if debug_EEPROM
        Serial.print("DEBUG_EEPROM: Testing EEPROMbus ");
        Serial.println(i);
#endif
        // Test for a module
        Wire.beginTransmission(min_eeprom_adress);
        mReadError = Wire.endTransmission();

        // Test for IO Expander
        Wire.beginTransmission(MCP_ADDRESS);
        ioReadError = Wire.endTransmission();

        if (mReadError == 0) // module found
        {
#if debug_EEPROM
            Serial.println(F("DEBUG_EEPROM: EEPROM detected");
#endif
            for (int j = 0; j < (max_variables - 1); j++)
            {
                New_HWconfig = readEEPROM(min_eeprom_adress, j); // get HWconfig byte
                if (New_HWconfig != HWconfig[i][j])              // check if byte has changed
                {
                    ChangeAll = true; // set changes flag for
                    Change[i] = true;
                    HWconfig[i][j] = New_HWconfig; // update HWconfig value
                }

#if debug_EEPROM_detailed
                Serial.print("DEBUG_EEPROM: Reading ee:");
                Serial.print(j);
                Serial.print(" value: ");
                Serial.println(New_HWconfig);
#endif

                // check other i2c EEPROMS on bus for extra info
            }

            if (ioReadError == 0)
            {
#if debug_IOE
                Serial.println(F("IOExpander detected"));
#endif
                // Set all IO to input on IO Expander
                for (int j = 0; j < 7; j++)
                {
                    mcp.pinMode(j, INPUT_PULLUP);
                }

                byte temp_byte = 0;
                // New_HWconfig[1] = 0;
                for (byte j = 0; j < 7; j++) // check hardware input module
                {
                    bool temp_bool = mcp.digitalRead(j);

#if debug_IOE
                    Serial.print("boolread: ");
                    Serial.println(F(temp_bool));
#endif
                    bitWrite(temp_byte, j, !temp_bool);
                }

                // Serial.println(temp_byte, BIN);
                if (temp_byte != HWconfig[i][(max_variables - 1)])
                {
                    ChangeAll = true; // set changes flag for
                    Change[(max_variables - 1)] = true;
                    HWconfig[i][(max_variables - 1)] = temp_byte; // update HWconfig value
                }
            }

#if debug_EEPROM
            if (Change[i])
            {
                Serial.println(F("DEBUG_EEPROM: Configuration Changed"));
                Serial.println();
            }
            else
            {
                Serial.println(F("DEBUG_EEPROM: Configuration Matched"));
                Serial.println();
            }
#endif
        }
        else // no module found
        {
            for (int j = 0; j < max_variables; j++)
            {
                New_HWconfig = 0;

                if (New_HWconfig != HWconfig[i][j]) // check if byte has changed
                {
                    ChangeAll = true; // set changes flag for
                    Change[i] = true;
                    HWconfig[i][j] = New_HWconfig; // update HWconfig value
                }

                if (debug_EEPROM_detailed)
                {
                    Serial.print("DEBUG_EEPROM: Reading ee:");
                    Serial.print(j);
                    Serial.print(" value: ");
                    Serial.println(HWconfig[i][j]);
                }
            }
            if (debug_EEPROM && Change[i])
            {
                Serial.println(F("DEBUG_EEPROM: Configuration Changed"));
                Serial.println();
            }
            else if (debug_EEPROM)
            {
                Serial.println(F("DEBUG_EEPROM: Configuration Matched"));
                Serial.println();
            }
        }
    }
    return ChangeAll;
}

#endif

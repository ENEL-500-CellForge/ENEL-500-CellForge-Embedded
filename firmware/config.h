#ifndef CONFIG_H
#define CONFIG_H
#include <stdint.h>

// ---- System ----
constexpr uint8_t  NUM_BAYS = 4;
constexpr uint32_t TICK_MS  = 100;   // control loop period

// ---- Limits (from the roadmap; tune on the bench) ----
constexpr int32_t MV_CUTOFF_CHARGING     = 4200;   // End of charge
constexpr int32_t MV_OVERVOLTAGE_FAULT   = 4300;   // Over-voltage fault
constexpr int32_t MV_CUTOFF_DISCHARGING  = 2800;   // End of discharge
constexpr int32_t MV_UNDERVOLTAGE_FAULT  = 2700;   // Under-voltage fault
constexpr int32_t MV_VREF                = 2400;   // DAC output for 1500 mA discharge
// TODO: Figure out where VREF is connected
constexpr int32_t V_PRESENT_MV           = 500;    // cell "inserted" above this
constexpr int32_t TEMP_STOP_DC           = 450;    // Stop charging/discharging above this (in tenths of degC, aka 45.0 degC)
constexpr int32_t TEMP_CONTINUE_DC       = 400;    // Resume charging/discharging below this (in tenths of degC, aka 40.0 degC)
constexpr int32_t MA_DISCHARGING         = 1500;   
constexpr int32_t MA_CHARGING            = 1000;   
// TODO: Should this be the same as the discharging current?
constexpr int32_t MA_OVERCURRENT_FAULT   = 1700;

// ---- Pins (TODO: fill in from the schematic) ----

// I2C pins (shared by all I2C devices)
constexpr uint8_t PIN_SCL = 21;
constexpr uint8_t PIN_SDA = 22;

// Digital output charge enable pins (1 = on, 0 = off)
constexpr uint8_t PIN_CHARGE_EN[NUM_BAYS] = {16, 17, 18, 19};

// Analog input charge pins from TP5100 (1 = charging, 0 = off), used for charge status LED 
constexpr uint8_t PIN_CHARGE_LED[NUM_BAYS] = {25, 27, 33, 35};

// Analog input standby pins for each bay (1 = standby, 0 = off)
constexpr uint8_t PIN_STDBY_LED[NUM_BAYS] = {36, 26, 32, 34};

// Thermistor ready pin (1 = ready, 0 = not ready)
// TODO: Verify usage
constexpr uint8_t PIN_THERM_READY = 14;

// LCD screen pins
constexpr uint8_t PIN_LCD_RESET     = 2
constexpr uint8_t PIN_LCD_SPI_MOSI  = 4             
constexpr uint8_t PIN_LCD_SPI_CS    = 5
constexpr uint8_t PIN_LCD_SPI_CLK   = 15
constexpr uint8_t PIN_LCD_BACKLIGHT = 23

// TODO: Verify what this is and usage
constexpr uint8_t PIN_LCD_DC        = 13




// I2C addresses
constexpr uint8_t INA219_DISCHARGE_ADDR[NUM_BAYS] = {0x40, 0x41, 0x42, 0x43}; // Discharging circuit
constexpr uint8_t INA219_BATTERY_ADDR[NUM_BAYS]   = {0x44, 0x45, 0x46, 0x47}; // Input to battery (output from TP5100)
constexpr uint8_t INA219_INPUT_ADDR[NUM_BAYS]     = {0x4C, 0x4D, 0x4E, 0x4F}; // Input to TP5100


#endif
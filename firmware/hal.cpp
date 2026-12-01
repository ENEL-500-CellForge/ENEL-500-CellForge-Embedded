#include "hal.h"
#include "config.h"
#include <Arduino.h>



void hal_init() {
  // TODO: Wire.begin(), pinMode() for enable pins and CHRG/STDBY inputs

  // Initialize I2C
  Wire.begin(PIN_SDA, PIN_SCL);

  // Initialize input and output pins
  pinMode(PIN_THERM_READY, INPUT);

  for (uint8_t i = 0; i < NUM_BAYS; i++) {
    pinMode(PIN_CHARGE_EN[i], OUTPUT);
    pinMode(PIN_CHARGE_LED[i], INPUT);
    pinMode(PIN_STDBY_LED[i], INPUT);
  }

  // TODO: Initialize SPI pins as needed for LCD (MOSI, CS, CLK, RESET, BACKLIGHT, DC)
  // TODO: init INA219 (x NUM_BAYS) and ADS1115
}

Inputs hal_read(uint8_t bay, uint32_t now_ms) {
  Inputs in{};
  in.now_ms = now_ms;
  // TODO: in.voltage_mv  <- INA219 for this bay
  // TODO: in.current_ma  <- INA219 for this bay
  // TODO: in.temp_dc     <- ADS1115 + thermistor conversion
  // TODO: in.chrg/stdby  <- digitalRead() (check polarity: probably active-low)
  // TODO: in.armed / in.id_confirmed <- from network task (shared state)
  (void)bay;
  return in;
}

void hal_write(uint8_t bay, const Outputs& out) {
  // digitalWrite charge enable
  out.charge_en ? digitalWrite(PIN_CHARGE_EN[bay], HIGH) : digitalWrite(PIN_CHARGE_EN[bay], LOW);

  // TODO: Discharge enable/disable (need to figure out how to set Vref)
  out.discharge_en ? // finish this based on what we need to do

  // TODO: set discharge current (Vref DAC) from out.discharge_ma
  (void)bay; (void)out;
}
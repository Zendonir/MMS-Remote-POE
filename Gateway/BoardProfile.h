#pragma once
#include <Arduino.h>
#if CONFIG_IDF_TARGET_ESP32P4
// Waveshare ESP32-P4-POE-ETH, 40-pin header Rev1.1. Select the specific board variant.
constexpr uint8_t PIN_SDA=7,PIN_SCL=8,FLOW_PIN=16,SPIT_PIN=17,FAST_PIN=14,AIR_PIN=15,MANUAL_PIN=6;
constexpr char BOARD_PROFILE[]="Waveshare ESP32-P4-POE-ETH";
constexpr bool HAS_WIFI_AP=false;
#elif CONFIG_IDF_TARGET_ESP32
// Direct-mount I2C level shifter: TXD2/IO17 -> LV3, RXD2/IO5 -> LV4.
// GPIO5 is a strapping pin; I2C pull-up must hold it high at reset.
constexpr uint8_t PIN_SDA=17,PIN_SCL=5;
constexpr char BOARD_PROFILE[]="WT32-ETH01";
constexpr bool HAS_WIFI_AP=true;
#else
#error Unsupported MCU: select WT32-ETH01 or Waveshare ESP32-P4-POE-ETH
#endif

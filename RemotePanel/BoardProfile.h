#pragma once
#include <Arduino.h>
// P4 mechanical encoders: accept half-cycle detents; WT32 retains full-cycle decoding.
#if CONFIG_IDF_TARGET_ESP32P4
constexpr uint8_t FLOW_EDGES=2, SPIT_EDGES=2;
// Waveshare ESP32-P4-POE-ETH, 40-pin header Rev1.1. Select the specific board variant.
constexpr uint8_t PIN_SDA=7,PIN_SCL=8,FLOW_A=16,FLOW_B=18,SPIT_A=17,SPIT_B=19,FAST_PIN=14,AIR_PIN=15,MANUAL_PIN=6;
constexpr uint8_t FLOW_SW=20,SPIT_SW=21;
constexpr uint8_t TFT_SCK=27,TFT_MOSI=32,TFT_RST=26,TFT_DC=23,TFT_CS=22;
// ST7789 VCC and BL use 3V3, not GPIO; old I2C OLED pins are unused on P4.
constexpr char BOARD_PROFILE[]="Waveshare ESP32-P4-POE-ETH";
constexpr bool HAS_WIFI_AP=false;
#elif CONFIG_IDF_TARGET_ESP32
constexpr uint8_t FLOW_EDGES=4, SPIT_EDGES=4;
constexpr uint8_t PIN_SDA=32,PIN_SCL=33,FLOW_A=36,FLOW_B=35,SPIT_A=39,SPIT_B=15,FAST_PIN=14,AIR_PIN=4,MANUAL_PIN=17;
constexpr char BOARD_PROFILE[]="WT32-ETH01";
constexpr bool HAS_WIFI_AP=true;
#else
#error Unsupported MCU: select WT32-ETH01 or Waveshare ESP32-P4-POE-ETH
#endif

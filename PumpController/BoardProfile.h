#pragma once
#include <stdint.h>
// Reconstructed hardware mapping. D3 STEP is directly toggled by Timer1 ISR.
// Changing STEP requires corresponding AVR port changes in app AND bootloader.
constexpr uint8_t PIN_DIR=2, PIN_STEP=3, PIN_EN=4, PIN_AIR_IN=5, PIN_COOLANT=6, PIN_COOLANT_2=7, PIN_AIR=8, PIN_LIQ=9, PIN_LED=12;
static_assert(PIN_STEP==3,"STEP uses fixed PD3 in AVR ISR");

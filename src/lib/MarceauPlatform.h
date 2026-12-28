#ifndef __MarceauPlatform_h__
#define __MarceauPlatform_h__

// The board-specific parts Marceau needs: the WiFi library, restarting the
// board and reading the free heap.
//
// Supported:
//   ESP32                    Arduino core 2.x or 3.x
//   ESP8266                  Arduino core 3.x
//   Raspberry Pi Pico W and Pico 2 W (RP2040 / RP2350 with the CYW43 WiFi
//                            chip), using the arduino-pico core by Earle
//                            Philhower (ARDUINO_ARCH_RP2040 covers both chips)
//   AVR (Arduino Uno etc.)   serial only. With 2KB of RAM there's no space for
//                            anything else, so the buffers are smaller too
//
// MARCEAU_WIFI is defined on the boards that have WiFi.

#include "Arduino.h"

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #define MARCEAU_ESP8266 1
#elif defined(ESP32)
  #include <WiFi.h>
  #define MARCEAU_ESP32 1
#elif defined(ARDUINO_ARCH_RP2040)
  #include <WiFi.h>
  #define MARCEAU_RP2040 1
#elif defined(ARDUINO_ARCH_AVR)
  #define MARCEAU_AVR 1
#else
  #error "Marceau supports ESP32, ESP8266, the Raspberry Pi Pico W / Pico 2 W (arduino-pico core) and AVR"
#endif

#ifndef MARCEAU_AVR
  #define MARCEAU_WIFI 1
#endif

#ifdef MARCEAU_WIFI
inline void marceauRestart(){
#if defined(MARCEAU_RP2040)
  rp2040.reboot();
#else
  ESP.restart();
#endif
}

inline uint32_t marceauFreeHeap(){
#if defined(MARCEAU_RP2040)
  return rp2040.getFreeHeap();
#else
  return ESP.getFreeHeap();
#endif
}
#endif //MARCEAU_WIFI

#endif

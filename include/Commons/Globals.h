#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include "System/effects.h"

#define DEBUG

#ifdef DEBUG
#define DEBUG_PRINTLN(x)    \
  {                         \
    Serial.print("[");      \
    Serial.print(millis()); \
    Serial.print("] [");    \
    Serial.print(__func__); \
    Serial.print("]: ");    \
    Serial.println(x);      \
  }
#define DEBUG_PRINTF(format, ...)                                                    \
{                                                                                    \
  Serial.print("[");                                                                 \
  Serial.print(millis());                                                            \
  Serial.print("] [");                                                               \
  Serial.print(__func__);                                                            \
  Serial.print("]: ");                                                               \
  if (format && strlen(format) > 0) {                                                \
    Serial.printf(format, ##__VA_ARGS__);                                            \
  }                                                                                  \
  Serial.println();                                                                  \
}
#else
#define DEBUG_PRINTLN(x)
#define DEBUG_PRINTF(format, ...)
#endif

char *getID();
void ScanI2C();

void startLittleFS();
void loadDevSettings();
void formatSettings();
void loadSettings();
void saveSettings();


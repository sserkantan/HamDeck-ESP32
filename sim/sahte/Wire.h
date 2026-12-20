#pragma once
#include "Arduino.h"
struct TwoWire { bool begin(int sda = -1, int scl = -1, uint32_t f = 0); void end(); void setClock(uint32_t) {} void setTimeOut(int) {}
  void beginTransmission(uint8_t a); size_t write(uint8_t b); uint8_t endTransmission(bool stop = true); uint8_t requestFrom(int a, int n); int available(); int read(); };
extern TwoWire Wire;

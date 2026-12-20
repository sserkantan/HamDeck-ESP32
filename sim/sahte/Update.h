#pragma once
#include "Arduino.h"
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
#define U_FLASH 0
struct UpdateClass { bool began = false; size_t got = 0; bool begin(size_t = UPDATE_SIZE_UNKNOWN, int = U_FLASH) { began = true; got = 0; return true; } size_t write(uint8_t* b, size_t n) { got += n; return n; } bool end(bool = false) { began = false; return true; } void abort() { began = false; } bool hasError() { return false; } int getError() { return 0; } const char* errorString() { return "ok"; } bool isRunning() { return began; } size_t progress() { return got; } bool isFinished() { return true; } void printError(Print&) {} };
extern UpdateClass Update;

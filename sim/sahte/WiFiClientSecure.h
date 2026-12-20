#pragma once
#include "WiFi.h"
struct WiFiClientSecure : WiFiClient { bool sws = false; void setInsecure() {} void setHandshakeTimeout(int) {} bool connect(const char* host, uint16_t port) override; bool connect(const char* host, uint16_t port, int32_t) { return connect(host, port); } void stop() override; bool connected() override; int available() override; int read() override; int read(uint8_t* b, size_t n) override; size_t print(const char* s) override; size_t write(const uint8_t* b, size_t n) override; using Client::write; };

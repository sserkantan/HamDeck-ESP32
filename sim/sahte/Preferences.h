#pragma once
#include "Arduino.h"
struct Preferences { std::string ns; bool begin(const char* n, bool ro = false) { (void)ro; ns = n; return true; } void end() {}
  bool isKey(const char* k) { return sim::nvs.count(ns + "/" + k) > 0; } bool clear() { for (auto it = sim::nvs.begin(); it != sim::nvs.end();) { if (it->first.rfind(ns + "/", 0) == 0) it = sim::nvs.erase(it); else ++it; } return true; }
  std::string get(const char* k, const std::string& d) { auto it = sim::nvs.find(ns + "/" + k); return it == sim::nvs.end() ? d : it->second; } void put(const char* k, const std::string& v) { sim::nvs[ns + "/" + k] = v; }
  uint8_t getUChar(const char* k, uint8_t d = 0) { return (uint8_t)atoi(get(k, std::to_string(d)).c_str()); } size_t putUChar(const char* k, uint8_t v) { put(k, std::to_string(v)); return 1; }
  uint16_t getUShort(const char* k, uint16_t d = 0) { return (uint16_t)atoi(get(k, std::to_string(d)).c_str()); } size_t putUShort(const char* k, uint16_t v) { put(k, std::to_string(v)); return 2; } bool remove(const char* k) { return sim::nvs.erase(ns + "/" + k) > 0; }
  uint32_t getULong(const char* k, uint32_t d = 0) { return (uint32_t)strtoul(get(k, std::to_string(d)).c_str(), nullptr, 10); } size_t putULong(const char* k, uint32_t v) { put(k, std::to_string(v)); return 4; }
  float getFloat(const char* k, float d = 0) { char b[40]; snprintf(b, sizeof b, "%.6f", (double)d); return (float)atof(get(k, b).c_str()); } size_t putFloat(const char* k, float v) { char b[40]; snprintf(b, sizeof b, "%.6f", (double)v); put(k, b); return 4; }
  double getDouble(const char* k, double d = 0) { char b[40]; snprintf(b, sizeof b, "%.10f", d); return atof(get(k, b).c_str()); } size_t putDouble(const char* k, double v) { char b[40]; snprintf(b, sizeof b, "%.10f", v); put(k, b); return 8; }
  size_t getString(const char* k, char* out, size_t n) { std::string v = get(k, ""); snprintf(out, n, "%s", v.c_str()); return v.size(); } size_t putString(const char* k, const char* v) { put(k, v); return strlen(v); }
  size_t getBytesLength(const char* k) { return get(k, "").size(); } size_t getBytes(const char* k, void* out, size_t n) { std::string v = get(k, ""); size_t m = std::min(n, v.size()); memcpy(out, v.data(), m); return m; } size_t putBytes(const char* k, const void* p, size_t n) { put(k, std::string((const char*)p, n)); return n; } };

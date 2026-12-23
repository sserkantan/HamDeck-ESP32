#pragma once
#include "FS.h"
namespace sim { extern bool fsFormatted; extern size_t fsTotal; extern bool fsMountFail, fsBlank; }
#ifndef SIM_PARTITION
#define SIM_PARTITION
typedef struct { uint32_t size; } esp_partition_t;
enum { ESP_PARTITION_TYPE_DATA = 1 }; enum { ESP_PARTITION_SUBTYPE_DATA_FAT = 0x81 };
inline const esp_partition_t* esp_partition_find_first(int, int, const char*) { static esp_partition_t p = {9900000}; return &p; }
inline int esp_partition_read(const esp_partition_t*, size_t, void* dst, size_t n) { memset(dst, sim::fsBlank ? 0xFF : 0x5A, n); return 0; }
#endif
struct F_Fat { bool begin(bool fmt = false) { if (!sim::fsMountFail) return true; if (fmt) { sim::files.clear(); sim::fsFormatted = true; sim::fsMountFail = false; return true; } return false; } void end() {} bool format() { sim::files.clear(); sim::fsFormatted = true; return true; } bool exists(const char* p) { return sim::files.count(p) > 0; } bool mkdir(const char*) { return true; } bool rmdir(const char*) { return true; }
  size_t totalBytes() { return sim::fsTotal; } size_t usedBytes() { size_t n = 0; for (auto& f : sim::files) n += f.second.size(); return n; } size_t freeBytes() { const size_t u = usedBytes(); return u >= sim::fsTotal ? 0 : sim::fsTotal - u; }
  bool remove(const char* p) { return sim::files.erase(p) > 0; } bool rename(const char* a, const char* b) { auto it = sim::files.find(a); if (it == sim::files.end()) return false; sim::files[b] = it->second; sim::files.erase(a); return true; }
  File open(const char* p, const char* mode = "r") { if (mode[0] == 'a') { File f; f.path = p; sim::files[p]; f.ok = true; return f; } if (mode[0] == 'w') { File f; f.path = p; sim::files[p].clear(); f.ok = true; return f; } return File::openPath(p); } };
extern F_Fat FFat;

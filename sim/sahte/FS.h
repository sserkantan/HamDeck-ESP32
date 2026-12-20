#pragma once
#include "Arduino.h"
#include <set>
namespace sim { extern std::map<std::string, std::string> files; }
struct File { std::string path; bool ok = false; bool dir = false; size_t pos = 0; std::vector<std::string> kids; size_t ki = 0; bool seek(uint32_t p) { pos = p; return true; }
  operator bool() const { return ok; } size_t size() const { auto it = sim::files.find(path); return it == sim::files.end() ? 0 : it->second.size(); }
  size_t read(uint8_t* b, size_t n) { auto& d = sim::files[path]; size_t k = std::min(n, d.size() - pos); memcpy(b, d.data() + pos, k); pos += k; return k; }
  size_t write(const uint8_t* b, size_t n) { sim::files[path].append((const char*)b, n); return n; } void close() { ok = false; } void flush() {}
  bool isDirectory() const { return dir; } const char* name() const { const size_t s = path.rfind('/'); return path.c_str() + (s == std::string::npos ? 0 : s + 1); } const char* path_() const { return path.c_str(); }
  static File openPath(const std::string& p) { File f; f.path = p; if (sim::files.count(p)) { f.ok = true; return f; } std::set<std::string> k; const std::string pre = p + "/";
    for (auto& e : sim::files) if (e.first.compare(0, pre.size(), pre) == 0) { const size_t s = e.first.find('/', pre.size()); k.insert(e.first.substr(0, s)); }
    if (!k.empty()) { f.ok = f.dir = true; f.kids.assign(k.begin(), k.end()); } return f; }
  File openNextFile() { while (ki < kids.size()) { File f = openPath(kids[ki++]); if (f) return f; } return File(); } };

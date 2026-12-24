// web_on.h : web simülatöründe çizimden önce gereken bildirimler (gövdeleri web_ana.inc'te)
#pragma once
#include <ctime>
#include <string>
#define WEB_CALL "N0CALL"
const long WEB_T0 = 1797778200;                           // 2026-12-20 14:50 UTC: örnek verilerin anı (ornek_uret.py ile aynı)
struct SimTask;
void webTaskNew(SimTask* t, void (*fn)(void*), void* arg);
void webToTask(SimTask* t);
void webToMain(SimTask* t);
struct tm* webLocaltime(const time_t* t, struct tm* r);
std::string webTile(const std::string& url);
std::string webPlanes();
void webDxc();
std::string webDxcHist();
void webAprs();
void webDmrOpen();

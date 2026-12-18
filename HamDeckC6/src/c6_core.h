// SPDX-License-Identifier: GPL-3.0-or-later
// =====================================================================================================
// HamDeck yardımcı kartı (ESP32-C6): bağlantının C6 tarafındaki mantığı
//
// Donanıma dokunmaz: baytlar onByte() ile girer, write geri çağrısıyla çıkar, saat dışarıdan verilir.
// Bu sayede aynı kod hem kartta (HamDeckC6.ino) hem bilgisayardaki simülatörde ("sahte C6") çalışır;
// S3 yazılımının testleri gerçek C6 mantığına karşı koşar.
// Tasarım: docs/BAGLANTI_PROTOKOLU.md bölüm 4, 5 (sistem modülü), 7 ve 8.1 (bu hattan güncelleme).
// =====================================================================================================
#ifndef HAMDECK_C6_CORE_H
#define HAMDECK_C6_CORE_H

#include "link_proto.h"
#include "link_audio.h"
#include <stdio.h>

struct C6Core {
  typedef void (*WriteFn)(const uint8_t* data, size_t n, void* ctx);

  // ayarlar
  const char* fwVersion = "0.0.0";
  const char* boardName = "ESP32-C6";
  uint16_t    modules = 0;                               // bit: 1 << lk::M_RADIO vb. (takılı ve çalışan modüller)
  uint32_t    features = 0;
  WriteFn     write = nullptr;
  void*       ctx = nullptr;
  // Güncelleme kancaları (bölüm 8.1). Kartta Arduino'nun Update kitaplığına, simülatörde sahte belleğe bağlanır.
  // updBegin boşsa C6 "güncellenebilir" özelliğini duyurmaz ve güncelleme isteklerini reddeder.
  bool (*updBegin)(uint32_t size, void* ctx) = nullptr;                // yedek bölümü hazırla
  bool (*updWrite)(const uint8_t* data, size_t n, void* ctx) = nullptr;
  bool (*updEnd)(void* ctx) = nullptr;                                 // bitir ve açılış bölümünü değiştir
  void (*updAbort)(void* ctx) = nullptr;

  // durum
  lk::Deframer rx;
  uint8_t  wireBuf[lk::MAX_WIRE], rawBuf[lk::MAX_RAW];   // (C6'da iç RAM bol; S3 tarafı bunları PSRAM'den ayırır)
  uint8_t  txRaw[300], txWire[320];                      // sistem mesajları kısa; büyük yükler ileride ayrı tamponla
  uint8_t  lastResp[320];                                // son yanıt: aynı SIRA yinelenirse iş yeniden yapılmaz, bu yollanır
  size_t   lastRespLen = 0;
  uint8_t  lastSeq = 0, lastMod = 0xFF, lastMsg = 0xFF, evSeq = 0;
  bool     linked = false, restartAsked = false, restartToLoader = false;
  uint32_t lastReqMs = 0, lastPulseMs = 0, bootMs = 0;
  uint32_t requests = 0, repeats = 0, rejects = 0;
  uint16_t errorFlags = 0;
  uint8_t  ptt = 0;
  uint32_t freeHeap = 0;
  // GPS (bölüm 5, modül 2): alıcının baytları gpsByte() ile girer; sağlama toplamı tutan cümleler S3'e aktarılır.
  // gpsSetBaud boşsa GPS yok sayılır. Hız bilinmez: veri gelip cümle çıkmıyorsa sıradaki hız denenir (S3'teki kuralın aynısı).
  void (*gpsSetBaud)(uint32_t baud, void* ctx) = nullptr;
  static constexpr int GPS_BAUDS = 6;
  uint8_t  gpsBaudIdx = 0, gpsSeq = 0;
  bool     gpsLocked = false, gpsOpened = false;
  char     gpsLine[100];
  int      gpsLen = 0;
  uint32_t gpsBytes = 0, gpsGood = 0, gpsBad = 0, gpsConsecBad = 0, gpsScanMs = 0, gpsScanBytes = 0, gpsGoodMs = 0, gpsLastByteMs = 0, gpsStatMs = 0, gpsSent = 0;

  static uint32_t gpsBaudOf(int i) {
    static const uint32_t B[GPS_BAUDS] = {9600, 38400, 115200, 4800, 19200, 57600};
    return B[i % GPS_BAUDS];
  }
  uint32_t gpsBaud() const { return gpsBaudOf(gpsBaudIdx); }

  static bool nmeaOk(const char* s) {                    // "$....*hh": $ ile * arasının XOR'u
    if (s[0] != '$') return false;
    uint8_t x = 0;
    const char* c = s + 1;
    while (*c && *c != '*') x ^= (uint8_t)*c++;
    if (*c != '*') return false;
    auto hex = [](char h) { return (h >= '0' && h <= '9') ? h - '0' : (h >= 'A' && h <= 'F') ? h - 'A' + 10 : (h >= 'a' && h <= 'f') ? h - 'a' + 10 : -1; };
    const int a = hex(c[1]), b = a < 0 ? -1 : hex(c[2]);
    return a >= 0 && b >= 0 && c[3] == 0 && (uint8_t)(a * 16 + b) == x;
  }

  void gpsOpen(uint32_t nowMs) {
    if (!gpsSetBaud) return;
    gpsSetBaud(gpsBaud(), ctx);
    gpsOpened = true;
    gpsLocked = false;
    gpsLen = 0;
    gpsConsecBad = 0;
    gpsScanMs = nowMs;
    gpsScanBytes = gpsBytes;
  }

  void gpsByte(uint8_t ch, uint32_t nowMs) {
    gpsBytes++;
    gpsLastByteMs = nowMs;
    if ((ch < 0x09) || (ch > 0x0D && ch < 0x20) || ch > 0x7E) gpsConsecBad++;
    if (ch == '$') gpsLen = 0;
    if (ch == '\r' || ch == '\n') {
      if (gpsLen > 0) {
        gpsLine[gpsLen] = 0;
        if (nmeaOk(gpsLine)) {
          gpsGood++;
          gpsConsecBad = 0;
          gpsGoodMs = nowMs;
          if (!gpsLocked) {
            gpsLocked = true;
            char t[60];
            snprintf(t, sizeof(t), "GPS: %lu baud ile okunuyor", (unsigned long)gpsBaud());
            log(t);
          }
          if (linked) {                                  // cümleyi olduğu gibi aktar
            uint8_t p[110];
            lk::Writer w(p, sizeof(p));
            w.str(lk::GPSN_TEXT, gpsLine);
            send(lk::T_STREAM, lk::M_GPS, lk::GPS_NMEA, gpsSeq++, p, w.len, false);
            gpsSent++;
          }
        } else { gpsBad++; gpsConsecBad++; }
      }
      gpsLen = 0;
    } else if (gpsLen < (int)sizeof(gpsLine) - 1) {
      gpsLine[gpsLen++] = (char)ch;
    } else {                                             // çok uzun: bozuk
      gpsLen = 0;
      gpsBad++;
      gpsConsecBad++;
    }
  }

  void gpsTick(uint32_t nowMs) {
    if (!gpsOpened) return;
    if (!gpsLocked && (int32_t)(nowMs - gpsScanMs) >= 2500) {
      if (gpsBytes - gpsScanBytes >= 20) {               // veri var ama cümle yok: sıradaki hız
        gpsBaudIdx = (uint8_t)((gpsBaudIdx + 1) % GPS_BAUDS);
        gpsOpen(nowMs);
      } else { gpsScanMs = nowMs; gpsScanBytes = gpsBytes; }      // hiç ya da çok az veri: aynı hızda bekle
    } else if (gpsLocked && gpsConsecBad >= 32 && (int32_t)(nowMs - gpsGoodMs) >= 6000 && (int32_t)(nowMs - gpsLastByteMs) < 1000) {
      gpsLocked = false;                                 // uzun süredir yalnızca bozuk veri: hızı yeniden ara
      gpsConsecBad = 0;
      gpsScanMs = nowMs;
      gpsScanBytes = gpsBytes;
    }
    if (linked && (int32_t)(nowMs - gpsStatMs) >= 2000) {
      gpsStatMs = nowMs;
      uint8_t p[40];
      lk::Writer w(p, sizeof(p));
      w.u32(lk::GPSS_BAUD, gpsBaud());
      w.u32(lk::GPSS_GOOD, gpsGood);
      w.u32(lk::GPSS_BAD, gpsBad);
      w.u8(lk::GPSS_LOCKED, gpsLocked ? 1 : 0);
      w.u32(lk::GPSS_BYTES, gpsBytes);
      send(lk::T_EVENT, lk::M_GPS, lk::GPS_STATUS, evSeq++, p, w.len, false);
    }
  }

  // Ses sınaması (bölüm 5.1; telsiz modülü gelmeden hattın sesi taşıyıp taşımadığını ölçer).
  // audTx*: C6 -> S3 sınama tonu (0x30). audRx: S3'ten gelen sesin (0x31) ölçümü; dökümü saniyede bir 0x3F ile gider.
  bool          audTxOn = false, audRxLogged = false;
  uint32_t      audTxNextMs = 0, audTxEndMs = 0, audTxFrames = 0, audRxStatMs = 0, audPttAsked = 0;
  uint8_t       audSeq = 0;
  lk::ToneGen   audTone;
  lk::AudioMeter audRx;

  void audTxStop() {
    audTxOn = false;
  }

  void audStats(bool done) {
    uint8_t p[64];
    lk::Writer w(p, sizeof(p));
    w.u32(lk::AUS_FRAMES, audRx.frames);
    w.u32(lk::AUS_LOST, audRx.lost);
    w.u32(lk::AUS_UNDER, audRx.under);
    w.u32(lk::AUS_GAP_MS, audRx.gapMaxMs);
    w.u32(lk::AUS_LEVEL_MIN, (uint32_t)(audRx.levelMin == 0x7FFFFFFF ? 0 : audRx.levelMin));
    w.u32(lk::AUS_PEAK, audRx.peak);
    w.u32(lk::AUS_FREQ, audRx.freq());
    w.u8(lk::AUS_DONE, done ? 1 : 0);
    send(lk::T_EVENT, lk::M_RADIO, lk::RADIO_AUDIO_STATS, evSeq++, p, w.len, false);
  }

  // S3'ten gelen ses parçası (akış, onaysız)
  void audOnFrame(const lk::Frame& f, uint32_t nowMs) {
    uint32_t counter = 0, ptt = 0;
    const uint8_t* pcm = nullptr;
    size_t n = 0;
    if (!lk::tlvU32(f.payload, f.len, lk::AUD_COUNTER, &counter) || !lk::tlvFind(f.payload, f.len, lk::AUD_PCM, &pcm, &n) || n < 2 || (n & 1)) return;
    if (lk::tlvU32(f.payload, f.len, lk::AUD_PTT, &ptt) && ptt != 0 && audPttAsked++ == 0) log("ses: PTT istendi ama bu yazilimda telsiz yok; yok sayildi");
    if (!audRx.active) { audRxStatMs = nowMs; audRxLogged = false; }
    audRx.onFrame(counter, pcm, n, nowMs);
  }

  void audTick(uint32_t nowMs) {
    if (audTxOn) {
      if (!linked || (int32_t)(nowMs - audTxEndMs) >= 0) audTxStop();
      for (int burst = 0; audTxOn && burst < 8 && (int32_t)(nowMs - audTxNextMs) >= 0; burst++) {      // 5 ms'de bir parça; geride kaldıysa en çok 8'ini art arda
        uint8_t p[180];
        lk::Writer w(p, sizeof(p));
        w.u32(lk::AUD_COUNTER, audTone.counter);
        uint8_t pcm[lk::AUDIO_FRAME * 2];
        audTone.frame(pcm);
        w.put(lk::AUD_PCM, pcm, sizeof(pcm));
        send(lk::T_STREAM, lk::M_RADIO, lk::RADIO_AUDIO_RX, audSeq++, p, w.len, false);
        audTxFrames++;
        audTxNextMs += lk::AUDIO_FRAME_MS;
      }
      if (audTxOn && (int32_t)(nowMs - audTxNextMs) > 200) audTxNextMs = nowMs;      // çok geride: yetişmeye çalışma
    }
    if (audRx.active) {
      const bool ended = (int32_t)(nowMs - audRx.lastMs) > 500;                        // akış bitti
      if (ended || (int32_t)(nowMs - audRxStatMs) >= 1000) {
        audRxStatMs = nowMs;
        if (linked) audStats(ended);
        if (ended) {
          char t[64];
          snprintf(t, sizeof(t), "ses alindi: %lu parca, kayip %lu, kesinti %lu", (unsigned long)audRx.frames, (unsigned long)audRx.lost, (unsigned long)audRx.under);
          log(t);
          audRx.reset();
        }
      }
    }
  }

  // güncelleme durumu
  bool        updating = false, updDone = false;
  uint32_t    updSize = 0, updWritten = 0, updLastMs = 0, updCount = 0;
  uint8_t     updWant[32], updError = lk::U_OK;
  char        updVersion[24] = "";
  lk::Sha256  updSha;
  static constexpr uint32_t UPD_IDLE_MS = 15000;                   // bu kadar süre veri gelmezse yarım güncelleme bırakılır

  void updStop(uint8_t why) {
    if (updating && updAbort) updAbort(ctx);
    updating = false;
    updError = why;
  }

  void begin(uint32_t nowMs) {
    rx.begin(wireBuf, rawBuf);
    bootMs = nowMs;
    lastPulseMs = nowMs;
    linked = false;
  }

  void send(uint8_t type, uint8_t module, uint8_t msg, uint8_t seq, const uint8_t* payload, size_t plen, bool keep) {
    const size_t n = lk::frameBuild(type, module, msg, seq, payload, plen, txRaw, sizeof(txRaw), txWire, sizeof(txWire));
    if (n == 0) return;
    if (keep) { memcpy(lastResp, txWire, n); lastRespLen = n; }
    if (write) write(txWire, n, ctx);
  }

  void reject(const lk::Frame& f, uint8_t reason) {
    uint8_t p[8];
    lk::Writer w(p, sizeof(p));
    w.u8(lk::REJ_REASON, reason);
    if (reason == lk::R_VERSION) w.u8(lk::REJ_PROTO, lk::PROTO_VERSION);
    rejects++;
    send(lk::T_REJECT, f.module, f.msg, f.seq, p, w.len, true);
  }

  // Hata ayıklama satırı: S3 bunu kendi seri portuna aktarır
  void log(const char* text) {
    uint8_t p[260];
    lk::Writer w(p, sizeof(p));
    w.str(lk::LOG_TEXT, text);
    send(lk::T_EVENT, lk::M_SYSTEM, lk::SYS_LOG, evSeq++, p, w.len, false);
  }

  void handle(const lk::Frame& f, uint32_t nowMs) {
    if (f.type == lk::T_STREAM) {                        // akış: onaysız, yanıtsız
      if (f.module == lk::M_RADIO && f.msg == lk::RADIO_AUDIO_TX) audOnFrame(f, nowMs);
      return;
    }
    if (f.type != lk::T_REQUEST) return;                 // bunun dışında C6 yalnızca isteklere yanıt verir
    requests++;
    lastReqMs = nowMs;
    if (lastRespLen && f.seq == lastSeq && f.module == lastMod && f.msg == lastMsg) {      // yinelenen istek (yanıt kaybolmuş)
      repeats++;
      if (write) write(lastResp, lastRespLen, ctx);
      return;
    }
    lastSeq = f.seq; lastMod = f.module; lastMsg = f.msg;
    if (f.module == lk::M_RADIO && f.msg == lk::RADIO_AUDIO_TEST) {     // ses sınaması: C6 ton yollasın / dursun
      uint32_t mode = 0, freq = 1000, secs = 10;
      lk::tlvU32(f.payload, f.len, lk::AUT_MODE, &mode);
      lk::tlvU32(f.payload, f.len, lk::AUT_FREQ, &freq);
      lk::tlvU32(f.payload, f.len, lk::AUT_SECONDS, &secs);
      uint8_t st = 0;
      if (mode == 0) audTxStop();
      else if (mode == 1 && freq >= 100 && freq <= 4000 && secs >= 1 && secs <= 60) {
        audTone.begin(freq, 6000);
        audTxOn = true;
        audTxFrames = 0;
        audTxNextMs = nowMs;
        audTxEndMs = nowMs + secs * 1000;
      } else st = 1;
      uint8_t q[8];
      lk::Writer wq(q, sizeof(q));
      wq.u8(lk::AUT_STATUS, st);
      send(lk::T_RESPONSE, f.module, f.msg, f.seq, q, wq.len, true);
      return;
    }
    if (f.module != lk::M_SYSTEM) {                      // bunun dışında yalnızca sistem modülü var
      reject(f, (modules & (1u << f.module)) ? lk::R_UNKNOWN_MSG : lk::R_NO_MODULE);
      return;
    }
    uint8_t p[120];
    lk::Writer w(p, sizeof(p));
    if (f.msg >= lk::SYS_UPDATE_BEGIN && f.msg <= lk::SYS_UPDATE_STATE && updBegin == nullptr) { reject(f, lk::R_UNKNOWN_MSG); return; }
    switch (f.msg) {
      case lk::SYS_UPDATE_BEGIN: {
        uint32_t size = 0;
        const uint8_t* sha = nullptr;
        size_t shaLen = 0;
        if (updating) updStop(lk::U_OK);                 // yeni BAŞLA yarım kalanı siler
        updDone = false;
        updVersion[0] = 0;
        lk::tlvStr(f.payload, f.len, lk::UPD_VERSION, updVersion, sizeof(updVersion));
        uint8_t st = lk::U_OK;
        if (!lk::tlvU32(f.payload, f.len, lk::UPD_SIZE, &size) || size < 1024 || !lk::tlvFind(f.payload, f.len, lk::UPD_SHA, &sha, &shaLen) || shaLen != 32) st = lk::U_BAD_SIZE;
        else if (!updBegin(size, ctx)) st = lk::U_NO_SPACE;
        if (st == lk::U_OK) {
          memcpy(updWant, sha, 32);
          updSize = size;
          updWritten = 0;
          updSha.begin();
          updating = true;
          updLastMs = nowMs;
        }
        updError = st;
        w.u8(lk::UPD_STATUS, st);
        w.u16(lk::UPD_CHUNK, (uint16_t)lk::UPD_CHUNK_MAX);
        send(lk::T_RESPONSE, f.module, f.msg, f.seq, p, w.len, true);
        return;
      }
      case lk::SYS_UPDATE_DATA: {
        uint8_t st = lk::U_OK;
        if (!updating) st = lk::U_STATE;
        else if (f.len < 5 || f.len - 4 > lk::UPD_CHUNK_MAX) st = lk::U_BAD_SIZE;
        else {
          const uint32_t off = (uint32_t)f.payload[0] | ((uint32_t)f.payload[1] << 8) | ((uint32_t)f.payload[2] << 16) | ((uint32_t)f.payload[3] << 24);
          const size_t n = f.len - 4;
          updLastMs = nowMs;
          if (off == updWritten) {                       // beklenen parça. (Başka konum: yazılmaz; yanıt beklenen konumu söyler)
            if (updWritten + n > updSize) st = lk::U_BAD_SIZE;
            else if (!updWrite || !updWrite(f.payload + 4, n, ctx)) st = lk::U_WRITE;
            else { updSha.update(f.payload + 4, n); updWritten += (uint32_t)n; }
            if (st != lk::U_OK) updStop(st);
          }
        }
        w.u8(lk::UPD_STATUS, st);
        w.u32(lk::UPD_NEXT, updWritten);
        send(lk::T_RESPONSE, f.module, f.msg, f.seq, p, w.len, true);
        return;
      }
      case lk::SYS_UPDATE_END: {
        uint8_t st = lk::U_OK;
        if (!updating) st = lk::U_STATE;
        else if (updWritten != updSize) st = lk::U_INCOMPLETE;
        else {
          uint8_t got[32];
          updSha.finish(got);
          if (memcmp(got, updWant, 32) != 0) st = lk::U_SHA;
          else if (!updEnd || !updEnd(ctx)) st = lk::U_FINISH;
        }
        if (st == lk::U_OK) {                            // özet doğru, bölüm değişti: yanıt gitsin, sonra yeni yazılımla aç
          updating = false;
          updDone = true;
          updCount++;
          updError = lk::U_OK;
          restartAsked = true;
          restartToLoader = false;
        } else if (st != lk::U_STATE) updStop(st);
        w.u8(lk::UPD_STATUS, st);
        send(lk::T_RESPONSE, f.module, f.msg, f.seq, p, w.len, true);
        return;
      }
      case lk::SYS_UPDATE_STATE:
        w.u8(lk::UPD_STATE, updating ? 1 : 0);
        w.u32(lk::UPD_NEXT, updWritten);
        w.u32(lk::UPD_TOTAL, updSize);
        w.u8(lk::UPD_STATUS, updError);
        send(lk::T_RESPONSE, f.module, f.msg, f.seq, p, w.len, true);
        return;
      case lk::SYS_HELLO: {
        uint32_t proto = 0;
        if (!lk::tlvU32(f.payload, f.len, lk::HELLO_PROTO, &proto) || proto != lk::PROTO_VERSION) { linked = false; reject(f, lk::R_VERSION); return; }
        w.u8(lk::HELLO_PROTO, lk::PROTO_VERSION);
        w.str(lk::HELLO_FW, fwVersion);
        w.u16(lk::HELLO_MODULES, modules);
        w.u32(lk::HELLO_FEATURES, features | (updBegin ? lk::FEAT_UPDATE : 0u) | lk::FEAT_AUDIO_TEST);
        w.str(lk::HELLO_BOARD, boardName);
        linked = true;
        send(lk::T_RESPONSE, f.module, f.msg, f.seq, p, w.len, true);
        return;
      }
      case lk::SYS_PULSE:
        send(lk::T_RESPONSE, f.module, f.msg, f.seq, nullptr, 0, true);
        return;
      case lk::SYS_RESTART: {
        uint32_t how = 0;
        lk::tlvU32(f.payload, f.len, 1, &how);           // alan 1: 0 olağan, 1 önyükleyiciye
        restartAsked = true;
        restartToLoader = how == 1;
        send(lk::T_RESPONSE, f.module, f.msg, f.seq, nullptr, 0, true);
        return;
      }
      default:
        reject(f, lk::R_UNKNOWN_MSG);
        return;
    }
  }

  void onByte(uint8_t b, uint32_t nowMs) {
    if (rx.feed(b)) handle(rx.frame, nowMs);
  }

  // Ana döngüden: saniyede bir nabız olayı; S3 3 saniye susarsa "bağlı değil"
  void tick(uint32_t nowMs) {
    if (linked && (int32_t)(nowMs - lastReqMs) > 3000) linked = false;
    gpsTick(nowMs);
    audTick(nowMs);
    if (updating && (int32_t)(nowMs - updLastMs) > (int32_t)UPD_IDLE_MS) {     // S3 yarıda bıraktı: eski yazılım yerinde, yarım olan atılır
      updStop(lk::U_TIMEOUT);
      log("guncelleme yarida kaldi (veri gelmedi); eski yazilim yerinde");
    }
    if ((int32_t)(nowMs - lastPulseMs) >= 1000) {
      lastPulseMs = nowMs;
      uint8_t p[40];
      lk::Writer w(p, sizeof(p));
      w.u32(lk::PULSE_UPTIME_S, (nowMs - bootMs) / 1000u);
      w.u8(lk::PULSE_PTT, ptt);
      w.u16(lk::PULSE_ERRORS, errorFlags);
      w.u32(lk::PULSE_FREE_HEAP, freeHeap);
      send(lk::T_EVENT, lk::M_SYSTEM, lk::SYS_PULSE, evSeq++, p, w.len, false);
    }
  }
};

#endif

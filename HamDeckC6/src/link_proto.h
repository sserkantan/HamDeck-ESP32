// SPDX-License-Identifier: GPL-3.0-or-later
// =====================================================================================================
// S3 - C6 bağlantı protokolü: ortak tanımlar ve çerçeve kodu                           protokol sürümü 1
//
// Bu dosyanın BİREBİR AYNISI iki yazılımda da durur:
//   EVBoard_AirRadar/src/link_proto.h   (ESP32-S3, ekran kartı)
//   HamDeckC6/src/link_proto.h          (ESP32-C6, yardımcı kart)
// Otomatik derleme ikisini karşılaştırır; birini değiştirince ötekine kopyalayın.
// Arduino'ya bağımlı değildir (simülatörde de derlenir).
//
// Çerçeve (bölüm 3):   ham = TÜR MODÜL MESAJ SIRA [TLV alanları ...] CRC_L CRC_H
//                      hat = COBS(ham) 0x00
// CRC16-CCITT (0x1021, başlangıç 0xFFFF; "123456789" -> 0x29B1), küçük bayt önce. Sayılar little-endian.
// =====================================================================================================
#ifndef HAMDECK_LINK_PROTO_H
#define HAMDECK_LINK_PROTO_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace lk {

const uint8_t  PROTO_VERSION = 1;
const uint32_t BAUD = 921600;
const size_t   MAX_PAYLOAD = 1094;                       // ham çerçeve en çok 1100 bayt (4 başlık + yük + 2 CRC)
const size_t   MAX_RAW = 1100;
const size_t   MAX_WIRE = MAX_RAW + MAX_RAW / 254 + 2;   // COBS eki + sondaki 0x00

// TÜR
enum : uint8_t { T_REQUEST = 1, T_RESPONSE = 2, T_EVENT = 3, T_STREAM = 4, T_REJECT = 5 };
// MODÜL
enum : uint8_t { M_SYSTEM = 0, M_RADIO = 1, M_GPS = 2, M_MEASURE = 3, M_SENSORS = 4 };
// Sistem mesajları (MODÜL 0)
enum : uint8_t { SYS_HELLO = 0x01, SYS_PULSE = 0x02, SYS_RESTART = 0x03, SYS_UPDATE_BEGIN = 0x10, SYS_UPDATE_DATA = 0x11,
                 SYS_UPDATE_END = 0x12, SYS_UPDATE_STATE = 0x13, SYS_LOG = 0x20 };
// Ret nedenleri (TÜR 5; alan 1 = neden)
enum : uint8_t { R_UNKNOWN_MSG = 1, R_OUT_OF_RANGE = 2, R_NO_MODULE = 3, R_BUSY = 4, R_VERSION = 5 };

// TANIŞMA alanları. İstek: 1 = protokol sürümü. Yanıt: aşağıdakiler.
enum : uint8_t { HELLO_PROTO = 1, HELLO_FW = 2, HELLO_MODULES = 3, HELLO_FEATURES = 4, HELLO_BOARD = 5 };
// NABIZ olayı (C6 -> S3, saniyede bir) alanları
enum : uint8_t { PULSE_UPTIME_S = 1, PULSE_PTT = 2, PULSE_ERRORS = 3, PULSE_SUPPLY_MV = 4, PULSE_FREE_HEAP = 5 };
// GÜNLÜK olayı: alan 1 = metin
enum : uint8_t { LOG_TEXT = 1 };
// Ret: alan 1 = neden, alan 2 = (sürüm uyuşmazlığında) karşı tarafın protokol sürümü
enum : uint8_t { REJ_REASON = 1, REJ_PROTO = 2 };

// GPS modülü (MODÜL 2). 0x10 / 0x11 (hesaplanmış konum ve uydular) ileride; şimdilik C6 sağlama toplamı tutan
// NMEA cümlelerini olduğu gibi aktarır (TÜR 4 akış), S3 kendi çözücüsüyle okur.
enum : uint8_t { GPS_POSITION = 0x10, GPS_SATS = 0x11, GPS_NMEA = 0x20, GPS_STATUS = 0x21 };
enum : uint8_t { GPSN_TEXT = 1 };                                                        // NMEA akışı: alan 1 = cümle ("$...*hh")
enum : uint8_t { GPSS_BAUD = 1, GPSS_GOOD = 2, GPSS_BAD = 3, GPSS_LOCKED = 4, GPSS_BYTES = 5 };     // DURUM olayı (2 saniyede bir)

// Telsiz modülü (MODÜL 1): ses akışı (bölüm 5.1). 16 kHz, 16 bit, tek kanal; 5 ms'lik parça = 80 örnek = 160 bayt.
// Akış parçaları onaylanmaz; kaybolan parça yinelenmez. Alan 1 = örnek sayacı (parçanın ilk örneğinin sırası).
enum : uint8_t { RADIO_AUDIO_RX = 0x30, RADIO_AUDIO_TX = 0x31, RADIO_AUDIO_TEST = 0x3E, RADIO_AUDIO_STATS = 0x3F };
enum : uint8_t { RADIO_CHANNEL = 0x17, RADIO_STATE = 0x20 };                            // kanal isteği; gönderme durumu olayı
enum : uint8_t { RCH_CHANNEL = 1, RCH_STATUS = 1, RCH_NOW = 2 };                         // KANAL: istek 1 = kanal (1..16); yanıt 1 = durum (0 tamam, 1 sınır dışı, 2 gönderme sürüyor), 2 = şimdiki kanal
enum : uint8_t { RST_PTT = 1, RST_LEFT_MS = 2, RST_CHANNEL = 3, RST_WHY = 4 };           // DURUM olayı: değişince ve gönderirken 250 ms'de bir
enum : uint8_t { TXW_NONE = 0, TXW_TIMEOUT = 1, TXW_NO_AUDIO = 2, TXW_LINK = 3, TXW_UPDATE = 4 };      // gönderme neden bitti (0: S3 bıraktı)
const uint32_t RADIO_TOT_MS = 10000;                     // tek gönderim en çok bu kadar sürer (kullanıcı kararı, 2026-12-23); C6 uygular
const uint32_t RADIO_KEYER_TOT_MS = 30000;               // hafızalı keyer gönderimi (PTT bayrağı 2) en çok bu kadar (kullanıcı kararı, 2026-12-24); C6 uygular
const int      RADIO_CHANNELS = 16;
enum : uint8_t { AUD_COUNTER = 1, AUD_PCM = 2, AUD_PTT = 3, AUD_OUT = 4 };      // ses parçası (0x30 / 0x31). PTT: 0 bırak, 1 bas-konuş, 2 hafızalı keyer; OUT: 0 / yok GPIO18, 1 PCM5102
enum : uint8_t { AUT_MODE = 1, AUT_FREQ = 2, AUT_SECONDS = 3, AUT_STATUS = 1 };           // SINAMA isteği (0x3E): kip 0 dur, 1 C6 ton yollasın, 2 C6 ses girişini (ADC) yollasın; kip 2 yinelenince süresi uzar
enum : uint8_t { AUS_FRAMES = 1, AUS_LOST = 2, AUS_UNDER = 3, AUS_GAP_MS = 4, AUS_LEVEL_MIN = 5, AUS_PEAK = 6, AUS_FREQ = 7, AUS_DONE = 8 };   // C6'nın aldığı sesin dökümü (0x3F, saniyede bir)
const int AUDIO_RATE = 16000, AUDIO_FRAME = 80, AUDIO_FRAME_MS = 5;

// TANIŞMA yanıtındaki özellik bitleri (HELLO_FEATURES)
const uint32_t FEAT_UPDATE = 1u << 0;                    // C6 bu hattan güncellenebilir (bölüm 8.1)
const uint32_t FEAT_AUDIO_TEST = 1u << 1;                // C6 hat üzerinden ses sınamasını bilir (ton yollar, gelen sesi ölçer)
const uint32_t FEAT_AUDIO_IN = 1u << 2;                  // C6'nın telsizden ses girişi var (kip 2)
const uint32_t FEAT_RADIO_TX = 1u << 3;                  // C6 telsizin kanalını ve PTT'sini sürer, giden sesi mikrofon girişine verir
const uint32_t FEAT_RADIO_KEYER = 1u << 4;               // C6 PTT bayrağı 2'yi (keyer, 30 s) bilir
const uint32_t FEAT_RADIO_DAC = 1u << 5;                 // C6 giden sesi PCM5102'den de verebilir (AUD_OUT 1; alan yoksa GPIO18)

// ---------- C6'nın S3 üzerinden güncellenmesi (bölüm 8.1) ----------
// BAŞLA  isteği: TLV  1 = boyut (u32), 2 = SHA-256 (32 bayt), 3 = sürüm metni.   Yanıt: UPD_STATUS, UPD_CHUNK.
// VERİ   isteği: TLV DEĞİL (alan boyu 255'i aşar):  konum (u32, küçük bayt önce) + en çok UPD_CHUNK_MAX bayt.
//                Yanıt: UPD_STATUS, UPD_NEXT (C6'nın beklediği konum; S3 buna göre sürer ya da geri sarar).
// BİTİR  isteği: boş. Yanıt: UPD_STATUS. U_OK ise C6 yanıtı yolladıktan sonra yeni yazılımla yeniden başlar.
// DURUM  isteği: boş. Yanıt: UPD_STATE (0 boşta, 1 alıyor), UPD_NEXT, UPD_TOTAL, UPD_STATUS (son hata).
enum : uint8_t { UPD_SIZE = 1, UPD_SHA = 2, UPD_VERSION = 3 };                              // BAŞLA isteği
enum : uint8_t { UPD_STATUS = 1, UPD_NEXT = 2, UPD_CHUNK = 3, UPD_STATE = 4, UPD_TOTAL = 5 };    // yanıtlar
enum : uint8_t { U_OK = 0, U_BAD_SIZE = 1, U_NO_SPACE = 2, U_STATE = 3, U_WRITE = 4, U_INCOMPLETE = 5, U_SHA = 6, U_FINISH = 7, U_TIMEOUT = 8 };
const size_t UPD_CHUNK_MAX = 1024;

// ---------- CRC16-CCITT ----------
inline uint16_t crc16(const uint8_t* d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= (uint16_t)d[i] << 8;
    for (int b = 0; b < 8; b++) c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
  }
  return c;
}

// ---------- SHA-256 (güncelleme dosyasının özeti; FIPS 180-4) ----------
// "abc" -> ba7816bf 8f01cfea 414140de 5dae2223 b00361a3 96177a9c b410ff61 f20015ad
struct Sha256 {
  uint32_t h[8];
  uint8_t  blk[64];
  uint64_t total;
  size_t   fill;
  static uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
  void begin() {
    static const uint32_t init[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au, 0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    memcpy(h, init, sizeof(h));
    total = 0;
    fill = 0;
  }
  void block(const uint8_t* p) {
    static const uint32_t K[64] = {
      0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
      0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
      0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
      0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
      0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
      0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};
    uint32_t w[64];
    for (int i = 0; i < 16; i++) w[i] = ((uint32_t)p[4 * i] << 24) | ((uint32_t)p[4 * i + 1] << 16) | ((uint32_t)p[4 * i + 2] << 8) | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
      const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; i++) {
      const uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
      const uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
      hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
  }
  void update(const uint8_t* d, size_t n) {
    total += n;
    while (n) {
      size_t k = 64 - fill;
      if (k > n) k = n;
      memcpy(blk + fill, d, k);
      fill += k; d += k; n -= k;
      if (fill == 64) { block(blk); fill = 0; }
    }
  }
  void finish(uint8_t out[32]) {
    const uint64_t bits = total * 8;
    const uint8_t one = 0x80, zero = 0;
    update(&one, 1);
    while (fill != 56) update(&zero, 1);
    uint8_t len[8];
    for (int i = 0; i < 8; i++) len[i] = (uint8_t)(bits >> (56 - 8 * i));
    update(len, 8);
    for (int i = 0; i < 8; i++) { out[4 * i] = (uint8_t)(h[i] >> 24); out[4 * i + 1] = (uint8_t)(h[i] >> 16); out[4 * i + 2] = (uint8_t)(h[i] >> 8); out[4 * i + 3] = (uint8_t)h[i]; }
  }
};

// ---------- COBS ----------
// Dönüş: yazılan bayt (sondaki 0x00 dahil DEĞİL); sığmazsa 0.
inline size_t cobsEncode(const uint8_t* in, size_t n, uint8_t* out, size_t cap) {
  size_t o = 1, codeAt = 0;
  uint8_t code = 1;
  if (cap < 1) return 0;
  for (size_t i = 0; i < n; i++) {
    if (in[i] == 0) {
      out[codeAt] = code;
      codeAt = o;
      if (o >= cap) return 0;
      o++;
      code = 1;
    } else {
      if (o >= cap) return 0;
      out[o++] = in[i];
      if (++code == 0xFF) {
        out[codeAt] = code;
        codeAt = o;
        if (o >= cap) return 0;
        o++;
        code = 1;
      }
    }
  }
  out[codeAt] = code;
  return o;
}

// in: 0x00'sız kodlanmış blok. Dönüş: çözülen bayt; bozuksa ya da sığmazsa 0.
inline size_t cobsDecode(const uint8_t* in, size_t n, uint8_t* out, size_t cap) {
  size_t i = 0, o = 0;
  while (i < n) {
    const uint8_t code = in[i++];
    if (code == 0 || i + (size_t)(code - 1) > n) return 0;
    for (uint8_t k = 1; k < code; k++) {
      if (o >= cap) return 0;
      out[o++] = in[i++];
    }
    if (code != 0xFF && i < n) {
      if (o >= cap) return 0;
      out[o++] = 0;
    }
  }
  return o;
}

// ---------- TLV yazıcı ----------
struct Writer {
  uint8_t* buf;
  size_t   cap, len;
  bool     ok;
  Writer(uint8_t* b, size_t c) : buf(b), cap(c), len(0), ok(true) {}
  void put(uint8_t tag, const void* data, size_t n) {
    if (n > 255 || len + 2 + n > cap) { ok = false; return; }
    buf[len++] = tag;
    buf[len++] = (uint8_t)n;
    if (n) memcpy(buf + len, data, n);
    len += n;
  }
  void u8(uint8_t tag, uint8_t v) { put(tag, &v, 1); }
  void u16(uint8_t tag, uint16_t v) { const uint8_t b[2] = {(uint8_t)v, (uint8_t)(v >> 8)}; put(tag, b, 2); }
  void u32(uint8_t tag, uint32_t v) { const uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)}; put(tag, b, 4); }
  void str(uint8_t tag, const char* s) { size_t n = strlen(s); put(tag, s, n > 255 ? 255 : n); }
};

// ---------- TLV okuyucu ----------
// Tanınmayan etiket atlanır (yeni alan eski yazılımı bozmaz).
inline bool tlvFind(const uint8_t* p, size_t n, uint8_t tag, const uint8_t** val, size_t* len) {
  size_t i = 0;
  while (i + 2 <= n) {
    const uint8_t t = p[i], l = p[i + 1];
    if (i + 2 + l > n) return false;                     // bozuk alan
    if (t == tag) { *val = p + i + 2; *len = l; return true; }
    i += 2 + (size_t)l;
  }
  return false;
}

inline bool tlvU32(const uint8_t* p, size_t n, uint8_t tag, uint32_t* out) {
  const uint8_t* v;
  size_t l;
  if (!tlvFind(p, n, tag, &v, &l) || l == 0 || l > 4) return false;
  uint32_t x = 0;
  for (size_t i = 0; i < l; i++) x |= (uint32_t)v[i] << (8 * i);
  *out = x;
  return true;
}

inline bool tlvStr(const uint8_t* p, size_t n, uint8_t tag, char* out, size_t cap) {
  const uint8_t* v;
  size_t l;
  if (cap == 0 || !tlvFind(p, n, tag, &v, &l)) return false;
  if (l > cap - 1) l = cap - 1;
  memcpy(out, v, l);
  out[l] = 0;
  for (size_t i = 0; i < l; i++) if ((uint8_t)out[i] < 32 || (uint8_t)out[i] > 126) out[i] = '?';     // dışarıdan gelen metin: yalnızca yazdırılabilir ASCII
  return true;
}

// ---------- çerçeve ----------
struct Frame {
  uint8_t        type, module, msg, seq;
  const uint8_t* payload;
  size_t         len;
};

// Hatta gidecek baytları (sondaki 0x00 dahil) out'a yazar. raw: en az 6 + plen baytlık çalışma alanı.
// Dönüş: bayt sayısı; sığmazsa 0.
inline size_t frameBuild(uint8_t type, uint8_t module, uint8_t msg, uint8_t seq, const uint8_t* payload, size_t plen,
                         uint8_t* raw, size_t rawCap, uint8_t* out, size_t cap) {
  if (plen > MAX_PAYLOAD || rawCap < plen + 6) return 0;
  raw[0] = type; raw[1] = module; raw[2] = msg; raw[3] = seq;
  if (plen) memcpy(raw + 4, payload, plen);
  const uint16_t c = crc16(raw, plen + 4);
  raw[plen + 4] = (uint8_t)c;
  raw[plen + 5] = (uint8_t)(c >> 8);
  const size_t n = cobsEncode(raw, plen + 6, out, cap);
  if (n == 0 || n >= cap) return 0;
  out[n] = 0;
  return n + 1;
}

// Hattan gelen baytları çerçevelere ayırır. İki tampon dışarıdan verilir (S3'te PSRAM'den, C6'da sabit).
struct Deframer {
  uint8_t* wire;                                         // kodlanmış baytlar (MAX_WIRE)
  uint8_t* raw;                                          // çözülmüş çerçeve (MAX_RAW)
  size_t   n;
  bool     overflow;
  uint32_t good, badCrc, badCobs, tooLong, tooShort;
  Frame    frame;
  Deframer() : wire(nullptr), raw(nullptr), n(0), overflow(false), good(0), badCrc(0), badCobs(0), tooLong(0), tooShort(0) { frame = Frame(); }
  void begin(uint8_t* wireBuf, uint8_t* rawBuf) { wire = wireBuf; raw = rawBuf; n = 0; overflow = false; }
  // true: frame geçerli bir çerçeve tutuyor (bir sonraki feed çağrısına kadar)
  bool feed(uint8_t b) {
    if (wire == nullptr || raw == nullptr) return false;
    if (b != 0) {
      if (n < MAX_WIRE) wire[n++] = b; else overflow = true;
      return false;
    }
    const size_t len = n;
    const bool over = overflow;
    n = 0;
    overflow = false;
    if (over) { tooLong++; return false; }
    if (len == 0) return false;                          // art arda 0x00: boş, hata sayılmaz
    const size_t r = cobsDecode(wire, len, raw, MAX_RAW);
    if (r == 0) { badCobs++; return false; }
    if (r < 6) { tooShort++; return false; }
    const uint16_t got = (uint16_t)raw[r - 2] | ((uint16_t)raw[r - 1] << 8);
    if (crc16(raw, r - 2) != got) { badCrc++; return false; }
    frame.type = raw[0]; frame.module = raw[1]; frame.msg = raw[2]; frame.seq = raw[3];
    frame.payload = raw + 4;
    frame.len = r - 6;
    good++;
    return true;
  }
  uint32_t errors() const { return badCrc + badCobs + tooLong + tooShort; }
};

}  // namespace lk

#endif

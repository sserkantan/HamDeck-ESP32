// SPDX-License-Identifier: GPL-3.0-or-later
// konsol.h - seri konsol satırlarının kopyası (5.74; siteye günlük gönderme: 83_site_gunluk.ino)
//
// Bu dosyadan sonra "Serial" adı `konsol` nesnesidir: yazılan her şey önce buradan geçer, sonra değişmeden seri porta gider.
// Kopya PSRAM'deki halkada durur (KONSOL_BOY); dolunca en eski satır atılır. Halka yoksa (gönderme kapalı) yalnızca seri porta yazılır.
//
// GİZLİLİK: süzgeç (KONSOL_KURAL ve konsolSuz) satır halkaya girerken çalışır, yani gizli bilgi halkada hiç durmaz. Yeni bir Serial satırı
// eklerken bak: ağ adı, konum, mesaj metni, parola, dokunulan yer (klavyede parolayı ele verir), OGN verisi varsa buraya kural yaz.
// Seri porta yazılan metin süzülmez.
//
// Çökme: son satırlar RTC belleğinde de durur (yeniden başlamada silinmez); beklenmedik yeniden başlamadan sonra "once> " ile halkaya alınır.
#pragma once
#include <Arduino.h>
#include <ctype.h>
#include <stdarg.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

const uint32_t KONSOL_BOY = 32768;                        // 2'nin kuvveti
const int      KONSOL_SATIR = 400;                        // satırdaki en çok bayt (sitedeki GL_YAZI)
const int      KONSOL_KUYRUK = 1536;
const uint32_t KONSOL_IMZA = 0x4B4E5331;                  // "KNS1"
const uint32_t KONSOL_SEYREK_MS = 300000;

struct KonsolKuyruk { uint32_t imza, yer; char m[KONSOL_KUYRUK]; };
RTC_NOINIT_ATTR static KonsolKuyruk konsolKuyruk;

// tur 'A': satır hiç alınmaz. 'M': bas'tan son'a kadar olan yer *** olur (son nullptr: satırın kalanı; son geçmiyorsa kural uygulanmaz).
// 'C': bu yazıyı içeren satır alınmaz. 'S': sık yinelenen satır, 5 dakikada bir alınır.
struct KonsolKural { char tur; const char* bas; const char* son; };
static const KonsolKural KONSOL_KURAL[] = {
  {'A', "Dokunma: ", nullptr},          {'A', "NMEA ", nullptr},              {'A', "OGN", nullptr},               {'A', "CW a=", nullptr},
  {'A', "DTMF: ", nullptr},             {'A', "APRS gonderildi: ", nullptr},  {'A', "APRS mesaj ", nullptr},       {'A', "APRS RF: ", nullptr},
  {'A', "Mesh yayin: ", nullptr},
  {'M', "WiFi: liste dolu, en eski ag silindi: ", nullptr},                   {'M', "WiFi: kayitli ag ", nullptr}, {'M', "WiFi: ", " deneniyor ("},
  {'M', "WiFi baglandi ve kaydedildi: ", " ("},                               {'M', "WiFi baglanamadi: ", " (durum"},
  {'M', "Konum: ag ile degisti -> ", nullptr},                                {'M', "GPS: konum ayar", nullptr},   {'M', "Karo ", ": "},
  {'M', "Acilis istasyonu yeri: ", nullptr},                                  {'M', "Deprem uyarisi: ", nullptr},  {'M', "Balon uyarisi: ", nullptr},
  {'M', "METAR ", " | hata"},           {'M', "Arkadas uyarisi: ", nullptr},  {'M', "Yaklasma uyarisi: ", nullptr},{'M', "Keyer: M", nullptr},
  {'M', "Yayilim acilisi: ", nullptr},  {'M', "Yayilim acilislari (APRS-Agent, ", ")"},                            {'M', "VHF DX: APRS dogrudan ", nullptr},
  {'M', "Konum yuksekligi ", nullptr},  {'M', "RF baglantisi: ", nullptr},    {'M', "Gorus hatti: ", nullptr},     {'M', "adsbdb ", ": HTTP"},
  {'M', "Mesh mesaj: yayinlandi -> ", nullptr},                               {'M', "Mesh mesaj: GONDERILEMEDI -> ", nullptr},
  {'C', " baud, 2.5 s'de ", nullptr},
  {'S', "Kare hizi: ", nullptr},        {'S', "Veri (", nullptr},             {'S', "Dongu: ", nullptr},           {'S', "Bellek: ic bos ", nullptr},
  {'S', "Bellek: radar tuvali ", nullptr},                                    {'S', "Bellek: yigin payi ", nullptr}, {'S', "Radar kare", nullptr},
  {'S', "Sayfa gecisi", nullptr},       {'S', "APRS cizim", nullptr},         {'S', "Karo ", nullptr},
};
const int KONSOL_KURAL_N = sizeof(KONSOL_KURAL) / sizeof(KONSOL_KURAL[0]);
static const char* const KONSOL_HATA[] = {"HATA", "UYARI: ", "BASARISIZ", "SAKLANAMADI", "GONDERILEMEDI", "YAZILAMADI", "BEKLENMEDIK", "Son cokme", "IC BELLEK AZ", "baglanamadi", "kurulamadi",
  "alinamadi", "ayrilamadi", "okunamadi", "yazilamadi", "acamadi", "indirilemedi", "baslatilamadi", "baglanamiyor", "bulunamadi", "hatasi", "reddedildi", "uyusmuyor", "koptu", "bellek yok", "bellegi yok"};

struct KonsolHal {                                        // PSRAM
  char     halka[KONSOL_BOY];                             // kayıt: 4 bayt millis, 1 bayt E / I, 2 bayt boy, metin
  uint32_t bas, son;                                      // yazılan ve okunan yer (sürekli artar)
  uint32_t kayip, kayipE;                                 // gönderilemeden atılan satırlar: hepsi / yalnızca hatalar
  uint32_t ilkHataMs;                                     // gönderilmemiş ilk hatanın anı (0: yok)
  uint32_t seyrek[KONSOL_KURAL_N];
  char     satir[KONSOL_SATIR + 24];                      // tamamlanmamış satır
  char     gecici[KONSOL_SATIR + 24];                     // (çağıranın yığınını büyütmemek için burada)
  int      n;
};

// Satırı süzer. Dönen: 0 alınmaz, 'I' bilgi, 'E' hata
static char konsolSuz(KonsolHal& h, uint32_t ms) {
  char* s = h.satir;
  char sev = 'I';
  for (const char* k : KONSOL_HATA) if (strstr(s, k) != nullptr) { sev = 'E'; break; }
  const char* p;
  if ((p = strstr(s, "HTTP ")) != nullptr && (p[5] == '-' || (isdigit((unsigned char)p[5]) && atoi(p + 5) >= 300))) sev = 'E';
  if ((p = strstr(s, "hata ")) != nullptr && atoi(p + 5) != 0) sev = 'E';
  if ((p = strstr(s, "(-")) != nullptr && isdigit((unsigned char)p[2])) sev = 'E';
  if ((p = strstr(s, ": -")) != nullptr && isdigit((unsigned char)p[3])) sev = 'E';
  for (int i = 0; i < KONSOL_KURAL_N; i++) {
    const KonsolKural& k = KONSOL_KURAL[i];
    if (k.tur == 'C') { if (strstr(s, k.bas) != nullptr) return 0; continue; }
    const size_t b = strlen(k.bas);
    if (strncmp(s, k.bas, b) != 0) continue;
    if (k.tur == 'A') return 0;
    if (k.tur == 'S') {
      if (sev == 'E') continue;
      if (h.seyrek[i] != 0 && ms - h.seyrek[i] < KONSOL_SEYREK_MS) return 0;
      h.seyrek[i] = ms != 0 ? ms : 1;                     // (ms | 1 bir ms ileri düşer, fark taşardı)
      continue;
    }
    const char* e = nullptr;                              // son'un satırdaki SON geçtiği yer: gizlenen metin aynı yazıyı içerebilir
    if (k.son != nullptr) {
      for (const char* q = strstr(s + b, k.son); q != nullptr; q = strstr(q + 1, k.son)) e = q;
      if (e == nullptr) continue;
    }
    snprintf(h.gecici, sizeof(h.gecici), "%s", e ? e : "");
    snprintf(s + b, sizeof(h.satir) - b, "***%s", h.gecici);
  }
  for (char* q = s; *q; q++) {                            // 40.3231 -> 40.3: dört ve daha çok ondalık konum olabilir (MHz üç hanelidir)
    if (*q != '.' || q == s || !isdigit((unsigned char)q[-1])) continue;
    int d = 0;
    while (isdigit((unsigned char)q[1 + d])) d++;
    if (d >= 4 && q[1 + d] != '.') memmove(q + 2, q + 1 + d, strlen(q + 1 + d) + 1);
  }
  return sev;
}

class Konsol {
public:
  void begin(unsigned long hiz) { Serial.begin(hiz); }
  void print(const char* s) { kopya(s); Serial.print(s); }
  void println(const char* s = "") { kopya(s); kopya("\n"); Serial.println(s); }
  __attribute__((format(printf, 2, 3))) void printf(const char* f, ...) {
    char kisa[128];
    va_list a;
    va_start(a, f);
    const int n = vsnprintf(kisa, sizeof(kisa), f, a);
    va_end(a);
    if (n < 0) return;
    char* m = kisa;
    if (n >= (int)sizeof(kisa)) {
      m = (char*)malloc(n + 1);
      if (m == nullptr) m = kisa;                         // (bellek yok: satırın başı yazılır)
      else { va_start(a, f); vsnprintf(m, n + 1, f, a); va_end(a); }
    }
    kopya(m);
    Serial.print(m);
    if (m != kisa) free(m);
  }

  // Kopyalamayı başlatır. beklenmedik: önceki açılış çökmeyle bitti, RTC'deki son satırlar alınır
  void ac(bool beklenmedik) {
    if (h != nullptr) return;
    KonsolHal* y = (KonsolHal*)ps_malloc(sizeof(KonsolHal));
    if (y == nullptr) return;
    memset(y, 0, sizeof(KonsolHal));
    if (kilit == nullptr) kilit = xSemaphoreCreateMutex();
    if (kilit == nullptr) { free(y); return; }
    KonsolKuyruk& q = konsolKuyruk;
    if (beklenmedik && q.imza == KONSOL_IMZA) {
      char* s = y->satir;
      int n = 0;
      bool ilk = q.yer >= (uint32_t)KONSOL_KUYRUK;        // halka dolmuşsa ilk satır yarımdır, atlanır
      for (uint32_t i = ilk ? q.yer - KONSOL_KUYRUK : 0; i != q.yer; i++) {
        const char c = q.m[i % KONSOL_KUYRUK];
        if (c != '\n') { if (n < KONSOL_SATIR && (c >= ' ' || (c & 0x80))) s[n++] = c; continue; }
        s[n] = 0;
        if (n > 0 && !ilk) {
          snprintf(y->gecici, sizeof(y->gecici), "once> %.390s", s);
          yaz(*y, 'E', 1, y->gecici);
        }
        ilk = false;
        n = 0;
      }
    }
    q.imza = KONSOL_IMZA;
    q.yer = 0;
    h = y;
  }
  void kapat() {
    if (h == nullptr) return;
    xSemaphoreTake(kilit, portMAX_DELAY);
    KonsolHal* y = h;
    h = nullptr;
    xSemaphoreGive(kilit);
    free(y);
    konsolKuyruk.imza = 0;
  }
  bool acik() const { return h != nullptr; }

  // Gönderilecek bir şey var mı: bekleyen bayt; hataMs: bekleyen ilk hatanın yaşı (-1: yok)
  uint32_t bekleyen(uint32_t ms, int32_t& hataMs) {
    hataMs = -1;
    if (h == nullptr || xSemaphoreTake(kilit, pdMS_TO_TICKS(20)) != pdTRUE) return 0;
    if (h == nullptr) { xSemaphoreGive(kilit); return 0; }
    const uint32_t n = h->bas - h->son;
    if (h->ilkHataMs != 0) hataMs = max((int32_t)0, (int32_t)(ms - h->ilkHataMs));
    xSemaphoreGive(kilit);
    return n;
  }

  // En eski satırlardan gövde yapar: "YAS<sekme>E|I<sekme>METIN\n". hepsi: bilgi satırları da. yer: gövdeye giren son kaydın bittiği yer;
  // çağırırken 0 değilse (yeniden deneme) daha ötesi alınmaz. Dönen: gövdedeki satır sayısı.
  int govde(char* out, size_t cap, size_t& len, bool hepsi, uint32_t ms, uint32_t& yer, uint32_t& atilan) {
    len = 0;
    atilan = 0;
    if (h == nullptr || xSemaphoreTake(kilit, pdMS_TO_TICKS(200)) != pdTRUE) return -1;
    if (h == nullptr) { xSemaphoreGive(kilit); return -1; }
    const uint32_t dur = yer != 0 ? yer : h->bas;
    uint32_t p = h->son;
    int satir = 0;
    while ((int32_t)(dur - p) > 0 && satir < 600) {
      uint32_t t;
      char sev;
      uint16_t n;
      al(*h, p, &t, 4); al(*h, p + 4, &sev, 1); al(*h, p + 5, &n, 2);
      if (hepsi || sev == 'E') {
        if (len + n + 20 > cap) break;
        len += snprintf(out + len, cap - len, "%lu\t%c\t", (unsigned long)((ms - t) / 1000u), sev);
        al(*h, p + 7, out + len, n);
        len += n;
        out[len++] = '\n';
        satir++;
      }
      p += 7u + n;
    }
    yer = p;
    atilan = hepsi ? h->kayip : h->kayipE;
    xSemaphoreGive(kilit);
    return satir;
  }
  // Gövde siteye ulaştı: yer'e kadar olan kayıtlar bırakılır
  void birak(uint32_t yer, uint32_t atilan, bool hepsi) {
    if (h == nullptr) return;
    xSemaphoreTake(kilit, portMAX_DELAY);
    if (h == nullptr) { xSemaphoreGive(kilit); return; }
    if ((int32_t)(yer - h->son) > 0) h->son = yer;
    if (hepsi) h->kayip -= min(atilan, h->kayip); else h->kayip = 0;
    if (!hepsi) h->kayipE -= min(atilan, h->kayipE); else h->kayipE = 0;
    h->ilkHataMs = 0;
    for (uint32_t p = h->son; p != h->bas; ) {            // geride hata kaldıysa anı
      uint32_t t; char sev; uint16_t n;
      al(*h, p, &t, 4); al(*h, p + 4, &sev, 1); al(*h, p + 5, &n, 2);
      if (sev == 'E') { h->ilkHataMs = t | 1; break; }
      p += 7u + n;
    }
    xSemaphoreGive(kilit);
  }

private:
  KonsolHal* volatile h = nullptr;
  SemaphoreHandle_t kilit = nullptr;

  static void koy(KonsolHal& y, uint32_t p, const void* d, size_t n) {
    for (size_t i = 0; i < n; i++) y.halka[(p + i) & (KONSOL_BOY - 1)] = ((const char*)d)[i];
  }
  static void al(KonsolHal& y, uint32_t p, void* d, size_t n) {
    for (size_t i = 0; i < n; i++) ((char*)d)[i] = y.halka[(p + i) & (KONSOL_BOY - 1)];
  }
  static void yaz(KonsolHal& y, char sev, uint32_t ms, const char* s) {
    const uint16_t n = (uint16_t)strnlen(s, KONSOL_SATIR);
    while (y.bas - y.son + 7u + n > KONSOL_BOY) {         // yer aç: en eski kayıt atılır
      char es; uint16_t en;
      al(y, y.son + 4, &es, 1); al(y, y.son + 5, &en, 2);
      y.son += 7u + en;
      y.kayip++;
      if (es == 'E') y.kayipE++;
    }
    koy(y, y.bas, &ms, 4); koy(y, y.bas + 4, &sev, 1); koy(y, y.bas + 5, &n, 2); koy(y, y.bas + 7, s, n);
    y.bas += 7u + n;
    if (sev == 'E' && y.ilkHataMs == 0) y.ilkHataMs = ms | 1;
  }
  void kopya(const char* s) {
    if (h == nullptr) return;
    if (xSemaphoreTake(kilit, pdMS_TO_TICKS(5)) != pdTRUE) return;      // gönderme gövdeyi hazırlıyor olabilir: bekletme
    KonsolHal* y = h;
    if (y != nullptr) for (; *s; s++) {
      if (*s != '\n') {
        if (y->n < KONSOL_SATIR && *s != '\r') y->satir[y->n++] = *s == '\t' ? ' ' : *s;
        continue;
      }
      while (y->n > 0 && y->satir[y->n - 1] == ' ') y->n--;
      y->satir[y->n] = 0;
      if (y->n > 0) {
        const uint32_t ms = millis();
        const char sev = konsolSuz(*y, ms);
        if (sev != 0) {
          yaz(*y, sev, ms, y->satir);
          KonsolKuyruk& q = konsolKuyruk;
          for (const char* c = y->satir; *c; c++) q.m[q.yer++ % KONSOL_KUYRUK] = *c;
          q.m[q.yer++ % KONSOL_KUYRUK] = '\n';
        }
      }
      y->n = 0;
    }
    xSemaphoreGive(kilit);
  }
};
static Konsol konsol;
#undef Serial
#define Serial konsol

// =====================================================================================================
// arayuz.h : ARAYÜZ KÜTÜPHANESİ. Cihaz ekranının görünümü (renk, yazı tipi, kutu, düğme) burada tanımlıdır.
//
// Görünümü değiştirmek için bakılacak yer:
//   1. ArayuzRenk  : renkler (GREEN temasındaki değerler; öteki temalar uiRgb süzgecinden geçer)
//   2. ARY_*       : köşe yarıçapları
//   3. YAZI_BOY    : lcd.setTextSize(1..6) hangi yazı boyuna denk gelir
//   4. 05_arayuz.ino : hazır parçalar (uiButton, uiTitle, uiKutu, uiSatir, uiKutucuk, uiAnahtar ...)
//
// Nasıl çalışır: Arayuz<Ekran>, LovyanGFX ekranının üstüne ince bir katmandır. Sayfalar lcd.drawString / lcd.fillRect
// çağırmayı sürdürür; bu katman yazıyı yumuşak kenarlı yazı tipiyle çizer. Yerleşim bozulmasın diye:
//   * Yazı, eski 6x8 yazı tipinin aynı metinde kaplayacağı hücreyi siler (eski yazıdan artık kalmaz).
//   * textWidth eski genişliği döndürür; sayfaların "sığıyor mu" kararları değişmez. Gerçek genişlik: yaziGen().
//   * İçinde art arda iki boşluk olan sola dayalı yazıda (sütunlu satır) boşluktan sonraki parça eski sütununa oturur.
//     Sütunlar tek boşlukla ayrılıyorsa drawString yerine drawTablo kullanılır.
//   * Dolgulu bir kutu (yüzey) çizilince yeri saklanır; üstüne siyahla yazılan / silinen her şey kutunun rengini alır.
//     Bu yüzden sayfalar zemini siyah sanmayı sürdürebilir. fillScreen yüzeyleri unutur.
// Yalnızca ana döngüden çizilir (bütün sayfalar gibi); başka görevden çağırma.
// =====================================================================================================
#pragma once
#include <math.h>
#include <string.h>
#include "yazi.h"
#include "yazi_modern.h"
#include "yazi_mono.h"

enum { ARY_DOLGULU = 0, ARY_CERCEVE, ARY_BICIM_SAYI };                       // biçim: dolgulu yüzeyler / eski çerçeveli görünüm
enum { ARY_MODERN = 0, ARY_MONO, ARY_KLASIK, ARY_YAZI_SAYI };                // yazı tipi (KLASIK: eski 6x8 piksel yazı)
enum { YB_11 = 0, YB_13, YB_15, YB_17, YB_20, YB_26, YB_36, YB_46, YB_DAR };         // yazı boyları (yazi_uret.py'deki sıra)
static const uint8_t YAZI_BOY[7] = { YB_11, YB_11, YB_17, YB_26, YB_36, YB_46, YB_46 };   // setTextSize(1..6) karşılığı
const int ARY_R_KUTU = 10, ARY_R_DUGME = 10, ARY_R_KUCUK = 6;                // köşe yarıçapları (KÖŞE: KESKİN ise 0)
const int ARY_YUZEY_SAYI = 56;                                               // bir sayfadaki en çok dolgulu kutu

struct ArayuzRenk {                                                          // setupColors() doldurur (tema değişince yeniden)
  uint16_t yuzey;       // bilgi kutusu, liste satırı
  uint16_t yuzeySonuk;  // boş / kapalı kutu
  uint16_t dugme;       // düğme
  uint16_t vurgu;       // seçili düğme, simge
  uint16_t vurguYazi;   // seçili düğmenin yazısı
  uint16_t yazi;        // ana yazı
  uint16_t yazi2;       // ikinci derece yazı
  uint16_t sonuk;       // açıklama, ipucu
  uint16_t eskiParlak, eskiOrta, eskiSonuk, eskiKoyu;                       // sayfaların kullandığı greenBright / green / greenDim / greenDark
};
struct ArayuzYuzey { int16_t x, y, w, h, r; uint16_t renk; };
struct ArayuzDurum {
  uint8_t bicim = ARY_DOLGULU, yazi = ARY_MODERN;
  bool    keskin = false;                                                    // köşeler düz
  bool    ince = false;                                                      // simge çiziliyor: çizgi ve daireler yumuşak kenarlı
  uint8_t yuzeySayi = 0;
  ArayuzYuzey* yuzey = nullptr;                                              // PSRAM (arayuzKur)
  int16_t      perde = 0;                                                    // > 0: sayfa bu satırın üstüne çizemez (hızlı ayar paneli)
  bool         perdeAlti = false;                                            // panel açıkken sayfa baştan çizildi: kapanınca yenilenmeli
  ArayuzYuzey* yuzeyYedek = nullptr;                                         // panel açıkken sayfanın yüzeyleri
  uint8_t      yedekSayi = 0;
  uint16_t*    satir = nullptr;                                              // bir piksel satırı, PSRAM
  ArayuzRenk   renk = {};
};
static ArayuzDurum ary;

static inline int aryMin(int a, int b) { return a < b ? a : b; }
static inline int aryMax(int a, int b) { return a > b ? a : b; }
static inline uint8_t aryKarisim(int a, int b, int k) { return (uint8_t)((a * (15 - k) + b * k + 7) / 15); }
static inline uint16_t aryKar565(uint16_t z, uint16_t f, int k) {            // zemin ile yazı rengi arasında k / 15
  if (k <= 0) return z;
  if (k >= 15) return f;
  return (uint16_t)(aryKarisim(z >> 11, f >> 11, k) << 11 | aryKarisim(z >> 5 & 63, f >> 5 & 63, k) << 5 | aryKarisim(z & 31, f & 31, k));
}
static inline uint16_t ary565(uint32_t c) { return (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F)); }
static inline uint16_t aryKod(const char*& s) {                              // UTF-8'den sonraki harf
  const uint8_t c = (uint8_t)*s++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0 && (*s & 0xC0) == 0x80) return (uint16_t)((c & 0x1F) << 6 | (*s++ & 0x3F));
  if ((c & 0xF0) == 0xE0 && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80) { const uint16_t v = (uint16_t)((c & 0x0F) << 12 | (s[0] & 0x3F) << 6 | (s[1] & 0x3F)); s += 2; return v; }
  while ((*s & 0xC0) == 0x80) s++;
  return '?';
}
static inline const YaziBoy& aryBoy(int b) {
  if (ary.yazi == ARY_MONO && b <= YB_26) return YAZI_MONO[b];
  if (ary.yazi == ARY_MONO && b == YB_DAR) return YAZI_MONO[YB_11];
  return YAZI_MODERN[b];
}
static inline const YaziGlif* aryAra(const YaziBoy& f, uint16_t kod) {       // glifler kod sırasında
  int a = 0, u = f.sayi - 1;
  while (a <= u) { const int o = (a + u) / 2; if (f.glif[o].kod == kod) return &f.glif[o]; if (f.glif[o].kod < kod) a = o + 1; else u = o - 1; }
  return nullptr;
}
static inline const YaziGlif* aryGlif(const YaziBoy& f, uint16_t kod) {      // yoksa büyüğü (iri boylarda küçük harf yok), o da yoksa '?'
  const YaziGlif* g = aryAra(f, kod);
  if (!g && kod >= 'a' && kod <= 'z') g = aryAra(f, (uint16_t)(kod - 32));
  if (!g) g = aryAra(f, '?');
  return g ? g : &f.glif[0];
}
static inline int aryGenislik(const YaziBoy& f, const char* s) { int w = 0; while (*s) w += aryGlif(f, aryKod(s))->adim; return w; }
static inline int aryHarf(const char* s) { int n = 0; while (*s) { aryKod(s); n++; } return n; }

template <class Ekran> struct Arayuz : public Ekran {
  using Ekran::Ekran;
  bool tuval = false;                                                        // bellekteki resim (APRS haritası): yüzey ve perde yok, yaz() saydam

  // ---- yüzeyler ----
  void yuzeyEkle(int x, int y, int w, int h, int r, uint16_t renk) {
    if (!ary.yuzey || tuval) return;
    int j = 0;
    for (int i = 0; i < ary.yuzeySayi; i++) {                                // altında kalanlar unutulur
      const ArayuzYuzey& u = ary.yuzey[i];
      if (!(u.x >= x && u.y >= y && u.x + u.w <= x + w && u.y + u.h <= y + h)) ary.yuzey[j++] = u;
    }
    if (j == ARY_YUZEY_SAYI) { memmove(ary.yuzey, ary.yuzey + 1, sizeof(ArayuzYuzey) * (ARY_YUZEY_SAYI - 1)); j--; }
    ary.yuzey[j++] = { (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, (int16_t)r, renk };
    ary.yuzeySayi = (uint8_t)j;
  }
  const ArayuzYuzey* yuzeyBul(int x, int y, int w = 1, int h = 1) const {    // en üstte olan
    for (int i = tuval ? -1 : (int)ary.yuzeySayi - 1; i >= 0; i--) {
      const ArayuzYuzey& u = ary.yuzey[i];
      if (x >= u.x && y >= u.y && x + w <= u.x + u.w && y + h <= u.y + u.h) return &u;
    }
    return nullptr;
  }
  uint16_t zemin(int x, int y) const { const ArayuzYuzey* u = yuzeyBul(x, y); return u ? u->renk : (uint16_t)0; }
  template <typename T> uint16_t zeminRenk(const T& c, int x, int y) const { return (uint32_t)c == 0 && ary.yuzeySayi ? zemin(x, y) : (uint16_t)c; }
  // Dolgulu kutu: çizer ve yüzey olarak saklar
  void kutu(int x, int y, int w, int h, int r, uint16_t renk) {
    if (ary.keskin) r = 0;
    if (r > 0) { if (!tuval) koseSil(x, y, w, h, r); Ekran::fillSmoothRoundRect(x, y, w, h, r, renk); }
    else Ekran::fillRect(x, y, w, h, renk);
    yuzeyEkle(x, y, w, h, r, renk);
  }

  // Panel açıkken sayfa yalnızca panelin altına çizer; panel kendi çizimi için perdeyi kaldırır
  void perde(int h) { ary.perde = (int16_t)h; clearClipRect(); }
  void yuzeySakla(bool sakla) {
    if (!ary.yuzey || !ary.yuzeyYedek) return;
    if (sakla) { memcpy(ary.yuzeyYedek, ary.yuzey, sizeof(ArayuzYuzey) * ary.yuzeySayi); ary.yedekSayi = ary.yuzeySayi; }
    else { memcpy(ary.yuzey, ary.yuzeyYedek, sizeof(ArayuzYuzey) * ary.yedekSayi); ary.yuzeySayi = ary.yedekSayi; }
  }
  void setClipRect(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!tuval && y < ary.perde) { h -= ary.perde - y; y = ary.perde; }
    Ekran::setClipRect(x, y, w, h < 0 ? 0 : h);
  }
  void clearClipRect() { if (!tuval && ary.perde > 0) Ekran::setClipRect(0, ary.perde, Ekran::width(), Ekran::height() - ary.perde); else Ekran::clearClipRect(); }

  // ---- LovyanGFX çağrılarının karşılıkları ----
  template <typename T> void fillScreen(const T& c) { ary.yuzeySayi = 0; if (ary.perde > 0) ary.perdeAlti = true; Ekran::fillScreen(c); }
  template <typename T> void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, const T& c) {
    if (tuval || (uint32_t)c != 0 || !ary.yuzeySayi) { Ekran::fillRect(x, y, w, h, c); return; }
    const ArayuzYuzey* u = yuzeyBul(x, y, w, h);
    if (u) {
      if (u->r > 0 && x - u->x < 4 && y - u->y < 4 && u->x + u->w - x - w < 4 && u->y + u->h - y - h < 4) Ekran::fillSmoothRoundRect(u->x, u->y, u->w, u->h, u->r, u->renk);   // kutunun içini boşaltma: köşeler kalsın
      else Ekran::fillRect(x, y, w, h, u->renk);
      return;
    }
    int j = 0;
    for (int i = 0; i < ary.yuzeySayi; i++) { const ArayuzYuzey& k = ary.yuzey[i]; if (!(k.x >= x && k.y >= y && k.x + k.w <= x + w && k.y + k.h <= y + h)) ary.yuzey[j++] = k; }
    ary.yuzeySayi = (uint8_t)j;
    Ekran::fillRect(x, y, w, h, c);
  }
  template <typename T> void fillCircle(int32_t x, int32_t y, int32_t r, const T& c) {
    const uint16_t k = zeminRenk(c, x, y);
    if (ary.ince) halka(x, y, r + 0.3f, -1, k); else Ekran::fillCircle(x, y, r, k);
  }
  template <typename T> void drawCircle(int32_t x, int32_t y, int32_t r, const T& c) {
    if (ary.ince) halka(x, y, r + 0.6f, r - 0.9f, zeminRenk(c, x, y)); else Ekran::drawCircle(x, y, r, zeminRenk(c, x, y));
  }
  template <typename T> void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, const T& c) {
    const uint16_t k = zeminRenk(c, (x0 + x1 + x2) / 3, (y0 + y1 + y2) / 3);
    Ekran::fillTriangle(x0, y0, x1, y1, x2, y2, k);
    if (ary.ince) { Ekran::drawWideLine(x0, y0, x1, y1, 0.5f, k); Ekran::drawWideLine(x1, y1, x2, y2, 0.5f, k); Ekran::drawWideLine(x2, y2, x0, y0, 0.5f, k); }
  }
  template <typename T> void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, const T& c) {
    const uint16_t k = zeminRenk(c, (x0 + x1) / 2, (y0 + y1) / 2);
    if (ary.ince && x0 != x1 && y0 != y1) Ekran::drawWideLine(x0, y0, x1, y1, 0.7f, k); else Ekran::drawLine(x0, y0, x1, y1, k);
  }
  template <typename T> void drawFastHLine(int32_t x, int32_t y, int32_t w, const T& c) { Ekran::drawFastHLine(x, y, w, zeminRenk(c, x + w / 2, y)); }
  template <typename T> void drawFastVLine(int32_t x, int32_t y, int32_t h, const T& c) { Ekran::drawFastVLine(x, y, h, zeminRenk(c, x, y + h / 2)); }
  template <typename T> void drawPixel(int32_t x, int32_t y, const T& c) { Ekran::drawPixel(x, y, zeminRenk(c, x, y)); }

  // Yumuşak kenarlı daire (ic < 0) ya da halka; küçük simgeler için
  void halka(int cx, int cy, float dis, float ic, uint16_t renk) {
    const int R = (int)dis + 1;
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) {
      const float d = sqrtf((float)(x * x + y * y));
      float k = dis + 0.5f - d;
      if (ic >= 0 && d - ic + 0.5f < k) k = d - ic + 0.5f;
      if (k <= 0) continue;
      const int a = k >= 1 ? 15 : (int)(k * 15 + 0.5f);
      Ekran::drawPixel(cx + x, cy + y, a >= 15 ? renk : aryKar565((uint16_t)Ekran::readPixel(cx + x, cy + y), renk, a));
    }
  }

  // ---- yazı ----
  uint16_t yaziRenk(uint16_t c) const {                                      // dolgulu biçimde yazı, simgeden daha açık renktedir
    if (ary.bicim != ARY_DOLGULU) return c;
    return c == ary.renk.eskiParlak ? ary.renk.yazi : c == ary.renk.eskiOrta ? ary.renk.yazi2 : c == ary.renk.eskiSonuk ? ary.renk.sonuk : c;
  }
  // Metnin seçili yazı tipindeki gerçek genişliği (b: YB_*)
  int yaziGen(const char* s, int b) {
    if (ary.yazi == ARY_KLASIK) return aryHarf(s) * (b >= YB_36 ? 24 : b >= YB_26 ? 18 : b >= YB_15 ? 12 : 6);
    return aryGenislik(aryBoy(b), s);
  }
  // Belirli boyda yazar; enCok > 0 ise sığana dek küçültür. Zemin silinmez. dikey ortası y'dedir; yatay: 0 sol, 1 orta, 2 sağ
  void yaz(const char* s, int x, int y, int yatay, int b, uint16_t renk, int enCok = 0) {
    if (enCok > 0) while (b > YB_11 && yaziGen(s, b) > enCok) b--;
    const uint16_t z = zemin(x, y);
    if (ary.yazi == ARY_KLASIK) {
      Ekran::setTextSize(b >= YB_36 ? 4 : b >= YB_26 ? 3 : b >= YB_15 ? 2 : 1);
      Ekran::setTextDatum((uint8_t)(4 + yatay));
      if (tuval) Ekran::setTextColor(renk); else Ekran::setTextColor(renk, z);
      Ekran::drawString(s, x, y);
      return;
    }
    const YaziBoy& f = aryBoy(b);
    int w = aryGenislik(f, s), eksik = enCok > 0 && w > enCok ? w - enCok : 0;
    w -= eksik;
    const int x0 = yatay == 1 ? x - w / 2 : yatay == 2 ? x - w : x, taban = y + (f.buyuk + 1) / 2;
    satirlar(f, s, x0, taban, eksik, 0, renk, z, tuval, x0, 0, 0, 0);
  }

  void drawString(const String& s, int32_t x, int32_t y) { yaziCiz(s.c_str(), x, y, false); }
  void drawString(const char* s, int32_t x, int32_t y) { yaziCiz(s, x, y, false); }
  void drawTablo(const char* s, int32_t x, int32_t y) { yaziCiz(s, x, y, true); }   // her sözcük eski sütununa oturur

 private:
  // Yuvarlak köşelerin dışında kalan yerler zemin rengine döner; aynı kutu yeniden çiziliyorsa gerekmez (titremesin)
  void koseSil(int x, int y, int w, int h, int r) {
    const ArayuzYuzey* u = yuzeyBul(x, y, w, h);
    if (u && u->x == x && u->y == y && u->w == w && u->h == h && u->r == r) return;
    const uint16_t z = zemin(x + w / 2, y - 1);
    Ekran::fillRect(x, y, r, r, z); Ekran::fillRect(x + w - r, y, r, r, z); Ekran::fillRect(x, y + h - r, r, r, z); Ekran::fillRect(x + w - r, y + h - r, r, r, z);
  }

  void yaziCiz(const char* s, int x, int y, bool tablo) {
    if (!s) return;
    const lgfx::TextStyle st = Ekran::getTextStyle();
    uint16_t on = ary565(st.fore_rgb888), arka = ary565(st.back_rgb888);
    const bool saydam = st.fore_rgb888 == st.back_rgb888;
    const int sz = st.size_x < 1 ? 1 : st.size_x > 6 ? 6 : (int)st.size_x, datum = (int)st.datum, yatay = datum & 3;
    const int hucre = aryHarf(s) * 6 * sz, yuk = 8 * sz;
    const int ust = (datum & 4) ? y - yuk / 2 : (datum & 8) ? y - yuk : (datum & 16) ? y - 7 * sz : y;
    on = yaziRenk(on);
    if (!saydam && (arka == 0 || arka == ary.renk.eskiKoyu) && ary.yuzeySayi) arka = zemin(yatay == 1 ? x : yatay == 2 ? x - (hucre > 4 ? 4 : 1) : x + (hucre > 4 ? 4 : 0), ust + yuk / 2);
    if (ary.yazi == ARY_KLASIK || !ary.satir) {
      if (saydam) Ekran::setTextColor(on); else Ekran::setTextColor(on, arka);
      Ekran::drawString(s, x, y);
      Ekran::setTextColor((uint32_t)st.fore_rgb888, (uint32_t)st.back_rgb888);
      return;
    }
    const bool sutunlu = tablo || (yatay == 0 && strstr(s, "  "));
    int b = YAZI_BOY[sz];
    const int harf = aryHarf(s);
    while (sz > 1 && harf > 1 && !sutunlu && b > YB_11 && aryGenislik(aryBoy(b), s) - (harf - 1) * (sz > 2 ? 2 : 1) > hucre) b--;     // geniş harfli yazı (WWW): hücresine sığan boy
    bool dar = false;
    if (sz == 1 && !sutunlu && aryGenislik(aryBoy(b), s) - (harf - 1) / 2 > hucre) { b = YB_DAR; dar = true; }
    const YaziBoy& f = aryBoy(b);
    int w = aryGenislik(f, s), eksik = 0, adim = 0;
    if (sutunlu) { adim = tablo ? -6 * sz : 6 * sz; w = hucre; }
    else if (w > hucre) { eksik = w - hucre; const int cok = sz == 1 && !dar ? (aryHarf(s) - 1) / 2 : (aryHarf(s) - 1) * (sz > 2 ? 2 : 1); if (eksik > cok) eksik = cok < 0 ? 0 : cok; w -= eksik; }
    const int pad = (int)st.padding_x, sil = aryMax(aryMax(hucre, w), pad);
    const int x0 = yatay == 1 ? x - w / 2 : yatay == 2 ? x - w : x, s0 = yatay == 1 ? x - sil / 2 : yatay == 2 ? x - sil : x;
    satirlar(f, s, x0, ust + (7 * sz + f.buyuk + 1) / 2, eksik, adim, on, arka, saydam, s0, saydam ? 0 : sil, ust - (sz > 2 ? 3 : 1), ust + yuk);        // (üstte: i noktası, şapkalı harf)
  }

  // Harflerin yerleri (konum[i]: i. harfin sol kenarı); dönen: yazının sağ kenarı.
  //   adim > 0: çift boşluktan, adim < 0: her boşluktan sonraki parça |adim|'ın katına oturur. Tabloda boşluklarla sağa yaslanmış
  //   sayı, sütununun sağına yaslanır. Parça öncekinin üstüne binmez.
  int dizgi(const YaziBoy& f, const char* s, int x0, int eksik, int adim, int16_t* konum, int enCok) {
    const int n = aryMin(aryHarf(s), enCok), kolon = adim < 0 ? -adim : adim;
    int px = x0, son = x0, bosluk = 0, i = 0;
    while (i < n) {
      const char* bas = s;
      const uint16_t kod = aryKod(s);
      if (adim != 0 && kod == ' ') { konum[i++] = (int16_t)px; px += aryGlif(f, ' ')->adim; bosluk++; continue; }
      if (adim != 0 && (bosluk > 1 || (bosluk == 1 && adim < 0))) {
        px = x0 + i * kolon;
        if (adim < 0 && bosluk > 1 && ((kod >= '0' && kod <= '9') || kod == '-' || kod == '+')) {
          int len = 0, w = 0;
          for (const char* q = bas; *q && *q != ' '; len++) w += aryGlif(f, aryKod(q))->adim;
          px = x0 + (i + len) * kolon - w;
        }
        if (px < son + kolon / 3) px = son + kolon / 3;
      }
      bosluk = 0;
      konum[i] = (int16_t)(px - (eksik > 0 && n > 1 ? i * eksik / (n - 1) : 0));
      px += aryGlif(f, kod)->adim;
      son = px;
      i++;
    }
    return son - eksik;
  }

  // Yazıyı piksel satırı satırı kurar ve basar (titreme olmasın diye silme ve yazma aynı satırda birlikte gider)
  void satirlar(const YaziBoy& f, const char* s, int x0, int taban, int eksik, int adim, uint16_t renk, uint16_t arka, bool saydam, int s0, int silW, int silUst, int silAlt) {
    if (!ary.satir) return;
    int16_t konum[160];
    const int n = aryMin(aryHarf(s), 160), EW = aryMin((int)Ekran::width(), 800), EH = (int)Ekran::height();
    const int sag = dizgi(f, s, x0, eksik, adim, konum, 160);
    const int l = aryMax(0, aryMin(x0 - 2, silW > 0 ? s0 : x0 - 2)), r = aryMin(EW, aryMax(sag + 3, silW > 0 ? s0 + silW : 0));
    if (r <= l || (n == 0 && silW == 0)) return;
    int y1 = taban + f.alt + 1;
    if (silW > 0) {                                                          // harf kuyrukları eski hücrenin altına taşar; hemen alttaki düğmeye taşmasın
      for (int i = 0; i < ary.yuzeySayi && !tuval; i++) { const ArayuzYuzey& u = ary.yuzey[i]; if (u.y >= silAlt && u.y < y1 && u.x < r && u.x + u.w > l) y1 = u.y; }
      silAlt = aryMax(silAlt, y1);
    }
    const int y0 = aryMax(0, aryMin(taban - f.ust, silW > 0 ? silUst : taban));
    y1 = aryMin(EH, aryMax(y1, silAlt));
    Ekran::startWrite();
    for (int y = y0; y < y1; y++) {
      const bool sil = silW > 0 && y >= silUst && y < silAlt;
      uint16_t* b = ary.satir;
      if (saydam) Ekran::readRect(l, y, r - l, 1, (lgfx::rgb565_t*)b);
      else for (int i = 0; i < r - l; i++) b[i] = arka;
      int a0 = r, a1 = l;
      const char* p = s;
      for (int i = 0; i < n; i++) {
        const YaziGlif* g = aryGlif(f, aryKod(p));
        const int gy = y - (taban + g->dy), gx = konum[i] + g->dx;
        if (gy < 0 || gy >= g->h) continue;
        int bit = gy * g->w;
        const uint8_t* v = f.veri + g->yer;
        for (int k = 0; k < g->w; k++, bit++) {
          const int al = (bit & 1) ? v[bit >> 1] & 15 : v[bit >> 1] >> 4, xx = gx + k;
          if (!al || xx < l || xx >= r) continue;
          b[xx - l] = aryKar565(b[xx - l], renk, al);
          if (xx < a0) a0 = xx;
          if (xx + 1 > a1) a1 = xx + 1;
        }
      }
      if (sil) { a0 = aryMin(a0, aryMax(l, s0)); a1 = aryMax(a1, aryMin(r, s0 + silW)); }
      if (a1 > a0) Ekran::pushImage(a0, y, a1 - a0, 1, (const lgfx::rgb565_t*)(b + (a0 - l)));
    }
    Ekran::endWrite();
  }
};

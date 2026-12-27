// HamDeck ESP32 - arayüz dili (5.60): İngilizce / Türkçe
//
// Ekran metinleri kodda İngilizce yazılıdır ve çizilirken tr("...") işlevinden geçer. Dil İngilizce ise tr() metni
// olduğu gibi geri verir; Türkçe ise aşağıdaki tabloda arar, bulamazsa yine İngilizcesini verir. Böylece çevrilmemiş
// bir satır hiçbir zaman boş kalmaz ve yeni bir çeviri eklemek yalnızca tabloya bir satır yazmaktır.
//
// Kurallar:
// - Yalnızca kodda yazılı SABİT metinler tr()'den geçirilir. Ağdan ya da kullanıcıdan gelen metin (çağrı işareti, mesaj,
//   ağ adı, yorum) geçirilmez: "HOME" adlı bir Wi-Fi ağı "ANA" diye gösterilmemelidir.
// - Biçim metinlerinde (snprintf) Türkçe karşılık aynı % belirteçlerini AYNI SIRAYLA taşır; üretici betik
//   ve simülatör bunu denetler. Sıra değişmesi gerekiyorsa çeviri yapılmaz, koda ayrı bir dal yazılır.
// - Türkçe metin İngilizcesinden uzun olmamalı (harf sayısı): yazı tipi sabit genişlikte olduğu için bu, İngilizcenin
//   sığdığı her yere sığacağını garanti eder. Daha uzun olması gerekiyorsa o sayfa simülatörde gözle denetlenir;
//   düğme, kutu, başlık ve ayar satırları sığmayan yazıyı kendiliğinden küçük boyda çizer.
// - Sütun başlıkları gibi boşluklarla hizalanmış satırlarda uzunluk birebir aynı tutulur.
// - Çağrı işareti, lokatör, frekans, kip adı (CW, SSB, FM), ölçü birimi, servis ve ürün adları çevrilmez.
// - Tablo sıralı olmak zorunda değildir: açılışta sıralı bir dizin kurulur (PSRAM, kayıt başına 2 bayt).
// - Türkçe Q klavye (5.73) yalnızca kbTrField() alanlarında açılır; çağrı işareti, APRS metni, parola gibi alanlar ASCII'dir.
// - Web panelinin sözlüğü ayrıdır: src/web_tr.h (aynı betik üretir); çeviri tarayıcıda yapılır (80_web.ino, lang()).
// - EŞ SESLİLER: tablo anahtarı İngilizce metnin kendisidir; aynı sözcük iki ayrı anlamda kullanılıyorsa tek karşılığı olur.
//   Örnek: SAT hem "uydu" hem "cumartesi", SUN hem "güneş" hem "pazar". Böyle sözcükler tabloya konmaz; gün adları
//   76_hava.ino'da ayrı bir Türkçe dizidedir, keyer'deki SENT için 56_keyer.ino'da ayrı bir dal vardır.
// - Yardımcı çizim işlevleri (detailRow, stRow, metarRow, frameButton, openKeyboard, kbShowError, axEmpty, row ...)
//   etiketi KENDİ içinde tr()'den geçirir; onları çağıran yerde ayrıca sarmak gerekmez.
// - Türkçe harfler UTF-8'de iki bayttır: çevrilen metin dar bir char dizisine yazılıyorsa harfin ortasından kesilebilir.
//   Simülatör Türkçe gezintide bunu denetler ("no text is cut in the middle of a letter").
// - "tr" adında yerel değişken tanımlanmaz (işlevi gölgeler, derleme "cannot be used as a function" diye durur).
// - Çeviriler çeviri listesinde durur; src/dil_tr.h ondan betikle üretilir, elle düzeltilmez.
//   Yeni metinleri tr() ile saran betikler: dil_sar (çizim çağrıları), dil_sar2 (snprintf biçimleri),
//   dil_sar3 (snprintf satırındaki öteki sabit metinler; satır sonuna "dil:yok" yazılan satıra dokunmaz).
//
// Ana dosyayla bağlantısı: uiLang / LANG_NAME / TrFont (ana dosyanın başı), langLoad (setup), langNext (DISPLAY sayfası).

struct LangPair {
  const char* en;
  const char* tr;
};

static const LangPair LANG_TAB[] = {
#include "src/dil_tr.h"
};
const int LANG_TAB_N = sizeof(LANG_TAB) / sizeof(LANG_TAB[0]);

static uint16_t* langIdx = nullptr;                     // LANG_TAB'ın İngilizce metne göre sıralı dizini (PSRAM)

static int langCmp(const void* a, const void* b) {
  return strcmp(LANG_TAB[*(const uint16_t*)a].en, LANG_TAB[*(const uint16_t*)b].en);
}

// Metnin seçili dildeki karşılığı; yoksa kendisi. Dönen işaretçi kalıcıdır (tablo ya da verilen metin).
static const char* tr(const char* s) {
  if (uiLang != LANG_TR || s == nullptr || s[0] == 0 || langIdx == nullptr) return s;
  int lo = 0, hi = LANG_TAB_N - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    const LangPair& p = LANG_TAB[langIdx[mid]];
    const int c = strcmp(s, p.en);
    if (c == 0) return p.tr;
    if (c < 0) hi = mid - 1; else lo = mid + 1;
  }
  return s;
}

// İngilizce çoğul eki: "%d station%s" için. Türkçede sayıdan sonra ek gelmez.
static const char* trPl(long n) {
  return n == 1 || uiLang == LANG_TR ? "" : "s";
}

// Metni en çok n HARFTE keser (Türkçe harf iki bayttır; bayta göre kesmek harfi ortadan böler)
static void trCut(char* s, int n) {
  for (; *s; s++) if (((uint8_t)*s & 0xC0) != 0x80 && n-- <= 0) { *s = 0; return; }
}

static void langLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  uiLang = prefs.getUChar("lang", LANG_EN) % LANG_COUNT;
  prefs.end();
}

// DISPLAY sayfasındaki dil düğmesi: sıradaki dile geçer, kaydeder, sayfayı yeni dilde çizer
static void langNext() {
  uiLang = (uint8_t)((uiLang + 1) % LANG_COUNT);
  lcd.fillScreen(TFT_BLACK);                            // (ayar flaşa yazılırken ekran titrer)
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("lang", uiLang);
  prefs.end();
  Serial.printf("Dil: %s\n", uiLang == LANG_TR ? "Turkce" : "Ingilizce");
  showScreen(screen);
}

static void memInit_82_dil() {
  langIdx = (uint16_t*)memTab(sizeof(uint16_t) * LANG_TAB_N);
  for (int i = 0; i < LANG_TAB_N; i++) langIdx[i] = (uint16_t)i;
  qsort(langIdx, LANG_TAB_N, sizeof(uint16_t), langCmp);
}

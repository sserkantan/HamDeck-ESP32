// =====================================================================================================
// MODÜL: Hafızalı keyer (HAM RADIO > TOOLS > KEYER)                                       sürüm 5.50
// Beş CW metni ve beş ses kaydı; bir satıra dokununca gönderilir. Fikir: TA3OPS'un ESP32-S3 hafızalı
// keyer'i (kullanım kılavuzundan; kodu alınmadı).
//
// ÇIKIŞ: TOOLS > KEYER'da hoparlör (telsiz VOX ile gönderir); RADIO > KEYER'da (5.68, SCR_RADIO_KEYER) aynı sayfa ve aynı
// hafızalar, ama ses doğrudan C6'daki telsize gider: PTT'yi ve parçaları 58_yardimci_telsiz.ino yürütür (rdKeyStart /
// rdPump), burası sesi verir (kyRadioPart). Tek dokunuş gönderir, en çok 30 saniye (kullanıcı kararı, 2026-12-24). Anahtar (KEY) ve PTT
// hattı, maniple girişi ve iambic zamanlama yardımcı kartta (ESP32-C6) olacak; protokol taslağı
// protokol tasarımı bölüm 5.2. O gelince kyService'in ürettiği öğeler hoparlör yerine C6'ya
// gider; sayfa ve hafızalar aynı kalır.
//
// Bellek: metinler ve çalma tamponu PSRAM'dedir (kyMem); ses dosyaları FFat'ta durur (/key1.pcm ..
// /key5.pcm: başlıksız, 16 kHz, mono, 8 bit işaretsiz). İç RAM'de tablo yoktur.
// Dışarıdan çağrılanlar: drawKeyer / keyerTap (SCR_KEYER), keyerKeyboardDone (KB_KEYER),
// kyService (ana döngü), kyRadioPart / kyRadioEnd (58_yardimci_telsiz.ino), kyWebJson / kyWebSetText / kyWebPart / kyWebDone / kyWebDelete (80_web.ino).
// =====================================================================================================

const int      KY_MEMS = 5, KY_TEXT_MAX = 60;
const uint32_t KY_VOICE_MAX = 192000;                    // 12 s (16 kHz, 8 bit): beş kayıt en çok 960 KB
const uint32_t KY_CW_MAX_MS = 120000, KY_VOICE_MAX_MS = 30000;    // tek gönderimin üst sınırı
const int      KY_WPM_MIN = 5, KY_WPM_MAX = 40;
const int      KYT_Y = 44, KYT_H = 34, KYT_W = 215, KYT_CW_X = 20, KYT_VOICE_X = 245;       // sekmeler
const int      KY_Y0 = 86, KY_DY = 50, KY_H = 46, KY_X = 20, KY_W = 440, KY_BTN_W = 62;       // hafıza satırları; sağda EDIT / DEL
const int      KYB_BACK_X = 20, KYB_DN_X = 170, KYB_UP_X = 320, KYB_W = 140;
enum { KY_IDLE = 0, KY_CW, KY_VOICE };

static char*    kyText = nullptr;                        // PSRAM: KY_MEMS x (KY_TEXT_MAX + 1)
static uint8_t* kyBuf = nullptr;                         // PSRAM: çalınan ya da yüklenen ses (KY_VOICE_MAX)
static bool     kyLoaded = false;
static uint8_t  kyWpm = 20, kyView = 0, kyState = KY_IDLE;      // kyView: 0 CW, 1 VOICE
static uint8_t  kyCustom = 0;                            // bit i: hafıza i'nin metni kullanıcı tarafından yazıldı (NVS: kycu)
static int8_t   kySel = -1, kyEdit = -1, kyDelAsk = -1;  // gönderilen hafıza, klavyede düzenlenen, silme onayı bekleyen
static uint32_t kyVoiceLen[5] = {0, 0, 0, 0, 0};         // dosya boyları (bayt = örnek)
static uint32_t kyStartMs = 0, kyDelAskMs = 0, kySamples = 0;
static char     kyNote[64] = "";
static char     kyPlay[KY_TEXT_MAX + 1] = "";            // gönderilen metin
static int      kyPos = 0, kySym = 0, kySegLen = 0, kySegAt = 0;
static bool     kySegTone = false, kyGapNext = false, kyInPro = false;
static uint32_t kyVoiceAt = 0, kyVoiceN = 0;             // çalınan ses: konum ve boy
static uint32_t kyUpBytes = 0;                           // web yüklemesi: tamponda kesintisiz biriken bayt
static int8_t   kyUpMem = -1;
const int       KY_RADIO_LEAD = AUDIO_RATE * 3 / 10;     // telsizde sesten önce 0,3 s sessizlik: karşı telsizin susturucusu açılsın
static bool     kyRadio = false;                         // açık olan sayfa RADIO > KEYER (çizilirken kurulur)
static int      kyLead = 0;
static float    kyAmp = 0, kyGain = 0;                   // telsize giden CW tepesi / ses kaydının çarpanı

static char* kyTextOf(int m) {
  return kyText + m * (KY_TEXT_MAX + 1);
}

static void kyPath(int m, char* out, size_t cap) {
  snprintf(out, cap, "/key%d.pcm", m + 1);
}

// Kullanıcı yazmadıysa: çağrı işaretiyle kurulan hazır metin (çağrı işareti değişince kendiliğinden değişir)
static void kyDefault(int m, char* out, size_t cap) {
  const char* c = cfgCall[0] ? cfgCall : "MYCALL";
  char call[10];
  size_t k = 0;
  for (size_t i = 0; c[i] && c[i] != '-' && k < sizeof(call) - 1; i++) call[k++] = (char)toupper((unsigned char)c[i]);   // SSID gönderilmez
  call[k] = 0;
  switch (m) {
    case 0:  snprintf(out, cap, "CQ CQ CQ DE %s %s K", call, call); break;
    case 1:  snprintf(out, cap, "CQ POTA DE %s %s K", call, call); break;
    case 2:  snprintf(out, cap, "CQ TEST %s %s", call, call); break;
    case 3:  snprintf(out, cap, "TU 73 DE %s [SK]", call); break;
    default: snprintf(out, cap, "%s", call); break;
  }
}

static bool kyMem() {
  if (kyText == nullptr) {
    kyText = (char*)ps_malloc((size_t)KY_MEMS * (KY_TEXT_MAX + 1));
    if (kyText != nullptr) memset(kyText, 0, (size_t)KY_MEMS * (KY_TEXT_MAX + 1));
  }
  return kyText != nullptr;
}

static void kyScanVoices() {
  for (int m = 0; m < KY_MEMS; m++) kyVoiceLen[m] = 0;
  if (!fsReady) return;
  FsLockGuard g;
  if (!g.locked) return;
  for (int m = 0; m < KY_MEMS; m++) {
    char p[20];
    kyPath(m, p, sizeof(p));
    fsAtomicRecover(FFat, p);
    if (!FFat.exists(p)) continue;
    File f = FFat.open(p, "r");
    if (f) { const size_t n = f.size(); kyVoiceLen[m] = n <= KY_VOICE_MAX ? (uint32_t)n : 0; f.close(); }
  }
}

static void kyLoad() {
  if (!kyMem()) return;
  Preferences prefs;
  prefs.begin("airradar", true);
  kyWpm = prefs.getUChar("kywpm", 20);
  if (kyWpm < KY_WPM_MIN || kyWpm > KY_WPM_MAX) kyWpm = 20;
  kyCustom = prefs.getUChar("kycu", 0);
  for (int m = 0; m < KY_MEMS; m++) {
    char key[8];
    snprintf(key, sizeof(key), "kyt%d", m);
    char* t = kyTextOf(m);
    t[0] = 0;
    if (kyCustom & (1 << m)) prefs.getString(key, t, KY_TEXT_MAX + 1);
  }
  prefs.end();
  kyScanVoices();
  kyLoaded = true;
}

// Hafızanın gönderilecek metni (kullanıcınınki ya da hazır metin)
static void kyGetText(int m, char* out, size_t cap) {
  if (kyText != nullptr && (kyCustom & (1 << m))) snprintf(out, cap, "%s", kyTextOf(m));
  else kyDefault(m, out, cap);
}

// Metni denetler ve büyük harfe çevirir: harf, rakam, boşluk, / ? . , = ve [AR] gibi köşeli parantezli prosign
static bool kyNormalize(const char* in, char* out, size_t cap) {
  size_t k = 0;
  bool pro = false;
  int proLen = 0;
  while (*in == ' ') in++;
  for (; *in; in++) {
    char ch = (char)toupper((unsigned char)*in);
    if (ch == '[') { if (pro) return false; pro = true; proLen = 0; }
    else if (ch == ']') { if (!pro || proLen < 2) return false; pro = false; }
    else if (pro) { if (morseCode(ch) == nullptr || ++proLen > 4) return false; }
    else if (ch != ' ' && morseCode(ch) == nullptr) return false;
    if (ch == ' ' && k > 0 && out[k - 1] == ' ') continue;            // art arda boşluk tek boşluk
    if (k + 1 >= cap) return false;
    out[k++] = ch;
  }
  if (pro) return false;
  while (k > 0 && out[k - 1] == ' ') k--;
  out[k] = 0;
  return true;
}

// m hafızasının metnini kaydeder; boş metin hazır metne döner
static bool kySetText(int m, const char* text) {
  if (m < 0 || m >= KY_MEMS || !kyMem()) return false;
  char t[KY_TEXT_MAX + 1];
  if (!kyNormalize(text, t, sizeof(t))) return false;
  char key[8];
  snprintf(key, sizeof(key), "kyt%d", m);
  if (t[0]) { snprintf(kyTextOf(m), KY_TEXT_MAX + 1, "%s", t); kyCustom |= (uint8_t)(1 << m); }
  else      { kyTextOf(m)[0] = 0; kyCustom &= (uint8_t)~(1 << m); }
  Preferences prefs;
  prefs.begin("airradar", false);
  if (t[0]) prefs.putString(key, t); else prefs.remove(key);
  prefs.putUChar("kycu", kyCustom);
  prefs.end();
  return true;
}

static void kySaveWpm() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("kywpm", kyWpm);
  prefs.end();
}

// ---------- gönderim ----------
static bool kyPage() {
  return screen == SCR_KEYER || screen == SCR_RADIO_KEYER;
}

static void kyStop(const char* note) {
  note = (uiLang == LANG_TR && strcmp(note, "SENT") == 0) ? "GÖNDERİLDİ" : tr(note);   // v5.60: language (SENT is also the "sent messages" tab, which reads GİDEN)
  if (kyState == KY_IDLE) return;
  Serial.printf("Keyer: M%d durdu (%s), %lu ornek\n", (int)kySel + 1, note, (unsigned long)kySamples);
  kyState = KY_IDLE;
  kySel = -1;
  snprintf(kyNote, sizeof(kyNote), "%s", note);
}

// Kullanıcı durdurdu: telsize gidiyorsa önce PTT bırakılır (o da kyRadioEnd ile buraya döner)
static void kyAbort(const char* note) {
  if (kyState != KY_IDLE && rdKeyOn()) rdTxStop(note, millis());
  else kyStop(note);
}

// Telsiz gönderimi bitti (58_yardimci_telsiz.ino). why boş: ileti sonuna kadar gitti
static void kyRadioEnd(const char* why) {
  kyStop(why[0] ? why : "SENT");
  if (screen == SCR_RADIO_KEYER) drawKeyer();
}

// Hazırlanan hafızayı (kyState kurulu) telsize yollamaya başlar
static bool kyRadioStart() {
  uint32_t n = kyVoiceN;
  if (kyState == KY_CW) {                                // süreyi önceden say: yarıda kesilecek ileti hiç gönderilmez
    n = 0;
    while (kyNextSeg()) n += (uint32_t)kySegLen;
    kyPos = kySym = kySegLen = kySegAt = 0;
    kySegTone = kyGapNext = kyInPro = false;
  } else {
    int pk = 16;                                         // kısık kayıtta en çok 18 dB yükseltme (mikrofondaki gibi)
    for (uint32_t i = 0; i < kyVoiceN; i++) { const int a = abs((int)kyBuf[i] - 128); if (a > pk) pk = a; }
    kyGain = (float)rdTarget() / pk;
  }
  kyAmp = (float)rdTarget();
  kyLead = KY_RADIO_LEAD;
  const uint32_t ms = (n + KY_RADIO_LEAD) / (AUDIO_RATE / 1000);
  const char* no = nullptr;
  if (ms + 200 > lk::RADIO_KEYER_TOT_MS) snprintf(kyNote, sizeof(kyNote), tr("M%d IS TOO LONG: %lu s, LIMIT 30 s"), (int)kySel + 1, (unsigned long)((ms + 999) / 1000));
  else no = rdKeyStart(millis());
  if (no != nullptr) snprintf(kyNote, sizeof(kyNote), "%s", tr(no));
  if (rdKeyOn()) return true;
  kyState = KY_IDLE;
  kySel = -1;
  return false;
}

static bool kyStartCw(int m) {
  kyGetText(m, kyPlay, sizeof(kyPlay));
  if (!kyPlay[0]) { snprintf(kyNote, sizeof(kyNote), tr("M%d IS EMPTY"), m + 1); return false; }
  if (!kyRadio && !sndBegin()) { snprintf(kyNote, sizeof(kyNote), tr("SOUND IS OFF (SETTINGS > SOUND)")); return false; }
  kyPos = kySym = kySegLen = kySegAt = 0;
  kySegTone = kyGapNext = kyInPro = false;
  kySamples = 0;
  kySel = (int8_t)m;
  kyStartMs = millis();
  kyState = KY_CW;
  kyNote[0] = 0;
  Serial.printf("Keyer: M%d CW, %d WPM, %s: %s\n", m + 1, (int)kyWpm, kyRadio ? "telsiz" : "hoparlor", kyPlay);
  return kyRadio ? kyRadioStart() : true;
}

static bool kyStartVoice(int m) {
  if (kyVoiceLen[m] == 0) { snprintf(kyNote, sizeof(kyNote), tr("M%d HAS NO RECORDING"), m + 1); return false; }
  if (kyUpMem >= 0 && kyUpBytes > 0) { snprintf(kyNote, sizeof(kyNote), tr("AN UPLOAD IS IN PROGRESS")); return false; }
  if (kyBuf == nullptr) kyBuf = (uint8_t*)ps_malloc(KY_VOICE_MAX);
  if (kyBuf == nullptr) { snprintf(kyNote, sizeof(kyNote), tr("NO MEMORY")); return false; }
  char p[20];
  kyPath(m, p, sizeof(p));
  size_t got = 0;
  {
    FsLockGuard g;
    if (g.locked) {
      File f = FFat.open(p, "r");
      if (f) { got = f.read(kyBuf, kyVoiceLen[m]); f.close(); }
    }
  }
  if (got != kyVoiceLen[m] || got == 0) { snprintf(kyNote, sizeof(kyNote), tr("COULD NOT READ M%d"), m + 1); return false; }
  if (!kyRadio && !sndBegin()) { snprintf(kyNote, sizeof(kyNote), tr("SOUND IS OFF (SETTINGS > SOUND)")); return false; }
  kyVoiceN = (uint32_t)got;
  kyVoiceAt = 0;
  kySamples = 0;
  kySel = (int8_t)m;
  kyStartMs = millis();
  kyState = KY_VOICE;
  kyNote[0] = 0;
  Serial.printf("Keyer: M%d ses, %lu ornek, %s\n", m + 1, (unsigned long)kyVoiceN, kyRadio ? "telsiz" : "hoparlor");
  return kyRadio ? kyRadioStart() : true;
}

// Sıradaki CW bölümü: ton (nokta 1, çizgi 3 birim) ya da sessizlik (öğe arası 1, harf arası 3, kelime arası 7).
// Köşeli parantez içindeki harfler arasına harf boşluğu konmaz (prosign).
static bool kyNextSeg() {
  const int unit = AUDIO_RATE * 12 / (10 * (int)kyWpm);   // 1,2 / WPM saniye
  for (;;) {
    char ch = kyPlay[kyPos];
    if (ch == 0) return false;
    if (ch == '[') { kyInPro = true; kyPos++; kySym = 0; continue; }
    if (ch == ']') {                                      // prosign bitti: harf boşluğu
      kyInPro = false; kyPos++; kySym = 0; kyGapNext = false;
      kySegTone = false; kySegLen = unit * 2; kySegAt = 0;              // (son öğenin 1 birimi çalındı: 3'e tamamla)
      return true;
    }
    const char* code = morseCode(ch);
    if (code == nullptr) {                                // boşluk: önceki harfin 3 birimi çalındı, 7'ye tamamla
      kyPos++; kySym = 0; kyGapNext = false;
      kySegTone = false; kySegLen = unit * 4; kySegAt = 0;
      return true;
    }
    if (kyGapNext) {                                      // az önce bir öğe çalındı
      kyGapNext = false;
      kySegTone = false; kySegAt = 0;
      if (code[kySym] != 0 || kyInPro) {                  // öğe arası (prosign içinde harf bitse de 1 birim)
        if (code[kySym] == 0) { kyPos++; kySym = 0; }
        kySegLen = unit;
        return true;
      }
      kyPos++; kySym = 0;
      kySegLen = unit * 3;                                // harf arası
      return true;
    }
    if (code[kySym] == 0) { kyPos++; kySym = 0; continue; }
    kySegTone = true;
    kySegLen = unit * (code[kySym] == '-' ? 3 : 1);
    kySegAt = 0;
    kySym++;
    kyGapNext = true;
    return true;
  }
}

// Gönderilen hafızanın sıradaki sesi: en çok max örnek yazar (CW'de bölüm sonunda kısa kalır). 0: bitti
static int kyFill(int16_t* out, int max, float cw, float voice) {
  int n = 0;
  if (kyState == KY_CW) {
    const float w = 2.0f * (float)M_PI * (float)MORSE_HZ[morseToneIdx] / AUDIO_RATE;
    if (kySegAt >= kySegLen && !kyNextSeg()) return 0;
    n = kySegLen - kySegAt < max ? kySegLen - kySegAt : max;
    for (int i = 0; i < n; i++) {
      const int k = kySegAt + i;
      float env = 1.0f;                                   // 5 ms yumuşak başlangıç ve bitiş: tık sesi olmasın
      if (k < 80) env = k / 80.0f; else if (k > kySegLen - 80) env = (kySegLen - k) / 80.0f;
      out[i] = kySegTone ? (int16_t)(sinf(w * k) * cw * (env < 0 ? 0 : env)) : (int16_t)0;
    }
    kySegAt += n;
  } else if (kyState == KY_VOICE) {
    n = kyVoiceN - kyVoiceAt < (uint32_t)max ? (int)(kyVoiceN - kyVoiceAt) : max;
    for (int i = 0; i < n; i++) out[i] = (int16_t)(((int)kyBuf[kyVoiceAt + i] - 128) * voice);
    kyVoiceAt += (uint32_t)n;
  }
  kySamples += (uint32_t)n;
  return n;
}

// Telsize gidecek sıradaki parça (n örnek, sonu sıfırla doldurulur). false: ileti bitti
static bool kyRadioPart(int16_t* out, int n) {
  memset(out, 0, sizeof(int16_t) * n);
  if (kyLead > 0) { kyLead -= n; return true; }
  int k = 0;
  while (k < n) {
    const bool ses = kyState == KY_VOICE;
    const int got = kyFill(out + k, n - k, kyAmp, kyGain);
    if (got == 0) break;
    if (ses) for (int i = k; i < k + got; i++) {         // mikrofondaki gibi: tepe tondan 2,5 dB yukarıda, kısık heceler en çok 9,5 dB yükselir
      const float u = out[i] / kyAmp;                    // -1 .. 1 (8 bitlik kaydın gürültüsü için mikrofondan daha az sıkıştırılır)
      out[i] = (int16_t)(kyAmp * (4.0f / 3.0f) * 3.0f * u / (1.0f + 2.0f * fabsf(u)));
    }
    k += got;
  }
  return k > 0;
}

// Ana döngüden: tamponda yer oldukça sıradaki sesi yazar; sayfadan çıkılınca ve süre dolunca durur
static void kyService(uint32_t now) {
  // 5.52.1: süreler işaretli hesaplanır. "now" döngünün başında alınır; dokunma aynı turda daha sonra işlenip
  // kyStartMs = millis() yazdığında now, kyStartMs'ten birkaç ms KÜÇÜK kalır. İşaretsiz çıkarma bunu 49 güne
  // çevirip gönderimi başladığı anda "TIME LIMIT" diye durduruyordu (kartta görüldü; simülatörde saat tur içinde ilerlemez).
  if (kyDelAsk >= 0 && (int32_t)(now - kyDelAskMs) > 3000) { kyDelAsk = -1; if (kyPage()) drawKeyer(); }
  if (kyState == KY_IDLE || rdKeyOn()) return;           // (telsize gideni rdService yürütür)
  if (screen != SCR_KEYER) { kyStop("stopped: page closed"); return; }
  if ((int32_t)(now - kyStartMs) > (int32_t)(kyState == KY_CW ? KY_CW_MAX_MS : KY_VOICE_MAX_MS)) { kyStop("STOPPED: TIME LIMIT"); drawKeyer(); return; }
  int16_t chunk[160];
  for (int guard = 0; guard < 24; guard++) {              // tur başına en çok 0,24 s
    if (AUDIO_RING - (audioHead - audioTail) < 160) return;
    const int n = kyFill(chunk, 160, 6000.0f, 96.0f);     // ses kaydı: 8 bit -> 16 bit, tepe ~12000
    if (n == 0) { kyStop("SENT"); drawKeyer(); return; }
    audioPush(chunk, n);
  }
}

// ---------- sayfa ----------
static void drawKeyerRow(int m) {
  const int y = KY_Y0 + m * KY_DY;
  const bool on = kyState != KY_IDLE && kySel == m;
  const uint16_t c = on ? (uint16_t)TFT_YELLOW : greenBright;
  char t[KY_TEXT_MAX + 1], v[40];
  lcd.fillRect(KY_X, y, KY_W, KY_H, TFT_BLACK);
  uiKutu(KY_X, y, KY_W - KY_BTN_W - 6, KY_H, 0, on ? (uint16_t)TFT_YELLOW : greenDim);
  lcd.setTextDatum(middle_left);
  lcd.setTextSize(2);
  lcd.setTextColor(c, TFT_BLACK);
  snprintf(v, sizeof(v), "M%d", m + 1);
  lcd.drawString(v, KY_X + 8, y + KY_H / 2);
  lcd.setTextSize(1);
  if (kyView == 0) {
    kyGetText(m, t, sizeof(t));
    lcd.setTextColor(on ? (uint16_t)TFT_YELLOW : (kyCustom & (1 << m)) ? greenBright : green, TFT_BLACK);
    const size_t tl = strlen(t);
    if (tl <= 27) {                                      // kısa metin büyük yazıyla (27 karakter sığar)
      lcd.setTextSize(2);
      lcd.drawString(t, KY_X + 42, y + KY_H / 2);
    } else {                                             // uzun metin küçük yazıyla, en çok iki satır (satır başına 50)
      char a[52];
      snprintf(a, sizeof(a), "%.50s", t);
      lcd.drawString(a, KY_X + 46, y + (tl > 50 ? 15 : KY_H / 2));
      if (tl > 50) lcd.drawString(t + 50, KY_X + 46, y + 31);
    }
  } else {
    if (kyVoiceLen[m]) snprintf(v, sizeof(v), tr("recording, %lu.%lu s"), (unsigned long)(kyVoiceLen[m] / AUDIO_RATE), (unsigned long)(kyVoiceLen[m] % AUDIO_RATE * 10 / AUDIO_RATE));
    else snprintf(v, sizeof(v), tr("empty - upload from the web panel"));
    lcd.setTextColor(on ? (uint16_t)TFT_YELLOW : kyVoiceLen[m] ? greenBright : green, TFT_BLACK);
    if (kyVoiceLen[m]) lcd.setTextSize(2);
    lcd.drawString(v, KY_X + (kyVoiceLen[m] ? 42 : 46), y + KY_H / 2);
  }
  if (kyView == 0) uiButton(KY_X + KY_W - KY_BTN_W, y, KY_BTN_W, KY_H, tr("EDIT"), false);
  else if (kyVoiceLen[m]) uiButton(KY_X + KY_W - KY_BTN_W, y, KY_BTN_W, KY_H, kyDelAsk == m ? tr("SURE") : tr("DEL"), kyDelAsk == m);
}

static void drawKeyerStatus() {
  char s[80];
  lcd.fillRect(15, 340, 450, 56, TFT_BLACK);
  if (kyState != KY_IDLE) snprintf(s, sizeof(s), tr("SENDING M%d - tap any memory to stop"), (int)kySel + 1);
  else if (kyNote[0]) snprintf(s, sizeof(s), "%s", kyNote);
  else if (kyView == 0) snprintf(s, sizeof(s), tr("%d WPM, %d Hz - tap a memory to send"), (int)kyWpm, (int)MORSE_HZ[morseToneIdx]);
  else snprintf(s, sizeof(s), tr("tap a recording to send"));
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  lcd.setTextColor(kyState != KY_IDLE ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
  lcd.drawString(s, 240, 358);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (kyRadio) {
    char c[48];
    rdChanText(rdSelected(), c, sizeof(c));
    snprintf(s, sizeof(s), tr("output: radio, %s"), c);
    lcd.drawString(s, 240, 380);
    lcd.drawString(tr("one tap transmits, 30 s at most; a second tap stops it"), 240, 392);
    return;
  }
  lcd.drawString(tr("output: speaker - the radio sends on VOX"), 240, 380);
  lcd.drawString(tr("KEY / PTT lines and the paddle input come with the C6 board"), 240, 392);
}

static void drawKeyer() {
  if (!kyLoaded) kyLoad();
  kyRadio = screen == SCR_RADIO_KEYER;
  uiTitle(tr(kyRadio ? "RADIO KEYER" : "KEYER"));
  uiButton(KYT_CW_X, KYT_Y, KYT_W, KYT_H, tr("CW"), kyView == 0);
  uiButton(KYT_VOICE_X, KYT_Y, KYT_W, KYT_H, tr("VOICE"), kyView == 1);
  for (int m = 0; m < KY_MEMS; m++) drawKeyerRow(m);
  drawKeyerStatus();
  uiButton(KYB_BACK_X, MB_Y, KYB_W, MB_H, tr("BACK"), false);
  if (kyView == 0) {
    uiButton(KYB_DN_X, MB_Y, KYB_W, MB_H, tr("WPM -"), false);
    uiButton(KYB_UP_X, MB_Y, KYB_W, MB_H, tr("WPM +"), false);
  } else {
    lcd.fillRect(KYB_DN_X, MB_Y, 300, MB_H, TFT_BLACK);
  }
}

static bool kyDeleteVoice(int m) {
  if (m < 0 || m >= KY_MEMS) return false;
  char p[20];
  kyPath(m, p, sizeof(p));
  {
    FsLockGuard g;
    if (!g.locked) return false;
    if (FFat.exists(p)) FFat.remove(p);
  }
  kyVoiceLen[m] = 0;
  return true;
}

static void keyerTap(int x, int y) {
  if (inRect(x, y, KYB_BACK_X, MB_Y, KYB_W, MB_H)) { kyAbort("stopped"); kyNote[0] = 0; kyDelAsk = -1; showScreen(kyRadio ? SCR_RADIO : SCR_HAM_TOOLS); return; }
  if (kyState != KY_IDLE) {                              // gönderirken: bir hafızaya dokunmak durdurur
    if (y >= KY_Y0 && y < KY_Y0 + KY_MEMS * KY_DY) { kyAbort("STOPPED"); drawKeyer(); }
    return;
  }
  if (inRect(x, y, KYT_CW_X, KYT_Y, KYT_W, KYT_H))    { if (kyView != 0) { kyView = 0; kyNote[0] = 0; kyDelAsk = -1; drawKeyer(); } return; }
  if (inRect(x, y, KYT_VOICE_X, KYT_Y, KYT_W, KYT_H)) { if (kyView != 1) { kyView = 1; kyNote[0] = 0; kyScanVoices(); drawKeyer(); } return; }
  if (kyView == 0 && (inRect(x, y, KYB_DN_X, MB_Y, KYB_W, MB_H) || inRect(x, y, KYB_UP_X, MB_Y, KYB_W, MB_H))) {
    const int d = x >= KYB_UP_X ? 1 : -1;
    if ((int)kyWpm + d >= KY_WPM_MIN && (int)kyWpm + d <= KY_WPM_MAX) { kyWpm = (uint8_t)((int)kyWpm + d); kySaveWpm(); }
    kyNote[0] = 0;
    drawKeyerStatus();
    return;
  }
  for (int m = 0; m < KY_MEMS; m++) {
    const int ry = KY_Y0 + m * KY_DY;
    if (!inRect(x, y, KY_X, ry, KY_W, KY_H)) continue;
    const bool btn = x >= KY_X + KY_W - KY_BTN_W;
    if (kyView == 0 && btn) {                            // EDIT: klavye
      char t[KY_TEXT_MAX + 1];
      kyGetText(m, t, sizeof(t));
      kyEdit = (int8_t)m;
      openKeyboard(KB_KEYER, "CW MEMORY", "A-Z 0-9 / ? . , =  [AR]: prosign", t, KY_TEXT_MAX, 1);
      return;
    }
    if (kyView == 1 && btn) {                            // DEL: ikinci dokunuşla siler
      if (kyVoiceLen[m] == 0) return;
      if (kyDelAsk == m) { kyDeleteVoice(m); kyDelAsk = -1; snprintf(kyNote, sizeof(kyNote), tr("M%d RECORDING DELETED"), m + 1); }
      else { kyDelAsk = (int8_t)m; kyDelAskMs = millis(); kyNote[0] = 0; }
      drawKeyer();
      return;
    }
    kyDelAsk = -1;
    if (kyView == 0) kyStartCw(m); else kyStartVoice(m);
    drawKeyer();
    return;
  }
}

static void keyerKeyboardDone(bool ok) {
  if (ok && kyEdit >= 0) {
    if (!kySetText(kyEdit, kbText)) { kbShowError("ONLY A-Z 0-9 / ? . , = AND [AR]"); return; }
    snprintf(kyNote, sizeof(kyNote), kbText[0] ? tr("M%d SAVED") : tr("M%d: DEFAULT TEXT"), (int)kyEdit + 1);
  }
  kyEdit = -1;
  showScreen(kyRadio ? SCR_RADIO_KEYER : SCR_KEYER);
}

// ---------- web paneli (80_web.ino) ----------
// {"ok":true,"wpm":20,"max":192000,"cw":[{"text":"..","custom":true},..],"voice":[bayt,..]}
static size_t kyWebJson(char* out, size_t cap) {
  if (!kyLoaded) kyLoad();
  kyScanVoices();
  size_t n = (size_t)snprintf(out, cap, "{\"ok\":true,\"wpm\":%d,\"max\":%lu,\"rate\":%d,\"busy\":%s,\"cw\":[", (int)kyWpm, (unsigned long)KY_VOICE_MAX, AUDIO_RATE, kyState != KY_IDLE ? "true" : "false");
  for (int m = 0; m < KY_MEMS && n < cap - 120; m++) {
    char t[KY_TEXT_MAX + 1];
    kyGetText(m, t, sizeof(t));                          // (metinde tırnak ve ters bölü olamaz: kyNormalize)
    n += (size_t)snprintf(out + n, cap - n, "%s{\"text\":\"%s\",\"custom\":%s}", m ? "," : "", t, (kyCustom & (1 << m)) ? "true" : "false");
  }
  n += (size_t)snprintf(out + n, cap - n, "],\"voice\":[");
  for (int m = 0; m < KY_MEMS && n < cap - 40; m++) n += (size_t)snprintf(out + n, cap - n, "%s%lu", m ? "," : "", (unsigned long)kyVoiceLen[m]);
  n += (size_t)snprintf(out + n, cap - n, "]}");
  return n;
}

static bool kyWebSetText(int m, const char* body, size_t len) {
  if (!kyLoaded) kyLoad();
  char t[KY_TEXT_MAX + 4];
  if (len > KY_TEXT_MAX) return false;
  memcpy(t, body, len);
  t[len] = 0;
  const bool ok = kySetText(m, t);
  if (ok && kyPage()) drawKeyer();
  return ok;
}

static bool kyWebSetWpm(int v) {
  if (v < KY_WPM_MIN || v > KY_WPM_MAX) return false;
  if (!kyLoaded) kyLoad();
  kyWpm = (uint8_t)v;
  kySaveWpm();
  if (kyPage()) drawKeyer();
  return true;
}

// Ses yüklemesinin bir parçası (off: tampondaki yeri). Gönderim sürerken yükleme alınmaz.
static bool kyWebPart(int m, size_t off, const uint8_t* data, size_t len) {
  if (m < 0 || m >= KY_MEMS || kyState != KY_IDLE) return false;
  if (off > KY_VOICE_MAX || len > KY_VOICE_MAX - off) return false;
  if (kyBuf == nullptr) kyBuf = (uint8_t*)ps_malloc(KY_VOICE_MAX);
  if (kyBuf == nullptr) return false;
  if (off == 0) { kyUpBytes = 0; kyUpMem = (int8_t)m; }
  if (kyUpMem != m) return false;
  memcpy(kyBuf + off, data, len);
  if (off == kyUpBytes) kyUpBytes = (uint32_t)(off + len);
  return true;
}

// Yükleme bitti: total bayt kesintisiz geldiyse dosyaya yazar. Dönüş: 0 tamam, 1 eksik, 2 yazılamadı
static int kyWebDone(int m, size_t total) {
  if (m < 0 || m >= KY_MEMS || kyUpMem != m || total == 0 || total > KY_VOICE_MAX || kyUpBytes != total) { kyUpBytes = 0; kyUpMem = -1; return 1; }
  char p[20];
  kyPath(m, p, sizeof(p));
  const bool ok = fsReady && fsAtomicWrite(FFat, p, kyBuf, total);
  kyUpBytes = 0;
  kyUpMem = -1;
  if (!ok) return 2;
  kyVoiceLen[m] = (uint32_t)total;
  Serial.printf("Keyer: M%d ses yuklendi, %lu bayt\n", m + 1, (unsigned long)total);
  if (kyPage()) drawKeyer();
  return 0;
}

static bool kyWebDelete(int m) {
  if (kyState != KY_IDLE) return false;
  const bool ok = kyDeleteVoice(m);
  if (ok && kyPage()) drawKeyer();
  return ok;
}

// =====================================================================================================
// MODÜL: Mors ve DTMF (HAM RADIO > TOOLS > MORSE / DTMF)
// Mors çalıştırıcı (Farnsworth, Koch), mikrofondan Mors çözücü, DTMF tuş takımı ve çözücü ekranları.
// Mikrofon örneklerini işleyen DTMF süzgeçleri ses bölümünde (ana dosya) kalır.
// Ana dosyadan ayrıldı (5.21); kod değişmedi.
// =====================================================================================================

// ---------- TOOLS: MORSE TRAINER ----------
// Rastgele harf / rakam / çağrı işareti / kısaltma / Koch yöntemi ya da yazılan metin hoparlörden Mors olarak çalınır.
// Farnsworth aralığı (hamMorseGapMs) ve Koch L1..L40 (HAM_KOCH_ORDER) desteklenir.
enum { MSE_SPEED = 0, MSE_FARN, MSE_TONE, MSE_CONTENT, MSE_KOCH, MSE_IO, MSE_ROWS };
const int MSE_Y0 = 48, MSE_H = 36, MSE_DY = 40;
const int MORSE_SPEEDS = 6, MORSE_FARN_N = 7, MORSE_TONES = 4, MORSE_CONTENTS = 6;
static const uint8_t  MORSE_WPM[MORSE_SPEEDS] = {10, 12, 15, 18, 20, 25};
static const uint8_t  MORSE_FARN_WPM[MORSE_FARN_N] = {0, 5, 8, 10, 12, 15, 18};  // 0: OFF
static const uint16_t MORSE_HZ[MORSE_TONES] = {500, 600, 700, 800};
static const char* const MORSE_CONTENT[MORSE_CONTENTS] = {"LETTERS", "DIGITS", "LETTERS + DIGITS", "CALLSIGNS", "WORDS + Q CODES", "KOCH METHOD"};
static uint8_t  morseSpeedIdx = 2, morseFarnIdx = 0, morseToneIdx = 1, morseContent = 0, morseKochLvl = 2;   // NVS: mwpm, mfrn, mhz, mcon, mkch
static char     morseText[62] = "";
static bool     morseShown = false, morsePlaying = false;
static int      morsePos = 0, morseSym = 0, morseSegLen = 0, morseSegAt = 0;  // çalınan harf, işaret, bölümün boyu ve konumu (örnek)
static bool     morseSegTone = false, morseGapNext = false;
static uint32_t morseSamples = 0;                                             // bu çalmada üretilen örnek (sınama için)

static const char* morseCode(char ch) {
  static const char* const LET[26] = {".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.."};
  static const char* const DIG[10] = {"-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----."};
  ch = (char)toupper((unsigned char)ch);
  if (ch >= 'A' && ch <= 'Z') return LET[ch - 'A'];
  if (ch >= '0' && ch <= '9') return DIG[ch - '0'];
  switch (ch) {
    case '/': return "-..-.";  case '?': return "..--..";  case '.': return ".-.-.-";  case ',': return "--..--";  case '=': return "-...-";
    default:  return nullptr;                              // (boşluk ve bilinmeyen: kelime arası)
  }
}

static int morseEffWpm() {
  if (morseFarnIdx == 0 || morseFarnIdx >= MORSE_FARN_N) return 0;
  const int eff = (int)MORSE_FARN_WPM[morseFarnIdx];
  return eff < (int)MORSE_WPM[morseSpeedIdx] ? eff : 0;
}

static void morseLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  morseSpeedIdx = prefs.getUChar("mwpm", 2) % MORSE_SPEEDS;
  morseFarnIdx  = prefs.getUChar("mfrn", 0) % MORSE_FARN_N;
  if (morseFarnIdx > 0 && MORSE_FARN_WPM[morseFarnIdx] >= MORSE_WPM[morseSpeedIdx]) morseFarnIdx = 0;
  morseToneIdx  = prefs.getUChar("mhz", 1) % MORSE_TONES;
  morseContent  = prefs.getUChar("mcon", 0) % MORSE_CONTENTS;
  morseKochLvl  = prefs.getUChar("mkch", 2);
  if (morseKochLvl < 1 || morseKochLvl > (uint8_t)HAM_KOCH_COUNT) morseKochLvl = 2;
  prefs.end();
}

static void morseSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("mwpm", morseSpeedIdx);
  prefs.putUChar("mfrn", morseFarnIdx);
  prefs.putUChar("mhz", morseToneIdx);
  prefs.putUChar("mcon", morseContent);
  prefs.putUChar("mkch", morseKochLvl);
  prefs.end();
}

// Seçili türe göre yeni bir alıştırma metni üretir
static void morseNewText() {
  static const char* const PRE[16] = {"TA", "TB", "DL", "G", "F", "I", "K", "W", "JA", "SP", "OK", "UR", "LZ", "YO", "SV", "EA"};
  static const char* const WORD[24] = {"CQ", "DE", "73", "TNX", "RST", "NAME", "QTH", "PSE", "AGN", "FB", "OM", "599", "ES", "HW", "CPY", "QRZ", "QSL", "QRM", "QSB", "QRP", "QSY", "QRT", "QRX", "QRV"};
  const uint32_t r = esp_random();
  size_t n = 0;
  if (morseContent == 5) {                                // Koch yöntemi: ilk morseKochLvl (1..40) karakter
    const int lvl = morseKochLvl < 1 ? 1 : morseKochLvl > (uint8_t)HAM_KOCH_COUNT ? (int)HAM_KOCH_COUNT : (int)morseKochLvl;
    for (int i = 0; i < 5; i++) morseText[n++] = HAM_KOCH_ORDER[esp_random() % (uint32_t)lvl];
    morseText[n] = 0;
  } else if (morseContent == 3) {
    n = (size_t)snprintf(morseText, sizeof(morseText), "%s%d", PRE[r % 16], (int)((r >> 4) % 10));
    const int letters = 2 + (int)((r >> 8) % 2);
    for (int i = 0; i < letters; i++) morseText[n++] = (char)('A' + (esp_random() % 26));
    morseText[n] = 0;
  } else if (morseContent == 4) {
    snprintf(morseText, sizeof(morseText), "%s %s", WORD[r % 24], WORD[(r >> 8) % 24]);
  } else {
    for (int i = 0; i < 5; i++) {
      const uint32_t q = esp_random();
      const bool digit = morseContent == 1 || (morseContent == 2 && (q & 0x300) == 0);
      morseText[n++] = digit ? (char)('0' + (q % 10)) : (char)('A' + (q % 26));
    }
    morseText[n] = 0;
  }
  morseShown = false;
}

// Metni baştan çalmaya başlar (ses kapalıysa false)
static bool morseStart() {
  morsePlaying = false;
  if (!morseText[0] || !sndBegin()) return false;
  morsePos = morseSym = morseSegLen = morseSegAt = 0;
  morseSegTone = morseGapNext = false;
  morseSamples = 0;
  morsePlaying = true;
  return true;
}

// Sıradaki bölümü hazırlar: ton (nokta 1, çizgi 3 birim) ya da sessizlik (Farnsworth: hamMorseGapMs)
static bool morseNextSeg() {
  const int charWpm = (int)MORSE_WPM[morseSpeedIdx];
  const int effWpm  = morseEffWpm();
  const int unit = AUDIO_RATE * 12 / (10 * charWpm);      // 1,2 / charWpm saniye
  auto gapSamples = [&](int units) -> int {
    const int ms = hamMorseGapMs(charWpm, effWpm, units);
    const int smp = (int)lround((double)ms * AUDIO_RATE / 1000.0);
    return smp > 0 ? smp : unit * units;
  };
  for (;;) {
    const char ch = morseText[morsePos];
    if (ch == 0) return false;
    const char* code = morseCode(ch);
    if (code == nullptr) {                                // boşluk: önceki harfin 3 birimi çalındı, 7'ye tamamla
      morsePos++; morseSym = 0; morseGapNext = false;
      morseSegTone = false;
      const int extra = gapSamples(7) - gapSamples(3);
      morseSegLen = extra > 0 ? extra : unit * 4;
      morseSegAt = 0;
      return true;
    }
    if (morseGapNext) {                                   // az önce bir işaret çalındı: arkasından sessizlik
      morseGapNext = false;
      morseSegTone = false; morseSegAt = 0;
      if (code[morseSym] != 0) { morseSegLen = gapSamples(1); return true; }   // işaret arası (her zaman karakter hızı)
      morsePos++; morseSym = 0;
      morseSegLen = gapSamples(3);                        // harf arası (Farnsworth genişletilmiş)
      return true;
    }
    if (code[morseSym] == 0) { morsePos++; morseSym = 0; continue; }
    morseSegTone = true;
    morseSegLen = unit * (code[morseSym] == '-' ? 3 : 1);
    morseSegAt = 0;
    morseSym++;
    morseGapNext = true;
    return true;
  }
}

// Ana döngüden: tamponda yer oldukça sıradaki sesi yazar
static void morseService() {
  if (!morsePlaying) return;
  if (screen != SCR_HAM_MORSE && screen != SCR_HAM_CWRX) { morsePlaying = false; return; }
  int16_t chunk[160];
  const float w = 2.0f * (float)M_PI * (float)MORSE_HZ[morseToneIdx] / AUDIO_RATE;
  for (int guard = 0; guard < 24; guard++) {              // tur başına en çok 0,24 s
    if (AUDIO_RING - (audioHead - audioTail) < 160) return;
    if (morseSegAt >= morseSegLen && !morseNextSeg()) {
      morsePlaying = false;
      if (screen == SCR_HAM_MORSE) drawHamMorseButtons();
      return;
    }
    const int n = morseSegLen - morseSegAt < 160 ? morseSegLen - morseSegAt : 160;
    for (int i = 0; i < n; i++) {
      const int k = morseSegAt + i;
      float env = 1.0f;                                   // 5 ms yumuşak başlangıç ve bitiş: tık sesi olmasın
      if (k < 80) env = k / 80.0f; else if (k > morseSegLen - 80) env = (morseSegLen - k) / 80.0f;
      chunk[i] = morseSegTone ? (int16_t)(sinf(w * k) * 6000.0f * (env < 0 ? 0 : env)) : (int16_t)0;
    }
    audioPush(chunk, n);
    morseSegAt += n;
    morseSamples += (uint32_t)n;
  }
}

static void drawHamMorseRow(int row) {
  char v[28];
  const int y = MSE_Y0 + row * MSE_DY;
  if (row == MSE_IO) {
    uiButton(SET_X, y, 215, MSE_H, tr("ENCODER >"), false);
    uiButton(SET_X + 225, y, 215, MSE_H, tr("DECODER >"), false);
    return;
  }
  lcd.fillRect(SET_X, y, SET_W, MSE_H, TFT_BLACK);
  lcd.drawRect(SET_X, y, SET_W, MSE_H, (row == MSE_KOCH && morseContent == 5) ? greenBright : greenDim);
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(greenBright, TFT_BLACK);
  if (row == MSE_KOCH) {
    lcd.drawString(tr("KOCH LEVEL"), SET_X + 12, y + MSE_H / 2);
    lcd.drawRect(300, y + 2, 44, MSE_H - 4, greenBright);
    lcd.drawRect(416, y + 2, 42, MSE_H - 4, greenBright);
    lcd.setTextDatum(middle_center);
    lcd.drawString("-", 322, y + MSE_H / 2);
    lcd.drawString("+", 437, y + MSE_H / 2);
    const int lvl = morseKochLvl < 1 ? 1 : morseKochLvl > (uint8_t)HAM_KOCH_COUNT ? (int)HAM_KOCH_COUNT : (int)morseKochLvl;
    snprintf(v, sizeof(v), "L%d %c", lvl, HAM_KOCH_ORDER[lvl - 1]);
    lcd.setTextColor(morseContent == 5 ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
    lcd.drawString(v, 380, y + MSE_H / 2);
    return;
  }
  const char* label = "";
  switch (row) {
    case MSE_SPEED:   label = "CHAR SPEED"; snprintf(v, sizeof(v), "%d WPM", (int)MORSE_WPM[morseSpeedIdx]); break;
    case MSE_FARN:    label = "FARNSWORTH"; { const int e = morseEffWpm(); if (e > 0) snprintf(v, sizeof(v), "%d WPM EFF", e); else snprintf(v, sizeof(v), tr("OFF")); } break;
    case MSE_TONE:    label = "TONE";       snprintf(v, sizeof(v), "%d Hz", (int)MORSE_HZ[morseToneIdx]); break;
    default:          label = "PRACTICE";   snprintf(v, sizeof(v), "%s", tr(MORSE_CONTENT[morseContent])); break;
  }
  lcd.drawString(tr(label), SET_X + 12, y + MSE_H / 2);
  lcd.setTextDatum(middle_right);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(v, SET_X + SET_W - 12, y + MSE_H / 2);
}

static void drawHamMorseButtons() {
  uiButton(MB_NEW_X, MB_Y, MB_NEW_W, MB_H, tr("NEW"), morsePlaying);
  uiButton(MB_REP_X, MB_Y, MB_REP_W, MB_H, tr("REPEAT"), false);
  uiButton(MB_SHOW_X, MB_Y, MB_SHOW_W, MB_H, morseShown ? tr("HIDE") : tr("SHOW"), false);
  uiButton(MB_BACK_X, MB_Y, MB_BACK_W, MB_H, tr("BACK"), false);
}

// Alıştırma alanı: gizliyken soru işaretleri, SHOW ile metin ve nokta-çizgi karşılığı
static void drawHamMorseText() {
  char line[72];
  lcd.fillRect(10, 290, 460, 110, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  if (!morseText[0]) {
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(sndVol == 0 ? tr("SOUND IS MUTED (SETTINGS > SOUND)") : tr("Tap NEW, listen, write it down,"), 240, 326);
    if (sndVol != 0) lcd.drawString(tr("then tap SHOW to check."), 240, 354);
    return;
  }
  size_t n = 0;
  if (morseShown) n = (size_t)snprintf(line, sizeof(line), "%s", morseText);
  else { for (const char* s = morseText; *s && n < sizeof(line) - 1; s++) line[n++] = *s == ' ' ? ' ' : '?'; line[n] = 0; }
  lcd.setTextSize(n <= 12 ? 4 : n <= 18 ? 3 : n <= 36 ? 2 : 1);
  lcd.setTextColor(morseShown ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
  lcd.drawString(line, 240, 320);
  if (morseShown) {                                       // nokta-çizgi karşılığı (uzunsa iki satır, fazlası gösterilmez)
    n = 0;
    int row = 0;
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    for (const char* s = morseText; ; s++) {
      const char* code = *s ? morseCode(*s) : nullptr;
      const size_t add = *s == 0 ? 0 : code ? strlen(code) + 1 : 2;
      if (*s == 0 || n + add > 36) { line[n] = 0; lcd.drawString(line, 240, 358 + row * 22); row++; n = 0; if (*s == 0 || row >= 2) break; }
      if (code) n += (size_t)snprintf(line + n, sizeof(line) - n, "%s ", code); else n += (size_t)snprintf(line + n, sizeof(line) - n, "/ ");
    }
  } else if (sndVol == 0) {
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("SOUND IS MUTED - set a volume under HOME > SETTINGS > SOUND"), 240, 368);
  }
}

static void drawHamMorse() {
  static bool loaded = false;
  if (!loaded) { loaded = true; morseLoad(); }
  uiTitle(tr("MORSE"));
  for (int i = 0; i < MSE_ROWS; i++) drawHamMorseRow(i);
  drawHamMorseText();
  drawHamMorseButtons();
}

// ---------- TOOLS: MORSE DECODER (mikrofon) ----------
// Mikrofonun duyduğu ton açık / kapalı sürelerine çevrilir (birim: 4 ms'lik bölüm). Nokta süresi yalnızca
// işaret (mark) sürelerinden öğrenilir; harf/kelime boşlukları ayrı izlenir (Farnsworth uyumlu).
const int CW_TEXT_MAX = 324, CW_COLS = 36, CW_LINES = 9, CW_HIST = 16, CW_MARKS = 8;
const int CWB_Y = 404, CWB_H = 60;
static char     cwText[CW_TEXT_MAX + 1] = "";
static int      cwLen = 0;
static uint16_t cwMark[CW_MARKS], cwGap[CW_MARKS];      // çözülmeyi bekleyen işaretlerin süreleri ve her birinden önceki boşluk
static int      cwMarks = 0, cwLastGap = 0;
static uint16_t cwMarkHist[CW_HIST];                    // son işaret (mark) süreleri -> saf karakter hızı (cwDit)
static int      cwMarkHistN = 0, cwMarkHistAt = 0;
static uint16_t cwGapHist[CW_HIST];                     // son harf-arası boşluk süreleri -> Farnsworth kelime eşiği
static int      cwGapHistN = 0, cwGapHistAt = 0;
static float    cwDit = 20.0f, cwCharGap = 60.0f, cwFloor = 60.0f, cwPeak = 0.0f;
static float    cwSig = 0.0f, cwMarkPk = 0.0f;          // işaretlerin olağan düzeyi, süren işaretin tepesi
static bool     cwTone = false, cwCharOpen = false, cwSpaceDue = false, cwDirty = false, cwBlockReset = true;
static int      cwRun = 0, cwPend = 0;
static uint16_t cwLevel = 0;
static uint32_t cwDrawMs = 0, cwMeterMs = 0;

static float cwWordThreshold() {
  const float minWord = cwDit * 5.0f;
  // Farnsworth yalnızca harf arası belirgin uzunsa (> 5 nokta) sayılır: öğrenilmemiş ya da hızlanan bir
  // göndericiden kalmış harf arası, normal 7 noktalık kelime arasını yutmasın
  if (cwGapHistN < 3 || cwCharGap < cwDit * 5.0f) return minWord;
  const float farnWord = cwCharGap * 1.75f;
  return farnWord > minWord ? farnWord : minWord;
}

static void cwReset() {
  cwText[0] = 0;
  cwLen = cwMarks = cwLastGap = cwMarkHistN = cwMarkHistAt = cwGapHistN = cwGapHistAt = cwRun = cwPend = 0;
  cwDit = 20.0f;                                        // 80 ms: 15 WPM
  cwCharGap = 60.0f;
  cwFloor = 60.0f;
  cwPeak = cwSig = cwMarkPk = 0.0f;
  cwTone = cwCharOpen = cwSpaceDue = false;
  cwBlockReset = true;
  micDspReset = true;
  micTail = micHead;
  cwDirty = true;
}

static void cwAppend(char ch) {
  if (cwLen >= CW_TEXT_MAX) {                           // dolu: en eski satır düşer
    memmove(cwText, cwText + CW_COLS, (size_t)(cwLen - CW_COLS));
    cwLen -= CW_COLS;
  }
  cwText[cwLen++] = ch;
  cwText[cwLen] = 0;
  cwDirty = true;
}

// İşaret (mark) süresinden nokta süresini öğrenir: >= 3 bölüm (12 ms, 40 WPM dits destekli)
static void cwLearn(int len) {
  if (len < 3) return;                                  // 12 ms'den kısa: parazit
  cwMarkHist[cwMarkHistAt] = (uint16_t)len;
  cwMarkHistAt = (cwMarkHistAt + 1) % CW_HIST;
  if (cwMarkHistN < CW_HIST) cwMarkHistN++;
  if (cwMarkHistN < 3) return;
  int lo1 = 100000, lo2 = 100000, hi = 0;
  for (int i = 0; i < cwMarkHistN; i++) {
    const int v = cwMarkHist[i];
    if (v < lo1) { lo2 = lo1; lo1 = v; } else if (v < lo2) lo2 = v;
    if (v > hi) hi = v;
  }
  if (cwMarkHistN < 6) lo2 = lo1;                       // (az veri varken en kısası; sonra parazite karşı ikinci en kısası)
  if (hi < lo2 * 2) return;                             // hepsi aynı boyda: nokta mı çizgi mi belli değil, kestirim değişmez
  float sum = 0;
  int cnt = 0;
  for (int i = 0; i < cwMarkHistN; i++) if (cwMarkHist[i] >= lo2 && cwMarkHist[i] <= lo2 * 1.7f) { sum += cwMarkHist[i]; cnt++; }
  if (cnt > 0) cwDit = sum / cnt;
  if (cwDit < 6.0f) cwDit = 6.0f;                       // 50 WPM
  if (cwDit > 60.0f) cwDit = 60.0f;                     // 5 WPM
  if (cwCharGap < cwDit * 3.0f) cwCharGap = cwDit * 3.0f;
}

// Boşluk süresini ayrı izler (Farnsworth aralığı WPM kestirimini bozmasın; kelime boşluğu uyarlanır)
static void cwLearnGap(int len) {
  if (len < 3) return;
  if ((float)len <= cwDit * 2.0f || (float)len > cwDit * 24.0f) return;
  cwGapHist[cwGapHistAt] = (uint16_t)len;
  cwGapHistAt = (cwGapHistAt + 1) % CW_HIST;
  if (cwGapHistN < CW_HIST) cwGapHistN++;
  if (cwGapHistN < 3) return;
  int lo1 = 100000, lo2 = 100000;
  for (int i = 0; i < cwGapHistN; i++) {
    const int v = cwGapHist[i];
    if (v < lo1) { lo2 = lo1; lo1 = v; } else if (v < lo2) lo2 = v;
  }
  const int ref = cwGapHistN < 6 ? lo1 : lo2;
  float sum = 0;
  int cnt = 0;
  for (int i = 0; i < cwGapHistN; i++) if (cwGapHist[i] >= ref && cwGapHist[i] <= ref * 1.5f) { sum += cwGapHist[i]; cnt++; }
  if (cnt > 0) {
    cwCharGap = sum / cnt;
    if (cwCharGap < cwDit * 3.0f) cwCharGap = cwDit * 3.0f;
    if (cwCharGap > cwDit * 14.0f) cwCharGap = cwDit * 14.0f;
  }
}

// Bir nokta-çizgi dizisini harf olarak yazar
static void cwEmit(const char* code, bool over) {
  char out = '*';                                       // tanınmayan
  if (!over && code[0]) {
    static const char SET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/?.,=";
    for (const char* c = SET; *c; c++) if (strcmp(morseCode(*c), code) == 0) { out = *c; break; }
  }
  if (cwSpaceDue && cwLen > 0 && cwText[cwLen - 1] != ' ') cwAppend(' ');
  cwSpaceDue = false;
  cwAppend(out);
}

// Biriken işaretleri harfe çevirir. Hız henüz öğrenilmemişken iki harf tek harf gibi birikmiş olabilir:
// işaretlerin arasındaki boşluk (artık bilinen) iki noktadan uzunsa orada bölünür.
static void cwDecodeChar() {
  char code[CW_MARKS + 1];
  int n = 0;
  cwCharOpen = false;
  const int marks = cwMarks < CW_MARKS ? cwMarks : CW_MARKS;
  const bool over = cwMarks > 7;
  const bool truncated = cwMarks > CW_MARKS;
  cwMarks = 0;
  const float wordThr = cwWordThreshold();
  for (int i = 0; i < marks; i++) {
    if (i > 0 && cwGap[i] > cwDit * 2.0f) {
      code[n] = 0;
      cwEmit(code, false);
      n = 0;
      if (cwGap[i] > wordThr) cwSpaceDue = true;
    }
    code[n++] = cwMark[i] > cwDit * 2.0f ? '-' : '.';
  }
  code[n] = 0;
  if (n > 0) cwEmit(code, truncated || (over && n > 7));
}

// 4 ms'lik bir bölüm: ton var mı, süreler, harf ve kelime sonları
static void cwBlock(int amp, bool pure) {
  static int prevAmp = 0;
  static bool prevPure = false;
  static char diag[52];
  static int diagN = 0;
  if (cwBlockReset) {
    cwBlockReset = false;
    prevAmp = 0;
    prevPure = false;
    diagN = 0;
  }
  float thr = cwFloor * 3.0f;
  if (cwPeak * 0.40f > thr) thr = cwPeak * 0.40f;
  if (thr < 300.0f) thr = 300.0f;                        // (kartta ölçülen: sessiz oda 20, tıkırtı 300, hoparlör yakınında ton 3000-6000)
  // Düzey iki bölümün ortalamasıdır (tek bölümlük düşüşler işareti bölmesin). Ton başlarken eşiğin üstü ve
  // saf ton aranır; sürerken eşiğin yarısı yeter (yankı ve dalgalanma işareti kesmesin).
  const float lvl = (amp + prevAmp) * 0.5f;
  const bool raw = cwTone ? (lvl > thr * 0.5f && (pure || prevPure)) : (pure && lvl > thr);
  prevAmp = amp;
  prevPure = pure;
  if (!raw) cwFloor += ((float)amp - cwFloor) * 0.01f;
  if (pure && amp > cwPeak) cwPeak = (float)amp; else cwPeak *= 0.9992f;      // tepe yaklaşık 3 saniyede yarıya iner
  cwLevel = (uint16_t)amp;
  if (raw && lvl > cwMarkPk) cwMarkPk = lvl;
  // Tanı: 200 ms'de bir satır (# ton, + eşiğin üstünde ama saf değil, - saf ama zayıf, . sessiz)
  diag[diagN++] = raw ? '#' : lvl > thr ? '+' : pure ? '-' : '.';
  if (diagN >= 50) {
    diag[diagN] = 0;
    diagN = 0;
    if (screen == SCR_HAM_CWRX) Serial.printf("CW a=%5d thr=%5d fl=%4d pk=%5d dit=%2d %s\n", amp, (int)thr, (int)cwFloor, (int)cwPeak, (int)cwDit, diag);
  }
  cwRun++;
  if (raw != cwTone) {
    if (++cwPend >= 2) {                                // iki bölüm üst üste: durum değişti
      const int len = cwRun - 2;
      if (cwTone) {                                     // işaret bitti
        if (len >= 3) {                                 // (12 ms'den kısa işaret: parazit, 40 WPM = 30 ms dit)
          // Öncekilerden çok daha güçlü bir işaret: öncekiler gürültüydü, öğrenilen hız atılır
          if (cwSig > 0.0f && cwMarkPk > cwSig * 4.0f) { cwMarkHistN = cwMarkHistAt = cwGapHistN = cwGapHistAt = cwMarks = 0; cwDit = 20.0f; cwCharGap = 60.0f; cwSig = cwMarkPk; }
          else cwSig = cwSig <= 0.0f ? cwMarkPk : cwSig + (cwMarkPk - cwSig) * 0.2f;
          if (cwMarks < CW_MARKS) { cwMark[cwMarks] = (uint16_t)len; cwGap[cwMarks] = (uint16_t)(cwMarks > 0 ? cwLastGap : 0); }
          cwMarks++;
          cwCharOpen = true;
          cwLearn(len);
        }
        cwMarkPk = 0.0f;
      } else {                                          // boşluk bitti: harf-arası boşluk ayrı izlenir
        cwLastGap = len > 60000 ? 60000 : len;
        if (len <= cwDit * 10.0f) cwLearn(len);         // (işaret ve boşluk birlikte: algılama gecikmesi işaretleri uzatır, boşlukları kısaltır)
        cwLearnGap(len);
      }
      cwTone = raw;
      cwRun = 2;
      cwPend = 0;
    }
  } else {
    cwPend = 0;
  }
  if (!cwTone) {
    if (cwCharOpen && cwRun > cwDit * 2.0f) cwDecodeChar();                     // harf arası
    if (!cwCharOpen && cwLen > 0 && cwRun > cwWordThreshold()) cwSpaceDue = true; // kelime arası
  }
}

// Mikrofon halkasında bekleyen bölümleri işler
static void cwDrain() {
  while (micTail != micHead) {
    if (micHead - micTail > MIC_RING) micTail = micHead - MIC_RING;           // geride kaldıysa eskileri atla
    const uint16_t v = micRing[micTail & (MIC_RING - 1)];
    micTail++;
    cwBlock(v & 0x7FFF, (v & 0x8000) != 0);
  }
}

static void drawCwMeter() {
  char buf[28];
  // Üst satır: ton düzeyi çubuğu, ton göstergesi ve kestirilen WPM
  const int w = cwLevel >= 4000 ? 230 : (int)((long)cwLevel * 230 / 4000);
  lcd.fillRect(20, 48, w, 14, cwTone ? (uint16_t)TFT_YELLOW : green);
  lcd.fillRect(20 + w, 48, 230 - w, 14, TFT_BLACK);
  lcd.drawRect(19, 47, 232, 16, greenDim);
  lcd.fillCircle(268, 55, 7, cwTone ? (uint16_t)TFT_YELLOW : TFT_BLACK);
  lcd.drawCircle(268, 55, 8, green);
  lcd.setTextDatum(middle_right);
  lcd.setTextSize(2);
  lcd.setTextPadding(170);
  lcd.setTextColor(greenBright, TFT_BLACK);
  if (cwLen > 0 || cwMarks > 0) snprintf(buf, sizeof(buf), "%d WPM", (int)lroundf(300.0f / cwDit)); else snprintf(buf, sizeof(buf), "-- WPM");
  lcd.drawString(buf, 462, 55);
  lcd.setTextPadding(0);

  // Alt satır: canlı Goertzel frekans/ayar çubuğu (450..1650 Hz, 9 dilim) + tepe frekans ve SNR dB
  const int bx0 = 20, by0 = 70, bh = 24, bw = 22, bstep = 26;
  const uint8_t pkBin = cwPitchBin;
  const uint16_t pkHz = cwPitchHz;
  const int snr = (int)cwSnrDb;
  for (int k = 0; k < MIC_FREQS; k++) {
    const int x = bx0 + k * bstep;
    const uint16_t lv = cwPitchBars[k];
    int h = lv >= 3000 ? bh : (int)((long)lv * bh / 3000);
    if (h < 1 && lv > 60) h = 1;
    lcd.fillRect(x, by0, bw, bh - h, TFT_BLACK);
    const uint16_t col = (pkHz != 0 && k == pkBin) ? (uint16_t)TFT_YELLOW : green;
    if (h > 0) lcd.fillRect(x, by0 + bh - h, bw, h, col);
    lcd.drawRect(x, by0, bw, bh, greenDark);
  }
  // Tepe frekans ve SNR göstergesi (sağ taraf: x=264..464)
  lcd.fillRect(262, 69, 206, 36, TFT_BLACK);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  lcd.setTextColor(pkHz ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  if (pkHz) snprintf(buf, sizeof(buf), "%4uHz", (unsigned)pkHz); else snprintf(buf, sizeof(buf), " ---Hz");
  lcd.drawString(buf, 266, 70);
  lcd.setTextDatum(top_right);
  lcd.setTextColor(snr >= 12 ? greenBright : snr >= 6 ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), "SNR %2ddB", snr);
  lcd.drawString(buf, 464, 70);
  // Küçük SNR çubuğu (0..30 dB)
  const int sw = snr >= 30 ? 196 : snr <= 0 ? 0 : snr * 196 / 30;
  lcd.drawRect(266, 92, 198, 8, greenDim);
  if (sw > 0) lcd.fillRect(267, 93, sw, 6, snr >= 12 ? greenBright : (uint16_t)TFT_YELLOW);
}

static void drawCwText() {
  char line[CW_COLS + 1];
  lcd.fillRect(12, 112, 456, 266, TFT_BLACK);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  if (!micReady) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(micStatus, 24, 126);
    return;
  }
  if (cwLen == 0) {
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("Listening..."), 24, 126);
    lcd.drawString(tr("Hold the microphone side of the"), 24, 164);
    lcd.drawString(tr("board near the radio's speaker."), 24, 190);
    lcd.drawString(tr("Tone 450 - 1650 Hz, 8 - 40 WPM."), 24, 228);
    lcd.drawString(tr("Tune radio to peak yellow bar."), 24, 266);
    lcd.drawString(tr("The first letters may be wrong"), 24, 294);
    lcd.drawString(tr("until the speed is learned."), 24, 320);
    return;
  }
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  for (int row = 0; row * CW_COLS < cwLen && row < CW_LINES; row++) {
    snprintf(line, sizeof(line), "%.*s", CW_COLS, cwText + row * CW_COLS);
    lcd.drawString(line, 24, 118 + row * 28);
  }
}

static void drawCwButtons() {
  char g[12];
  snprintf(g, sizeof(g), "GAIN %d", (int)MIC_GAIN_DB[micGainIdx]);
  uiButton(MB_NEW_X, CWB_Y, MB_NEW_W, CWB_H, tr("TEST"), morsePlaying);
  uiButton(MB_REP_X, CWB_Y, MB_REP_W, CWB_H, g, false);
  uiButton(MB_SHOW_X, CWB_Y, MB_SHOW_W, CWB_H, tr("CLEAR"), false);
  uiButton(MB_BACK_X, CWB_Y, MB_BACK_W, CWB_H, tr("BACK"), false);
}

static void drawHamCwRx() {
  static bool loaded = false;
  if (!loaded) {
    Preferences prefs;
    loaded = true;
    prefs.begin("airradar", true);
    micGainIdx = prefs.getUChar("mgain", 2) % MIC_GAINS;
    prefs.end();
  }
  uiTitle(tr("MORSE DECODER"));
  if (micInit() && !micOn) {                            // dinlemeye başla: eski bölümler ve süzgeç durumu sıfırlanır
    cwReset();
    micStart();
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("450", 20, 96);
  lcd.setTextDatum(top_center);
  lcd.drawString(tr("1050 Hz"), 136, 96);
  lcd.setTextDatum(top_right);
  lcd.drawString("1650", 252, 96);
  lcd.drawRect(10, 110, 460, 270, greenDim);
  lcd.setTextDatum(top_center);
  lcd.drawString(tr("* = not recognised - GAIN: dB - TEST: CQ TEST"), 240, 386);
  drawCwMeter();
  drawCwText();
  drawCwButtons();
}

// Ana döngüden: sayfa açıkken mikrofonu dinler ve ekranı tazeler; sayfadan çıkılınca dinleme durur
static void cwService(uint32_t now) {
  if (screen != SCR_HAM_CWRX) { if (screen != SCR_HAM_DTMF && screen != SCR_HAM_SSTV && screen != SCR_APRS_RF && screen != SCR_RADIO) micStop(); return; }
  if (!micReady) return;
  static bool rateSaid = false;
  if (!rateSaid && micStride != 0) { rateSaid = true; Serial.printf("Mikrofon: saniyede %lu ornek geliyor, %s\n", (unsigned long)micRate, micStride == 2 ? "iki kanal sirayla (biri alinir)" : "tek kanal"); }
  const bool wasPlaying = morsePlaying;
  cwDrain();
  if (now - cwMeterMs >= 100) { cwMeterMs = now; drawCwMeter(); }
  if (cwDirty && now - cwDrawMs >= 200) { cwDrawMs = now; cwDirty = false; drawCwText(); }
  static bool lastPlaying = false;
  if (wasPlaying != lastPlaying) { lastPlaying = wasPlaying; drawCwButtons(); }
}

static void cwTap(int x, int y) {
  if (inRect(x, y, MB_BACK_X, CWB_Y, MB_BACK_W, CWB_H)) { micStop(); morsePlaying = false; showScreen(SCR_HAM_MORSE); return; }
  if (inRect(x, y, MB_SHOW_X, CWB_Y, MB_SHOW_W, CWB_H)) { cwReset(); drawCwText(); return; }
  if (inRect(x, y, MB_REP_X, CWB_Y, MB_REP_W, CWB_H)) {
    micGainIdx = (uint8_t)((micGainIdx + 1) % MIC_GAINS);
    micSetGain();
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("mgain", micGainIdx);
    prefs.end();
    cwPeak = 0.0f;                                      // düzey değişti: eşik yeniden öğrenilir
    drawCwButtons();
    return;
  }
  if (inRect(x, y, MB_NEW_X, CWB_Y, MB_NEW_W, CWB_H)) { // hoparlörden bilinen bir metin: hoparlör + mikrofon zincirinin denemesi
    snprintf(morseText, sizeof(morseText), "CQ TEST");
    morseShown = true;
    morseStart();
    drawCwButtons();
  }
}

// ----- DTMF: tuş takımı (hoparlör) ve çözücü (mikrofon) -----
const int DK_X0 = 44, DK_W = 92, DK_DX = 100, DK_Y0 = 156, DK_H = 54, DK_DY = 60;
static char dtmfRx[33] = "", dtmfTx[33] = "";
static uint32_t dtmfMeterMs = 0;

static void dtmfReset() {
  dtmfDspReset = true;
  dtmfTail = dtmfHead;
  dtmfLevel = 0;
  dtmfMuteUntil = 0;
}

static void dtmfAppend(char* buf, char c) {             // son 32 karakter tutulur
  size_t n = strlen(buf);
  if (n >= 32) { memmove(buf, buf + 1, n); n--; }
  buf[n] = c;
  buf[n + 1] = 0;
}

static void drawDtmfLines() {
  lcd.fillRect(12, 50, 456, 78, TFT_BLACK);
  lcd.drawRect(12, 50, 456, 78, greenDim);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("HEARD"), 20, 56);
  lcd.drawString(tr("SENT"), 20, 104);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(dtmfRx[0] ? dtmfRx + (strlen(dtmfRx) > 20 ? strlen(dtmfRx) - 20 : 0) : "-", 64, 60);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(dtmfTx[0] ? dtmfTx + (strlen(dtmfTx) > 30 ? strlen(dtmfTx) - 30 : 0) : "-", 64, 102);
}

static void drawDtmfMeter() {
  const int lvl = dtmfLevel;
  const int w = lvl >= 2000 ? 456 : lvl * 456 / 2000;
  lcd.fillRect(12, 134, 456, 6, TFT_BLACK);
  lcd.fillRect(12, 134, w, 6, lvl > 120 ? greenBright : greenDim);
}

static void drawDtmfButtons() {
  char buf[16];
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  snprintf(buf, sizeof(buf), "GAIN %u dB", (unsigned)MIC_GAIN_DB[micGainIdx]);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, buf, false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("CLEAR"), false);
}

static void drawHamDtmf() {
  static bool loaded = false;
  if (!loaded) {
    Preferences prefs;
    loaded = true;
    prefs.begin("airradar", true);
    micGainIdx = prefs.getUChar("mgain", 2) % MIC_GAINS;
    prefs.end();
  }
  uiTitle(tr("DTMF"));
  dtmfReset();
  dtmfOn = true;
  if (micInit() && !micOn) micStart();
  drawDtmfLines();
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(micReady ? tr("keys play the tone on the speaker - the microphone decodes tones it hears") : micStatus, 240, 144);
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++) {
      char k[2] = {DTMF_KEYS[r][c], 0};
      uiButton(DK_X0 + c * DK_DX, DK_Y0 + r * DK_DY, DK_W, DK_H, k, false);
    }
  drawDtmfMeter();
  drawDtmfButtons();
}

// Bir tuşun iki tonu: 150 ms ses, 80 ms ara
static void dtmfPlay(char key) {
  int r = -1, c = -1;
  for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) if (DTMF_KEYS[i][j] == key) { r = i; c = j; }
  if (r < 0 || !sndBegin()) return;
  const float fr = (float)DTMF_HZ[r], fc = (float)DTMF_HZ[4 + c];
  const int total = AUDIO_RATE * 150 / 1000, gap = AUDIO_RATE * 80 / 1000;
  int16_t chunk[160];
  for (int done = 0; done < total + gap; done += 160) {
    for (int i = 0; i < 160; i++) {
      const int k = done + i;
      float env = 0.0f;
      if (k < total) env = k < 160 ? k / 160.0f : (k > total - 160 ? (total - k) / 160.0f : 1.0f);
      const float t = (float)k / AUDIO_RATE;
      chunk[i] = (int16_t)((sinf(2.0f * (float)M_PI * fr * t) + sinf(2.0f * (float)M_PI * fc * t)) * 3500.0f * env);
    }
    audioPush(chunk, 160);
  }
}

// Ana döngüden: sayfa açıkken çözülen tuşları alır, göstergeyi tazeler; sayfadan çıkınca dinleme biter
static void dtmfService(uint32_t now) {
  if (screen != SCR_HAM_DTMF) { dtmfOn = false; return; }
  bool changed = false;
  while (dtmfTail != dtmfHead) { dtmfAppend(dtmfRx, dtmfRing[dtmfTail & 31]); dtmfTail++; changed = true; }
  if (changed) { Serial.printf("DTMF: %s\n", dtmfRx); drawDtmfLines(); }
  if (now - dtmfMeterMs >= 100) { dtmfMeterMs = now; drawDtmfMeter(); }
}

static void dtmfTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) { micStop(); dtmfOn = false; showScreen(SCR_HAM_TOOLS); return; }
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) { dtmfRx[0] = dtmfTx[0] = 0; dtmfReset(); drawDtmfLines(); return; }
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    micGainIdx = (uint8_t)((micGainIdx + 1) % MIC_GAINS);
    micSetGain();
    lcd.fillScreen(TFT_BLACK);                          // (ayar flaşa yazılırken ekran titrer)
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("mgain", micGainIdx);
    prefs.end();
    drawHamDtmf();
    return;
  }
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++)
      if (inRect(x, y, DK_X0 + c * DK_DX, DK_Y0 + r * DK_DY, DK_W, DK_H)) {
        const char key = DTMF_KEYS[r][c];
        char k[2] = {key, 0};
        uiButton(DK_X0 + c * DK_DX, DK_Y0 + r * DK_DY, DK_W, DK_H, k, true);
        const uint32_t muteEnd = millis() + 220;
        dtmfMuteUntil = muteEnd ? muteEnd : 1;          // K2: kendi tonumuzun HEARD'a geri dönmesini engelle
        dtmfPlay(key);
        dtmfAppend(dtmfTx, key);
        drawDtmfLines();
        uiButton(DK_X0 + c * DK_DX, DK_Y0 + r * DK_DY, DK_W, DK_H, k, false);
        return;
      }
}

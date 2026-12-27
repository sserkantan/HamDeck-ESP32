// SPDX-License-Identifier: GPL-3.0-or-later
// =====================================================================================================
// 83_site_gunluk.ino - projenin sitesi: adres, cihaz hesabı, konsol günlüğünü gönderme (SETTINGS > ACCOUNTS > SITE; SCR_SITE; 5.74)
//
//   ADDRESS       : hdapi klasörünün bulunduğu site; SITE DATA (81), WEB RADIO listeleri (86) ve röle listesi de bunu kullanır (siteUrl)
//   USER/PASSWORD : sitenin yönetim sayfasında (hdapi/yonetim.php > Cihazlar) üretilir; yalnızca cihazın klavyesinden girilir
//   SEND LOGS     : OFF (varsayılan; kopya da tutulmaz), ERRORS, ALL
//   REPEATER LIST : GITHUB (varsayılan) ya da SITE; site cevap vermezse yine GitHub (rptRun, ana dosyada)
//   TEST          : satırsız gönderi; adres, saat ve hesabı dener
//
// Satırlar src/konsol.h'deki halkada bekler; gizli bilgi orada, halkaya girmeden ayıklanır. Gönderme fetchTask'ta (slgRun): 5 dakikada bir,
// hata satırından 30 saniye sonra ya da halkanın yarısı dolunca. Cevap yoksa aralık 1 dakikadan 30 dakikaya uzar. Hesap yanlışsa durur.
//
// PAROLA AĞDAN GEÇMEZ: sertifika doğrulanmadığı için (setInsecure) her gönderi imzalanır:
//   anahtar = SHA256("hamdeck-gunluk:" ad ":" parola);  imza = HMAC-SHA256(anahtar, ad \n zaman \n sıra \n hex(SHA256(gövde)))
// Karşılığı site/hdapi/gunluk_lib.php (gl_gizli, gl_imza). Yeniden denemede sıra numarası aynı kalır: cevabı yolda kaybolan gönderi iki kez yazılmaz.
//
// NVS: slgh adres, slgu ad, slgp parola, slgm gönderme, slgr röle kaynağı. Web yedeğine girmez.
// =====================================================================================================

static const char SLG_HOST[] = "hamdeck.serkantan.com.tr";
enum { SLG_OFF = 0, SLG_ERR, SLG_ALL, SLG_MODES };
enum { SLR_HOST = 0, SLR_USER, SLR_PASS, SLR_MODE, SLR_RPT, SLR_ROWS };
const size_t   SLG_BODY = 24576;                          // bir gönderi (sitenin sınırı 48 kB)
const uint32_t SLG_EVERY_MS = 300000, SLG_ERR_MS = 30000, SLG_MORE_MS = 5000, SLG_RETRY_MS = 60000, SLG_RETRY_MAX_MS = 1800000;

struct SlgState {                                         // PSRAM
  char     host[64], user[24], pass[40];
  uint8_t  mode, rptSite;
  volatile bool job, busy, ready;
  bool     test, retry, stopped;                          // retry: son gönderinin cevabı alınamadı; stopped: hesap yanlış, ayar değişene dek bekle
  char     boot[9];
  uint32_t seq, testSeq, end, lost;                       // gönderi ve deneme numarası; halkada bittiği yer; gövdede bildirilen kayıp satır
  uint32_t nextMs, waitMs;
  int      code, lines, runLines;                         // code: son sonuç (0: henüz yok)
  uint32_t okUnix;                                        // son başarılı gönderi
  char     drawn[64];
};
static SlgState* slg = nullptr;

static void memInit_83_site_gunluk() {
  slg = (SlgState*)memTab(sizeof(SlgState));
  snprintf(slg->host, sizeof(slg->host), "%s", SLG_HOST);
  snprintf(slg->boot, sizeof(slg->boot), "%08lx", (unsigned long)esp_random());
}

// Sitedeki bir dosyanın adresi: "api.php" -> https://ADRES/hdapi/api.php
static void siteUrl(char* out, size_t cap, const char* file) {
  snprintf(out, cap, "https://%s/hdapi/%s", slg->host, file);
}

static bool slgRptSite() {
  return slg->rptSite != 0;
}

// setup: ayarlar okunduktan sonra
static void slgLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  char t[64] = "";
  prefs.getString("slgh", t, sizeof(t));
  if (t[0]) snprintf(slg->host, sizeof(slg->host), "%s", t);
  prefs.getString("slgu", slg->user, sizeof(slg->user));
  prefs.getString("slgp", slg->pass, sizeof(slg->pass));
  slg->mode    = prefs.getUChar("slgm", SLG_OFF) % SLG_MODES;
  slg->rptSite = prefs.getUChar("slgr", 0) != 0;
  prefs.end();
  if (slg->mode == SLG_OFF) konsol.kapat();               // (açılış satırları bu ana dek kopyalanmıştı)
}

static void slgSave() {
  lcd.fillScreen(TFT_BLACK);                              // (ayar flaşa yazılırken ekran titrer)
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putString("slgh", slg->host);
  prefs.putString("slgu", slg->user);
  prefs.putString("slgp", slg->pass);
  prefs.putUChar("slgm", slg->mode);
  prefs.putUChar("slgr", slg->rptSite);
  prefs.end();
}

static bool slgAccount() {
  return slg->user[0] != 0 && slg->pass[0] != 0;
}

// ---------- imza ----------
static void slgHex(const uint8_t* d, char* out) {
  for (int i = 0; i < 32; i++) snprintf(out + 2 * i, 3, "%02x", d[i]);
}

static void slgHmac(const uint8_t* key32, const char* msg, uint8_t* out32) {
  uint8_t pad[64], in[32];
  lk::Sha256 s;
  for (int i = 0; i < 64; i++) pad[i] = (i < 32 ? key32[i] : 0) ^ 0x36;
  s.begin();
  s.update(pad, 64);
  s.update((const uint8_t*)msg, strlen(msg));
  s.finish(in);
  for (int i = 0; i < 64; i++) pad[i] ^= 0x36 ^ 0x5c;
  s.begin();
  s.update(pad, 64);
  s.update(in, 32);
  s.finish(out32);
}

static void slgKey(const char* user, const char* pass, uint8_t* key32) {
  char t[96];
  lk::Sha256 s;
  snprintf(t, sizeof(t), "hamdeck-gunluk:%s:%s", user, pass);
  s.begin();
  s.update((const uint8_t*)t, strlen(t));
  s.finish(key32);
}

// hex imza (65 bayt)
static void slgSign(const char* user, const char* pass, const char* when, const char* no, const uint8_t* body, size_t len, char* out) {
  uint8_t key[32], d[32];
  char t[160];
  lk::Sha256 s;
  slgKey(user, pass, key);
  s.begin();
  s.update(body, len);
  s.finish(d);
  int k = snprintf(t, sizeof(t), "%s\n%s\n%s\n", user, when, no);
  slgHex(d, t + k);
  slgHmac(key, t, d);
  slgHex(d, out);
}

// ---------- gönderme (fetchTask) ----------
static bool slgWanted() {
  return slg->job;
}

// İmzalı POST. ans verilirse 200'de yanıt oraya yazılır (gövdeyle aynı tampon olabilir: önce gövde gider)
static int slgSend(const char* file, const char* no, const uint8_t* body, size_t len, Stream* ans) {
  char url[128], when[12], sign[65];
  siteUrl(url, sizeof(url), file);
  snprintf(when, sizeof(when), "%lu", (unsigned long)time(nullptr));
  slgSign(slg->user, slg->pass, when, no, body, len, sign);
  WiFiClientSecure client;
  client.setInsecure();
  client.setHandshakeTimeout(8);
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(USER_AGENT);
  http.addHeader("Content-Type", "text/plain; charset=utf-8");
  http.addHeader("X-HD-Cihaz", slg->user);
  http.addHeader("X-HD-Zaman", when);
  http.addHeader("X-HD-Sira", no);
  http.addHeader("X-HD-Imza", sign);
  int code = http.POST((uint8_t*)body, len);
  if (code == HTTP_CODE_OK && ans != nullptr && http.writeToStream(ans) < 0) code = -21;
  http.end();
  return code;
}

static int slgPost(const uint8_t* body, size_t len) {
  char no[24];
  snprintf(no, sizeof(no), slg->test ? "%s-t%lu" : "%s-%lu", slg->boot, (unsigned long)(slg->test ? slg->testSeq : slg->seq));
  return slgSend("gunluk.php", no, body, len, nullptr);
}

static void slgRun() {
  slg->job = false;
  int code = -1, n = 0;
  uint8_t* b = (uint8_t*)ps_malloc(SLG_BODY);
  if (b != nullptr && WiFi.status() == WL_CONNECTED) {
    const bool all = slg->mode == SLG_ALL;
    size_t len = 0;
    if (!slg->retry) slg->end = 0;
    const int room = 160;                                  // ilk satırın yeri: kayıp sayısı gövdeyle birlikte belli olur
    if (!slg->test) n = konsol.govde((char*)b + room, SLG_BODY - room, len, all, millis(), slg->end, slg->lost);
    if (n < 0) code = -1;
    else if (n == 0 && !slg->test && !slg->retry && slg->lost == 0) code = 0;       // (ERRORS: gönderilecek hata yok)
    else {
      char head[160];                                     // sağlık alanları (5.75): boş iç bellek ve en düşüğü (kB), sinyal (dBm), çalışma süresi (s; millis 49 günde başa döner)
      const int h = snprintf(head, sizeof(head), "#v1 fw=" FW_VERSION " acilis=%s kayip=%lu bos=%u en=%u rssi=%d sure=%lu\n", slg->boot, slg->test ? 0UL : (unsigned long)slg->lost,
                             (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024), (int)WiFi.RSSI(), (unsigned long)(millis() / 1000));
      memcpy(b + room - h, head, h);
      code = slgPost(b + room - h, len + h);
    }
  }
  free(b);
  slg->runLines = max(0, n);
  slg->code = code;
  slg->ready = true;
}

// ---------- ana döngü ----------
static void slgStatus(char* out, size_t n, bool& bad) {
  bad = false;
  if (!slgAccount()) { bad = slg->mode != SLG_OFF; snprintf(out, n, tr("USER / PASSWORD: from the site")); return; }
  if (slg->busy) { snprintf(out, n, tr("connecting to the site...")); return; }
  const int c = slg->code;
  if (c == 0 && slg->okUnix == 0) { snprintf(out, n, slg->mode == SLG_OFF ? tr("tap TEST to try the account") : tr("waiting for the first upload")); return; }
  if (c == 200 || c == 0) {
    struct tm t;
    const time_t u = (time_t)slg->okUnix;
    localtime_r(&u, &t);
    if (slg->lines > 0) snprintf(out, n, tr("%02d:%02d  sent, %d lines"), t.tm_hour, t.tm_min, slg->lines);
    else                snprintf(out, n, tr("%02d:%02d  account OK"), t.tm_hour, t.tm_min);
    return;
  }
  bad = true;
  if (c == 401)      snprintf(out, n, tr("wrong user or password"));
  else if (c == 403) snprintf(out, n, tr("device is off on the site"));
  else if (c == 404) snprintf(out, n, tr("no log service at this address"));
  else if (c == 409) snprintf(out, n, tr("the clock is wrong"));
  else if (c == -7)  snprintf(out, n, tr("no Wi-Fi or clock not set"));
  else               snprintf(out, n, tr("no answer from the site (%d)"), c);
}

static bool slgStart(bool test) {
  if (slg->busy || fetchTaskHandle == nullptr) return false;
  if (WiFi.status() != WL_CONNECTED || (uint32_t)time(nullptr) < 1700000000UL) { if (test) slg->code = -7; return false; }
  if (test) slg->testSeq++;
  else if (!slg->retry) slg->seq++;                       // (yeniden denemede numara aynı kalır)
  slg->test = test;
  slg->busy = true;
  slg->job = true;
  xTaskNotifyGive(fetchTaskHandle);
  return true;
}

static void drawSiteStatus() {
  char t[64];
  bool bad;
  slgStatus(t, sizeof(t), bad);
  snprintf(slg->drawn, sizeof(slg->drawn), "%s", t);
  lcd.fillRect(10, 306, 460, 20, TFT_BLACK);         // (çerçeve silinmesin)
  uiCenterText(t, 308, bad ? (uint16_t)TFT_YELLOW : greenBright);
}

static void slgService(uint32_t now) {
  if (slg->ready) {
    slg->ready = false;
    const int c = slg->code;
    const bool ok = c == 200 || c == 0;
    if (!slg->test) {
      if (ok || c == 400 || c == 413) konsol.birak(slg->end, slg->lost, slg->mode == SLG_ALL);     // (sitenin kabul etmediği gövde sonsuza dek denenmesin)
      slg->retry = !ok && c != 400 && c != 413 && c != 401 && c != 403;
      if (ok) slg->waitMs = 0;
      else slg->waitMs = slg->waitMs == 0 ? SLG_RETRY_MS : min(slg->waitMs * 2, SLG_RETRY_MAX_MS);
      int32_t e;
      slg->nextMs = now + (!ok ? slg->waitMs : c == 200 && konsol.bekleyen(now, e) > SLG_BODY / 2 ? SLG_MORE_MS : wifiMetered ? 3 * SLG_EVERY_MS : SLG_EVERY_MS);
      if (!ok) Serial.printf("Site gunlugu: gonderilemedi (%d), %lu s sonra\n", c, (unsigned long)(slg->waitMs / 1000));
    }
    if (c == 200) { slg->okUnix = (uint32_t)time(nullptr); slg->lines = slg->runLines; }
    slg->stopped = c == 401 || c == 403;
    slg->busy = false;
    if (screen == SCR_SITE) drawSiteStatus();
    return;
  }
  if (slg->mode == SLG_OFF || slg->busy || slg->stopped || !slgAccount() || memLow || rdTxOn || sstvTxOn || sstvTxCountMs != 0) return;
  static uint32_t lookMs = 0;
  if (now - lookMs < 1000) return;
  lookMs = now;
  if (WiFi.status() != WL_CONNECTED || (uint32_t)time(nullptr) < 1700000000UL) return;
  int32_t errAge;
  const uint32_t wait = konsol.bekleyen(now, errAge);
  if (wait == 0 && !slg->retry) return;
  const bool due = (int32_t)(now - slg->nextMs) >= 0;
  const bool early = slg->waitMs == 0 && (errAge >= (int32_t)SLG_ERR_MS || wait > KONSOL_BOY / 2);      // (hata aralığında öne alınmaz)
  if ((due || early) && slgStart(false) && screen == SCR_SITE) drawSiteStatus();
}

// ---------- sayfa ----------
static void drawSiteRow(int row) {
  static const char* const NAME[SLR_ROWS] = {"ADDRESS", "USER", "PASSWORD", "SEND LOGS", "REPEATER LIST"};
  static const char* const MODE[SLG_MODES] = {"OFF", "ERRORS", "ALL"};
  char v[40];
  if (row == SLR_HOST)      snprintf(v, sizeof(v), strlen(slg->host) > 24 ? "%.22s.." : "%s", slg->host);
  else if (row == SLR_USER) snprintf(v, sizeof(v), "%s", slg->user[0] ? slg->user : tr("not set >"));
  else if (row == SLR_PASS) snprintf(v, sizeof(v), "%s", slg->pass[0] ? tr("(set) >") : tr("not set >"));
  else if (row == SLR_MODE) snprintf(v, sizeof(v), "%s", tr(MODE[slg->mode]));
  else                      snprintf(v, sizeof(v), "%s", slg->rptSite ? tr("SITE") : "GITHUB");
  drawValueRow(row, tr(NAME[row]), v);
}

static void drawSite() {
  uiTitle(tr("SITE"));
  for (int i = 0; i < SLR_ROWS; i++) drawSiteRow(i);
  drawSiteStatus();
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("SEND LOGS: the serial console lines go to the site, errors within a minute"), 240, 340);
  lcd.drawString(tr("not sent: Wi-Fi names, positions, message texts, passwords"), 240, 354);
  lcd.drawString(tr("ADDRESS is also used by SITE DATA, WEB RADIO and the repeater list"), 240, 368);
  uiButton(SP3_BACK_X, SET_BACK_Y, SP3_W, SET_BACK_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, SET_BACK_Y, SP3_W, SET_BACK_H, tr("MORE"), false);
  uiButton(SP3_ALARM_X, SET_BACK_Y, SP3_W, SET_BACK_H, tr("TEST"), false);
}

// hesap ya da adres değişti: baştan dene
static void slgChanged() {
  slg->stopped = false;
  slg->retry = false;
  slg->code = 0;
  slg->okUnix = 0;
  slg->lines = 0;
  slg->waitMs = 0;
  slg->nextMs = millis() + SLG_MORE_MS;
  slgSave();
}

static void siteTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SET_BACK_Y, SP3_W, SET_BACK_H)) { showScreen(SCR_ACCOUNTS); return; }
  if (inRect(x, y, SP3_DOP_X, SET_BACK_Y, SP3_W, SET_BACK_H)) { showScreen(SCR_SITE_MORE); return; }     // 87_site_yedek.ino
  if (slg->busy || syBusy()) return;                                  // (görev ayarları okuyor)
  if (inRect(x, y, SP3_ALARM_X, SET_BACK_Y, SP3_W, SET_BACK_H)) {
    if (slgAccount()) slgStart(true);
    drawSiteStatus();
    return;
  }
  for (int row = 0; row < SLR_ROWS; row++) {
    if (!inRect(x, y, SET_X, SET_Y0 + row * SET_DY, SET_W, SET_H)) continue;
    if (row == SLR_HOST)      openKeyboard(KB_SITE_HOST, "SITE ADDRESS", "empty = the project's own site", slg->host, 63, 0);
    else if (row == SLR_USER) openKeyboard(KB_SITE_USER, "USER", "from the site's DEVICES page", slg->user, 20, 0);
    else if (row == SLR_PASS) openKeyboard(KB_SITE_PASS, "PASSWORD", "from the site's DEVICES page", "", 38, 0);
    else if (row == SLR_MODE) {
      slg->mode = (uint8_t)((slg->mode + 1) % SLG_MODES);
      if (slg->mode == SLG_OFF) konsol.kapat(); else konsol.ac(false);
      slgChanged();
      showScreen(SCR_SITE);
    } else {
      slg->rptSite = slg->rptSite ? 0 : 1;
      slgSave();
      rptSourceChanged();
      showScreen(SCR_SITE);
    }
    return;
  }
}

// "https://Ornek.com/" -> "ornek.com"; klasör ve port kalabilir. false: adres değil
static bool slgCleanHost(const char* in, char* out, size_t cap) {
  char t[96];
  copyTrimmed(t, sizeof(t), in);
  const char* s = t;
  if (!strncasecmp(s, "https://", 8)) s += 8;
  else if (strstr(s, "://") != nullptr) return false;     // (http ile günlük gönderilmez)
  size_t n = 0;
  for (; *s && n + 1 < cap; s++) {
    const char c = (char)tolower((unsigned char)*s);
    if (!isalnum((unsigned char)c) && strchr(".-_/:", c) == nullptr) return false;
    out[n++] = c;
  }
  while (n > 0 && out[n - 1] == '/') n--;
  out[n] = 0;
  if (n >= 6 && !strcmp(out + n - 6, "/hdapi")) out[n - 6] = 0;
  if (!out[0]) { snprintf(out, cap, "%s", SLG_HOST); return true; }
  const char* dot = strchr(out, '.');
  return isalnum((unsigned char)out[0]) && dot != nullptr && dot[1] != 0;
}

static void siteKeyboardDone(bool ok) {
  if (ok) {
    if (kbPurpose == KB_SITE_HOST) {
      char h[64];
      if (!slgCleanHost(kbText, h, sizeof(h))) { kbShowError("INVALID ADDRESS"); return; }
      snprintf(slg->host, sizeof(slg->host), "%s", h);
    } else if (kbPurpose == KB_SITE_USER) {
      char u[24];
      copyTrimmed(u, sizeof(u), kbText);
      for (const char* c = u; *c; c++) if (!isalnum((unsigned char)*c) && *c != '-' && *c != '_') { kbShowError("LETTERS, DIGITS, - AND _ ONLY"); return; }
      snprintf(slg->user, sizeof(slg->user), "%s", u);
    } else {
      copyTrimmed(slg->pass, sizeof(slg->pass), kbText);
    }
    slgChanged();
  }
  showScreen(SCR_SITE);
}

// ACCOUNTS satırı. Dönen: 0 eksik (sarı), 1 ayarlı ya da kapalı, 2 çalışıyor
static int slgRowState(char* out, size_t n) {
  if (!slgAccount()) { snprintf(out, n, slg->mode == SLG_OFF ? tr("OFF >") : tr("not set >")); return slg->mode == SLG_OFF ? 1 : 0; }
  if (slg->mode == SLG_OFF) { snprintf(out, n, "%s >", slg->user); return 1; }
  if (slg->code != 0 && slg->code != 200) { snprintf(out, n, tr("%.14s  not sent >"), slg->user); return slg->stopped ? 0 : 1; }
  snprintf(out, n, tr("%.14s  logs on >"), slg->user);
  return slg->okUnix != 0 ? 2 : 1;
}

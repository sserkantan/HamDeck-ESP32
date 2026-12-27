// SPDX-License-Identifier: GPL-3.0-or-later
// =====================================================================================================
// 87_site_yedek.ino - sitedeki cihaz hesabıyla yapılan işler (SETTINGS > ACCOUNTS > SITE > MORE; SCR_SITE_MORE; 5.75)
//
//   NEW VERSION NOTICE   : OFF (varsayılan) / ON. Açıkken günde bir sorulur; daha yeni sürüm varsa HOME'un alt satırında yazar. Kurulum elle.
//   SEND SETTINGS BACKUP : web panelindeki DOWNLOAD BACKUP ile aynı metin (webConfigJson; parola içermez) siteye gider
//   RESTORE SETTINGS     : sitedeki son yedek; web panelindeki RESTORE ile aynı denetimden geçer (webApply)
//   SEND / GET RADIO FAVORITES : WEB RADIO favorileri; sitede sıralanıp eklenebilir
//
// Hepsi düğmeyle cihazdan başlar, site kendiliğinden bir şey değiştiremez. İstek 83'teki gibi imzalıdır. Sertifika doğrulanmadığı için
// YANIT DA İMZALIDIR: ilk satır HMAC(anahtar, "yanit" \n sıra \n hex(SHA256(içerik))). İmza tutmazsa içerik kullanılmaz. Karşılığı site/hdapi/cihaz.php.
// =====================================================================================================

enum { SY_VERSION = 0, SY_CFG_PUT, SY_CFG_GET, SY_FAV_PUT, SY_FAV_GET, SY_ROWS };
const size_t   SY_BUF = 25600;                            // WEB_BUF + ilk satır
const uint32_t SY_DAY_MS = 86400000, SY_AGAIN_MS = 21600000, SY_FIRST_MS = 90000, SY_SURE_MS = 5000;

struct SyState {                                          // PSRAM
  char*    buf;                                           // yalnızca iş sürerken
  size_t   len;
  volatile bool job, ready;
  bool     notice, manual;                                // manual: kullanıcı başlattı, sonucu sayfada yazar
  uint8_t  op;
  int      code;
  uint32_t seq, nextMs, sureMs;                           // sureMs: ilk dokunuşun anı (RESTORE ve GET iki dokunuş ister)
  int      sureRow;
  char     newer[12];                                     // sitedeki sürüm bundan yeniyse; yoksa boş
  char     note[72];
  bool     bad;
};
static SyState* sy = nullptr;

static void memInit_87_site_yedek() {
  sy = (SyState*)memTab(sizeof(SyState));
  sy->nextMs = SY_FIRST_MS;
}

static void syLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  sy->notice = prefs.getUChar("slgn", 0) != 0;
  prefs.end();
}

static bool syWanted() {
  return sy->job;
}

static bool syBusy() {
  return sy->buf != nullptr;
}

static void sySay(const char* text, bool bad) {
  snprintf(sy->note, sizeof(sy->note), "%s", text);
  sy->bad = bad;
}

// ---------- istek (fetchTask) ----------
// buf: gönderilecek gövde; doğru imzalı yanıtta içerikle değişir. Dönen: HTTP kodu, imza tutmazsa -20
static int syPost() {
  char no[24], line[96], sign[65];
  snprintf(no, sizeof(no), "%s-c%lu", slg->boot, (unsigned long)sy->seq);
  MemStream ms;
  ms.data = (uint8_t*)sy->buf;
  ms.cap  = SY_BUF - 1;
  const int code = slgSend("cihaz.php", no, (const uint8_t*)sy->buf, sy->len, &ms);
  if (code != HTTP_CODE_OK) return code;
  sy->buf[ms.len] = 0;
  if (ms.overflow || ms.len < 65 || sy->buf[64] != '\n') return -20;
  const size_t n = ms.len - 65;
  uint8_t d[32], key[32];
  char hex[65];
  lk::Sha256 s;
  s.begin();
  s.update((const uint8_t*)sy->buf + 65, n);
  s.finish(d);
  slgHex(d, hex);
  slgKey(slg->user, slg->pass, key);
  snprintf(line, sizeof(line), "yanit\n%s\n%s", no, hex);
  slgHmac(key, line, d);
  slgHex(d, sign);
  if (memcmp(sign, sy->buf, 64) != 0) return -20;
  memmove(sy->buf, sy->buf + 65, n + 1);
  sy->len = n;
  return code;
}

static void syRun() {
  sy->job = false;
  sy->code = WiFi.status() == WL_CONNECTED ? syPost() : -7;
  sy->ready = true;
}

// ---------- ana döngü ----------
static void syEnd() {
  free(sy->buf);
  sy->buf = nullptr;
}

// WEB RADIO favorileri, satır başına: ad, adres, ülke, tür, kbit/s, kimlik (sekmeyle)
static size_t syFavText(char* out, size_t cap) {
  size_t k = 0;
  out[0] = 0;
  for (int i = 0; i < wrFile->n; i++) {
    const WrSt& s = wrFav()[i];
    const int n = snprintf(out + k, cap - k, "%s\t%s\t%s\t%s\t%u\t%s\n", s.name, s.url, s.cc, s.tags, (unsigned)s.kbps, s.uuid);
    if (n < 0 || k + n >= cap) { out[k] = 0; break; }
    k += n;
  }
  return k;
}

// Sitedeki liste: önce hepsi denetlenir, sonra favorilerin yerine geçer. Dönen: istasyon sayısı, -1: biçim bozuk
static int syFavApply(char* text) {
  WrSt* t = (WrSt*)ps_malloc(sizeof(WrSt) * WR_FAV);
  if (t == nullptr) return -1;
  memset((void*)t, 0, sizeof(WrSt) * WR_FAV);
  int n = 0;
  bool ok = true;
  for (char* line = text; ok && *line;) {
    char* end = strchr(line, '\n');
    if (end != nullptr) *end = 0;
    char* f[6];
    int k = 0;
    for (char* p = line; k < 6; k++) {
      f[k] = p;
      char* tab = strchr(p, '\t');
      if (tab == nullptr) { k++; break; }
      *tab = 0;
      p = tab + 1;
    }
    ok = k == 6 && n < WR_FAV && !strncasecmp(f[1], "http", 4) && strlen(f[1]) < sizeof(t[0].url) && strlen(f[5]) == 36 && strspn(f[5], "0123456789abcdefABCDEF-") == 36;
    if (ok) {
      WrSt& s = t[n];
      wrText(s.name, sizeof(s.name), f[0]);
      snprintf(s.url, sizeof(s.url), "%s", f[1]);
      snprintf(s.cc, sizeof(s.cc), "%.2s", f[2]);
      wrText(s.tags, sizeof(s.tags), f[3]);
      s.kbps = (uint16_t)constrain(atoi(f[4]), 0, 999);
      strcpy(s.uuid, f[5]);
      ok = s.name[0] != 0;
      n++;
    }
    if (end == nullptr) break;
    line = end + 1;
  }
  if (ok) {
    memcpy(wrFav(), t, sizeof(WrSt) * WR_FAV);
    wrFile->n = n;
    wrDirty = true;                                       // (flaşa showScreen yazar)
    if (wrSrc == 0) wrIdx = wrFavAt(wrCur->url);
  }
  free(t);
  return ok ? n : -1;
}

static bool syNewer(const char* v) {
  int a[3], b[3];
  if (sscanf(v, "%d.%d.%d", &a[0], &a[1], &a[2]) != 3 || sscanf(FW_VERSION, "%d.%d.%d", &b[0], &b[1], &b[2]) != 3) return false;
  for (int i = 0; i < 3; i++) if (a[i] != b[i]) return a[i] > b[i];
  return false;
}

// İşi hazırlar ve görevi uyandırır. false: şu an olmaz (neden note'ta)
static bool syStart(int op, bool manual) {
  static const char* const IS[SY_ROWS] = {"surum", "ayar_yaz", "ayar_al", "favori_yaz", "favori_al"};
  if (sy->buf != nullptr || fetchTaskHandle == nullptr) return false;
  if (!slgAccount()) { sySay(tr("USER / PASSWORD: from the site"), true); return false; }
  if (WiFi.status() != WL_CONNECTED || (uint32_t)time(nullptr) < 1700000000UL) { sySay(tr("no Wi-Fi or clock not set"), true); return false; }
  if (op == SY_FAV_PUT || op == SY_FAV_GET) {
    wrLoad();
    if (!wrLoaded) { sySay(tr("STORAGE NOT READY"), true); return false; }
  }
  sy->buf = (char*)ps_malloc(SY_BUF);
  if (sy->buf == nullptr) { sySay(tr("NOT ENOUGH MEMORY"), true); return false; }
  size_t n = snprintf(sy->buf, SY_BUF, "#c1 is=%s fw=" FW_VERSION "\n", IS[op]);
  if (op == SY_CFG_PUT) {
    char* const page = webBuf;                            // (panel açıksa onun tamponu; kapalıysa yalnızca bu iş için)
    if (webBuf == nullptr) webBuf = (char*)ps_malloc(WEB_BUF);
    const size_t len = webBuf != nullptr ? webConfigJson(true) : WEB_BUF;
    size_t k = n;
    bool text = false;                                    // girintiler atılır: geri yüklemenin sınırı WEB_BODY_MAX
    for (size_t i = 0; len < WEB_BUF - 1 && i < len; i++) {
      const char c = webBuf[i];
      if (c == '"' && (i == 0 || webBuf[i - 1] != '\\')) text = !text;
      if (!text && (c == '\n' || c == '\r' || c == ' ')) continue;
      sy->buf[k++] = c;
    }
    if (page == nullptr) { free(webBuf); webBuf = nullptr; }
    if (k == n || k - n > WEB_BODY_MAX - 400) { syEnd(); sySay(tr("NOT ENOUGH MEMORY"), true); return false; }
    n = k;
  } else if (op == SY_FAV_PUT) n += syFavText(sy->buf + n, SY_BUF - n);
  sy->len = n;
  sy->op = (uint8_t)op;
  sy->manual = manual;
  sy->seq++;
  sy->job = true;
  if (manual) sySay(tr("connecting to the site..."), false);
  xTaskNotifyGive(fetchTaskHandle);
  return true;
}

static void syDone() {
  char t[96];
  const int c = sy->code;
  if (c == 200 && sy->op == SY_VERSION) {
    char v[12] = "";
    sscanf(sy->buf, "surum=%11[0-9.]", v);
    snprintf(sy->newer, sizeof(sy->newer), "%s", syNewer(v) ? v : "");
    if (sy->newer[0]) snprintf(t, sizeof(t), tr("version %s is available"), sy->newer);
    else              snprintf(t, sizeof(t), "%s", tr("this is the newest version"));
    sySay(t, false);
    if (sy->newer[0]) Serial.printf("Site: yeni surum %s\n", sy->newer);
  } else if (c == 200 && sy->op == SY_CFG_GET) {
    char err[96] = "";
    if (webApply(sy->buf, sy->len, err, sizeof(err))) { sySay(tr("settings restored"), false); Serial.println("Site: ayar yedegi geri yuklendi"); }
    else { snprintf(t, sizeof(t), tr("not restored: %.44s"), err); sySay(t, true); }
  } else if (c == 200 && sy->op == SY_FAV_GET) {
    const int n = syFavApply(sy->buf);
    if (n < 0) sySay(tr("the list is damaged, nothing changed"), true);
    else { snprintf(t, sizeof(t), tr("%d favorites received"), n); sySay(t, false); }
  } else if (c == 200) sySay(sy->op == SY_CFG_PUT ? tr("backup is on the site") : tr("favorites are on the site"), false);
  else if (c == 401) sySay(tr("wrong user or password"), true);
  else if (c == 403) sySay(tr("device is off on the site"), true);
  else if (c == 404) sySay(sy->op == SY_CFG_GET || sy->op == SY_FAV_GET ? tr("nothing stored on the site yet") : tr("the site does not have this service"), true);
  else if (c == 409) sySay(tr("the clock is wrong"), true);
  else if (c == -20) sySay(tr("the answer is not signed by the site"), true);
  else { snprintf(t, sizeof(t), tr("no answer from the site (%d)"), c); sySay(t, true); }
  if (c != 200) Serial.printf("Site istegi %d: HTTP %d\n", (int)sy->op, c);
  if (sy->op == SY_VERSION) sy->nextMs = millis() + (c == 200 ? SY_DAY_MS : SY_AGAIN_MS);
  syEnd();
}

static void syService(uint32_t now) {
  if (sy->ready) {
    sy->ready = false;
    syDone();
    if (screen == SCR_SITE_MORE) showScreen(SCR_SITE_MORE);
    return;
  }
  if (sy->sureMs != 0 && now - sy->sureMs > SY_SURE_MS) { sy->sureMs = 0; if (screen == SCR_SITE_MORE) drawSiteMoreRow(sy->sureRow); }
  if (!sy->notice || sy->buf != nullptr || slg->busy || (int32_t)(now - sy->nextMs) < 0 || memLow || rdTxOn || sstvTxOn || sstvTxCountMs != 0) return;
  sy->nextMs = now + SY_FIRST_MS;                         // (hesap, ağ ya da saat henüz yoksa birazdan yeniden bakılır)
  if (slgAccount()) syStart(SY_VERSION, false);
}

// HOME'un alt satırı
static bool syHomeLine(char* out, size_t n) {
  if (!sy->notice || !sy->newer[0]) return false;
  snprintf(out, n, tr("NEW VERSION %s - tap here"), sy->newer);
  return true;
}

// ---------- sayfa ----------
static void drawSiteMoreRow(int row) {
  static const char* const NAME[SY_ROWS] = {"NEW VERSION NOTICE", "SEND SETTINGS BACKUP", "RESTORE SETTINGS", "SEND RADIO FAVORITES", "GET RADIO FAVORITES"};
  const bool sure = sy->sureMs != 0 && sy->sureRow == row;
  drawValueRow(row, tr(NAME[row]), row == SY_VERSION ? (sy->notice ? tr("ON") : tr("OFF")) : sure ? tr("TAP AGAIN") : ">");
}

static void drawSiteMore() {
  uiTitle(tr("SITE: BACKUP"));
  for (int i = 0; i < SY_ROWS; i++) drawSiteMoreRow(i);
  uiCenterText(sy->note[0] ? sy->note : "FW " FW_VERSION, 308, sy->bad ? (uint16_t)TFT_YELLOW : greenBright);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("the backup has your position, callsign and Wi-Fi names, no passwords"), 240, 340);
  lcd.drawString(tr("RESTORE takes the last backup on the site; the settings here are replaced"), 240, 354);
  lcd.drawString(tr("GET replaces the favorites here with the list on the site"), 240, 368);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void siteMoreTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_SITE); return; }
  if (sy->buf != nullptr) return;
  for (int row = 0; row < SY_ROWS; row++) {
    if (!inRect(x, y, SET_X, SET_Y0 + row * SET_DY, SET_W, SET_H)) continue;
    if (row == SY_VERSION) {
      sy->notice = !sy->notice;
      sy->newer[0] = sy->note[0] = 0;
      sy->bad = false;
      lcd.fillScreen(TFT_BLACK);                          // (ayar flaşa yazılırken ekran titrer)
      Preferences prefs;
      prefs.begin("airradar", false);
      prefs.putUChar("slgn", sy->notice);
      prefs.end();
      if (sy->notice) syStart(SY_VERSION, true);
    } else if ((row == SY_CFG_GET || row == SY_FAV_GET) && (sy->sureMs == 0 || sy->sureRow != row)) {
      const int old = sy->sureMs != 0 ? sy->sureRow : row;
      sy->sureMs = max((uint32_t)1, (uint32_t)millis());
      sy->sureRow = row;
      drawSiteMoreRow(old);
      drawSiteMoreRow(row);
      return;
    } else {
      sy->sureMs = 0;
      syStart(row, true);
    }
    showScreen(SCR_SITE_MORE);
    return;
  }
}

// 64_sstv_etkinlik.ino - SSTV etkinlikleri (TOOLS > SSTV > EVENTS)                              sürüm 5.80
//
// Uydulardan ve ISS'ten duyurulan SSTV yayınları: ad, frekans, mod, tarih. Liste önce projenin sitesinden alınır
// (hdapi/sstv_etkinlik.csv; adres: ACCOUNTS > SITE): site onu 6 saatte bir BackToSSTV'nin açık API'sinden (CC BY 4.0,
// ad sayfada yazmalı) ve depodaki elle derlenen Code/sstv_etkinlik.csv'den birleştirir (site/hdapi/sstv.php). Site
// yanıt vermezse depodaki dosya okunur. Cihaz duyuru sitelerine ve API'ye GİTMEZ. Dosya yalnızca bu sayfa açıkken ve eldeki liste SE_PAGE_S'den (12 saat)
// eskiyse indirilir; UPDATE en çok saatte bir, hatadan sonra 10 dakikada bir.
// Sütunlar: name,station,start,end,khz,mode,source,url,checked,note
//   start / end: "YYYY-AA-GG SS:DD" (UTC) ya da saat duyurulmadıysa "YYYY-AA-GG" (son gün dahil; iki uç aynı biçimde).
//   Saati bilinmeyen etkinlikte geri sayım ve "NOW" yazılmaz: yalnızca gün söylenir.
// Biten etkinlik listede görünmez. Liste kalıcı değildir (cihaz yeniden başlayınca yeniden indirilir).
// Arduino notu: 60_sstv ve 63_yarismalar'dan sonra birleştirilir; oradaki sabitleri ve işlevleri kullanır.

#define SE_URL "https://raw.githubusercontent.com/sserkantan/HamDeck-ESP32/main/Code/sstv_etkinlik.csv"
const int      SE_MAX = 24, SE_ROWS = 5;
const uint32_t SE_PAGE_S = 43200;
const int      SE_Y0 = 90, SE_DY = 58;

struct SeEvt { char name[36], station[10], mode[16], source[16]; uint32_t khz, st, en; bool timed; };   // en: bitiş (hariç)
static SeEvt*   seEvt = nullptr;                        // SE_MAX kayıt, PSRAM (seMem ayırır)
static SeEvt*   sePend = nullptr;
static int      seN = 0, sePendN = 0, sePage = 0;
static volatile bool seReady = false;                   // (seJob ana dosyadadır: arka plan görevi oradan okur)
static volatile int  sePendHttp = 0;
static bool     seBusy = false;
static int      seHttp = 0;
static uint32_t seFetchedUnix = 0, seTriedUnix = 0, seDrawMs = 0;
static uint8_t* seShown = nullptr;                      // ekrandaki sıra (bitenler atılmış); SE_MAX bayt, PSRAM
static int      seShownN = 0;

static bool seMem() {
  if (seEvt == nullptr)  seEvt = (SeEvt*)ctAlloc(sizeof(SeEvt) * SE_MAX);
  if (sePend == nullptr) sePend = (SeEvt*)ctAlloc(sizeof(SeEvt) * SE_MAX);
  if (seShown == nullptr) seShown = (uint8_t*)ctAlloc(SE_MAX);
  return seEvt && sePend && seShown;
}

// "2026-12-28 06:20" ya da "2026-12-28" -> unix (UTC); timed: saat yazılmış. 0: geçersiz
static uint32_t seWhen(const char* f, bool& timed) {
  const uint32_t day = swDate(f);
  timed = strlen(f) > 10;
  if (day == 0 || !timed) return day;
  const int m = f[10] == ' ' ? swHm(f + 11) : -1;
  return m < 0 ? 0 : day + (uint32_t)m * 60UL;
}

// Dosyayı sePend'e işler; dönen: okunan etkinlik sayısı (<0: beklenen dosya değil)
static int seParse(const char* text) {
  sePendN = 0;
  if (!seMem()) return -1;
  if (strncmp(text, "name,station,start,end,khz,mode,source", 38) != 0) return -1;
  const char* p = strchr(text, '\n');
  char f[96];
  while (p != nullptr && sePendN < SE_MAX) {
    while (*p == '\n' || *p == '\r') p++;
    if (!*p) break;
    SeEvt& e = sePend[sePendN];
    memset(&e, 0, sizeof(e));
    bool t1, t2;
    ntField(p, f, sizeof(f));
    rptFold(e.name, sizeof(e.name), f);
    ntField(p, f, sizeof(f));
    rptFold(e.station, sizeof(e.station), f);
    ntField(p, f, sizeof(f));
    e.st = seWhen(f, t1);
    ntField(p, f, sizeof(f));
    e.en = seWhen(f, t2);
    ntField(p, f, sizeof(f));
    e.khz = (uint32_t)strtoul(f, nullptr, 10);
    ntField(p, f, sizeof(f));
    rptFold(e.mode, sizeof(e.mode), f);
    ntField(p, f, sizeof(f));
    rptFold(e.source, sizeof(e.source), f);
    p = strchr(p, '\n');                                // (kalan sütunlar gösterilmez)
    if (!e.name[0] || e.st == 0 || e.en == 0 || t1 != t2 || e.khz < 1800 || e.khz > 1300000) continue;
    e.timed = t1;
    if (!e.timed) e.en += 86400UL;                      // (son gün dahil)
    if (e.en > e.st) sePendN++;
  }
  return sePendN;
}

// Arka plan görevinde (ortak tampon kilidi altında)
static void seRun() {
  int res = -1;
  const char* from = "-";
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
    size_t len = 0;
    char url[128];
    siteUrl(url, sizeof(url), "sstv_etkinlik.csv");
    for (int i = 0; i < 2 && res != 0; i++) {           // önce site, olmazsa depo
      const int code = i == 0 ? siteGet(url, len) : satDownload(SE_URL, len);
      if (code != HTTP_CODE_OK) { res = code != 0 ? code : -1; continue; }
      if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
      tileBuf[len] = 0;
      res = seParse((const char*)tileBuf) < 0 ? -2 : 0;
      if (res == 0) from = i == 0 ? "site" : "GitHub";
    }
  }
  sePendHttp = res;
  Serial.printf("SSTV etkinlikleri: %s, %d, %d etkinlik\n", from, res, res == 0 ? sePendN : 0);
  seReady = true;
}

static void seRequest() {
  if (seBusy || fetchTaskHandle == nullptr) return;
  seTriedUnix = (uint32_t)time(nullptr);
  seBusy = true;
  seJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// 1: sürüyor (saati bilinmiyorsa: o günlerin içindeyiz), 0: gelecek, -1: bitti
static int seState(int idx, uint32_t unix) {
  return unix >= seEvt[idx].en ? -1 : unix >= seEvt[idx].st ? 1 : 0;
}

// Ekran sırası: sürenler (erken biten önce), sonra gelecekler (erken başlayan önce); bitenler atılır
static void seBuild(uint32_t unix) {
  uint32_t key[SE_MAX];
  seShownN = 0;
  for (int i = 0; i < seN; i++) {
    const int s = seState(i, unix);
    if (s < 0) continue;
    const uint32_t k = s == 1 ? seEvt[i].en - unix : 0x40000000UL + (seEvt[i].st - unix);
    int at = seShownN++;
    while (at > 0 && key[at - 1] > k) {
      key[at] = key[at - 1];
      seShown[at] = seShown[at - 1];
      at--;
    }
    key[at] = k;
    seShown[at] = (uint8_t)i;
  }
}

static int sePages() {
  return seShownN <= SE_ROWS ? 1 : (seShownN + SE_ROWS - 1) / SE_ROWS;
}

// Satırın sağındaki durum yazısı
static void seStatus(int idx, uint32_t unix, char* out, size_t n) {
  const SeEvt& e = seEvt[idx];
  char a[24];
  const int s = seState(idx, unix);
  if (e.timed) {
    ctSpan(s == 1 ? e.en - unix : e.st - unix, a, sizeof(a));
    snprintf(out, n, s == 1 ? tr("NOW, %s left") : tr("in %s"), a);
  } else if (s == 1) snprintf(out, n, "%s", tr("THESE DAYS"));
  else {
    const unsigned days = (unsigned)((e.st - (unix - unix % 86400UL)) / 86400UL);
    if (days <= 1) snprintf(out, n, "%s", tr("tomorrow"));
    else           snprintf(out, n, tr("in %u days"), days);
  }
}

static void drawSstvEvtBody() {
  char buf[112], a[24], b[24];
  const uint32_t unix = (uint32_t)time(nullptr);
  seDrawMs = millis();
  if (!seMem()) return;                                 // (bellek yok: liste tutulamaz)
  seBuild(unix);
  if (sePage >= sePages()) sePage = 0;
  lcd.fillRect(15, 86, 450, 312, TFT_BLACK);
  for (int r = 0; r < SE_ROWS; r++) {
    const int k = sePage * SE_ROWS + r;
    if (k >= seShownN) break;
    const SeEvt& e = seEvt[seShown[k]];
    const bool on = seState(seShown[k], unix) == 1;
    const int y = SE_Y0 + r * SE_DY;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(on ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    lcd.drawString(e.name, 20, y);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%lu.%03lu MHz  %s  %s", (unsigned long)(e.khz / 1000UL), (unsigned long)(e.khz % 1000UL), e.mode, e.station);
    lcd.drawString(buf, 20, y + 20);
    ctStamp(e.st, a, sizeof(a));
    ctStamp(e.timed ? e.en : e.en - 86400UL, b, sizeof(b));
    if (e.timed) snprintf(buf, sizeof(buf), "%s - %s UTC", a, b);
    else {                                              // saat yok: "Thu 31 Dec 00:00" yazısının saati atılır
      a[strlen(a) - 6] = 0;
      b[strlen(b) - 6] = 0;
      snprintf(buf, sizeof(buf), tr("%s - %s, hours not known"), a, b);
    }
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(buf, 20, y + 35);
    lcd.setTextDatum(top_right);
    snprintf(buf, sizeof(buf), tr("source: %s"), e.source);
    lcd.drawString(buf, 460, y + 20);
    seStatus(seShown[k], unix, buf, sizeof(buf));
    lcd.setTextColor(on ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
    lcd.drawString(buf, 460, y + 35);
    lcd.drawFastHLine(20, y + 51, 440, greenDim);
  }
  if (seShownN == 0) {
    if (seBusy)                  uiCenterText(tr("downloading..."), 200, green);
    else if (seFetchedUnix != 0) uiCenterText(tr("no announced events"), 200, green);
    else if (seHttp != 0)        uiCenterText(tr("could not be downloaded"), 200, green);
    else                         uiCenterText(tr("no list yet"), 200, green);
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  uint16_t color = green;
  if (seBusy) snprintf(buf, sizeof(buf), "%s", tr("downloading..."));
  else if (seHttp != 0 && seTriedUnix != 0) {
    snprintf(buf, sizeof(buf), tr("download failed (%d)%s"), seHttp, seFetchedUnix ? tr("; showing the last list") : "");
    color = TFT_YELLOW;
  } else if (seShownN > 0) snprintf(buf, sizeof(buf), "%s", tr("heard only while the satellite is above you; plans can change"));
  else buf[0] = 0;
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 386);
}

static void drawSstvEvt() {
  uiTitle(tr("SSTV"));
  for (int i = 0; i < seN; i++) {                       // veri lisansının (CC BY 4.0) istediği kaynak yazısı
    if (strcmp(seEvt[i].source, "BackToSSTV") != 0) continue;
    lcd.setTextDatum(top_right);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("data: backtosstv.org, CC BY 4.0"), 460, 30);
    break;
  }
  drawSstvTabs(3);
  drawSstvEvtBody();
  char pg[24];
  snprintf(pg, sizeof(pg), tr("PAGE %d/%d"), sePage + 1, sePages());
  uiButton(CTB_BACK_X, MB_Y, CTB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(CTB_PAGE_X, MB_Y, CTB_PAGE_W, MB_H, pg, false);
  uiButton(CTB_UPD_X, MB_Y, CTB_UPD_W, MB_H, tr("UPDATE"), seBusy);
}

static void sstvEvtTap(int x, int y) {
  const int t = sstvTabAt(x, y);
  if (t >= 0) {
    if (t != 3) sstvGoTab(t);
    return;
  }
  if (inRect(x, y, CTB_BACK_X, MB_Y, CTB_BACK_W, MB_H)) {
    showScreen(SCR_HAM_TOOLS);
    return;
  }
  if (inRect(x, y, CTB_PAGE_X, MB_Y, CTB_PAGE_W, MB_H)) {
    sePage = (sePage + 1) % sePages();
    drawSstvEvt();
    return;
  }
  if (inRect(x, y, CTB_UPD_X, MB_Y, CTB_UPD_W, MB_H)) {  // elle: en çok saatte bir (hatadan sonra 10 dakikada bir)
    const uint32_t unix = (uint32_t)time(nullptr);
    if (seTriedUnix == 0 || unix < seTriedUnix || unix - seTriedUnix >= (seHttp != 0 ? CT_RETRY_S : CT_MANUAL_S)) {
      seRequest();
      drawSstvEvt();
    }
  }
}

// Ana döngüden
static void seService(uint32_t now) {
  if (seReady) {
    seReady = false;
    seBusy = false;
    seHttp = sePendHttp;
    if (seHttp == 0) {
      memcpy(seEvt, sePend, sizeof(SeEvt) * SE_MAX);
      seN = sePendN;
      seFetchedUnix = (uint32_t)time(nullptr);
    }
    if (screen == SCR_SSTV_EVT) drawSstvEvt();
  }
  if (screen != SCR_SSTV_EVT || !seMem()) return;
  static uint32_t lastKickMs = 0;                       // görev başka işteyken iş bekliyorsa iki saniyede bir hatırlat
  if (seJob && fetchTaskHandle != nullptr && now - lastKickMs >= 2000UL) {
    lastKickMs = now;
    xTaskNotifyGive(fetchTaskHandle);
  }
  if (now - seDrawMs >= 30000UL && !seBusy) drawSstvEvtBody();   // kalan süreler yenilensin
  const uint32_t unix = (uint32_t)time(nullptr);
  if (seBusy || unix < 1700000000UL || WiFi.status() != WL_CONNECTED) return;
  const bool old = seFetchedUnix == 0 || unix - seFetchedUnix >= SE_PAGE_S;
  if (old && (seTriedUnix == 0 || unix < seTriedUnix || unix - seTriedUnix >= (seHttp != 0 ? CT_RETRY_S : SE_PAGE_S))) {
    seRequest();
    if (seBusy) drawSstvEvt();
  }
}

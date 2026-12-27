// =====================================================================================================
// MODÜL: APRS RF bağlantıları (HAM RADIO > PROPAGATION > RF LINKS)                       sürüm 5.28
// APRS-IS akışımızdaki paketlerin yolundan, kimin kimi DOĞRUDAN (radyoyla, arada aktarıcı olmadan)
// duyduğu çıkarılır; son 60 dakikanın bağlantıları uzaklığa göre renklendirilip listelenir ve istenirse
// APRS haritasına çizilir. Olağan yerel ağ yeşil-sarı görünür; açılımda (tropo) çizgiler uzar, turuncu
// ve kırmızıya döner. Hiçbir ek servis kullanılmaz: veri zaten bağlı olduğumuz APRS-IS akışıdır.
//
// Yol nasıl okunur:  KAYNAK>HEDEF,AKT1*,AKT2*,WIDE2-1,qAR,GEÇİT:
//   * işaretli son aktarıcıya kadar olan her öğe kullanılmıştır. Zincir: KAYNAK -> AKT1 -> AKT2 -> GEÇİT.
//   Zincirde art arda gelen iki öğenin ikisi de konumu bilinen gerçek istasyonsa aralarındaki atlama bir
//   bağlantıdır. Öğe bir takma adsa (WIDE1 gibi: paketi kimin aktardığı yazmıyor) ya da konumunu henüz
//   duymadıysak o atlama atlanır. TCPIP (internetten giren), üçüncü taraf (}) paketleri ve qAR / qAO / qAo
//   dışındaki girişler sayılmaz. Balon, uçak, uydu ve 2500 m'den yüksek kaynaklar hariç.
// Sınırlar: yalnızca akışın kapsadığı alan (APRS haritasının çevresi) görülür; HF geçitleri çok uzun
// bağlantı olarak görünebilir (1500 km'den uzunu atılır); adını yola yazmayan aktarıcılar yanıltabilir.
//
// Fikir: vhf.dxview.org (NG0E). Oradan veri ya da kod alınmaz.
// Ana dosyayla bağlantısı: rfLinksLine (aprsHandleLine), rfLinksDrawMap (drawAprsScreen), drawRfLinks /
// rfLinksTap / rfLinksTick (SCR_RF_LINKS), rfLinksTileHint (PROPAGATION kutusu), rfLinksMap (ana dosyada).
// =====================================================================================================

struct RfLink {
  uint32_t unix;                                          // son duyulma
  float    aLat, aLon, bLat, bLon;                        // a: gönderen, b: onu duyan
  uint16_t km, n;
  char     a[10], b[10];
};
const int      RFL_MAX = 150;
const uint32_t RFL_WINDOW_S = 3600;
const int      RFL_ROWS = 17, RFL_Y0 = 94, RFL_DY = 17;
static RfLink* rfl = nullptr;                             // PSRAM'de, ilk bağlantıda ayrılır
static int     rflCount = 0;
static bool    rflDirty = false;
static uint32_t rflDrawMs = 0;
static int16_t* rflOrder = nullptr;                         // listede gösterilen sıra (uzaktan yakına)
static int     rflShown = 0, rflPage = 0;
static char    rflFilter[10] = "";                        // yalnızca bu istasyonun bağlantıları

// Uzaklığa göre renk: yerel yeşil, uzadıkça sarı, turuncu, kırmızı (tema süzgecinden geçer)
static uint16_t rfLinkColor(int km) {
  if (km < 50)  return uiRgb(0, 225, 0);
  if (km < 100) return uiRgb(110, 245, 0);
  if (km < 150) return uiRgb(170, 255, 0);
  if (km < 200) return uiRgb(225, 245, 0);
  if (km < 300) return uiRgb(255, 205, 0);
  if (km < 400) return uiRgb(255, 140, 0);
  return uiRgb(255, 55, 40);
}

static bool rfLinkLive(uint32_t heard, uint32_t unix) {
  return unix >= heard && unix - heard <= RFL_WINDOW_S;
}

// Yol öğesi bir takma ad mı (kimin aktardığı bilinmez)
static bool rfLinkAlias(const char* t) {
  static const char* const A[] = {"WIDE", "RELAY", "TRACE", "ECHO", "GATE", "NOGATE", "RFONLY", "TCPIP", "TCPXX", "TEMP", "SGATE"};
  for (size_t i = 0; i < sizeof(A) / sizeof(A[0]); i++) if (strncmp(t, A[i], strlen(A[i])) == 0) return true;
  return false;
}

// Konumu bilinen gerçek istasyon mu; öyleyse yeri
static bool rfLinkWhere(const char* name, float& lat, float& lon, bool asSource) {
  if (!name[0] || rfLinkAlias(name) || stations == nullptr) return false;
  const int i = aprsFindStation(name);
  if (i < 0 || stations[i].isObject) return false;
  if (asSource) {                                         // havadaki kaynaklar yayılım göstermez
    const char c = stations[i].symCode;
    if (c == 'O' || c == '^' || c == '\'' || c == 'X' || c == 'S') return false;
    if (stations[i].altM != NO_VALUE && stations[i].altM > 2500) return false;
  }
  lat = stations[i].lat; lon = stations[i].lon;
  return true;
}

static void rfLinkAdd(const char* a, float aLat, float aLon, const char* b, float bLat, float bLon) {
  if (!strcmp(a, b)) return;
  const float km = distanceKm(aLat, aLon, bLat, bLon);
  if (km < 1.0f || km > 1500.0f) return;                  // aynı yer; ya da HF geçidi / hatalı konum
  if (rfl == nullptr) {
    rfl = (RfLink*)ps_malloc(sizeof(RfLink) * RFL_MAX);
    if (rfl == nullptr) return;
    rflCount = 0;
  }
  const uint32_t unix = (uint32_t)time(nullptr);
  int at = -1, oldest = 0;
  for (int i = 0; i < rflCount; i++) {
    if (!strcmp(rfl[i].a, a) && !strcmp(rfl[i].b, b)) { at = i; break; }
    if (rfl[i].unix < rfl[oldest].unix) oldest = i;
  }
  const bool fresh = at < 0 || !rfLinkLive(rfl[at].unix, unix);
  if (at < 0) {
    at = rflCount < RFL_MAX ? rflCount++ : oldest;
    snprintf(rfl[at].a, sizeof(rfl[at].a), "%s", a);
    snprintf(rfl[at].b, sizeof(rfl[at].b), "%s", b);
    rfl[at].n = 0;
  }
  if (fresh) rfl[at].n = 0;
  rfl[at].unix = unix;
  rfl[at].aLat = aLat; rfl[at].aLon = aLon; rfl[at].bLat = bLat; rfl[at].bLon = bLon;
  rfl[at].km = (uint16_t)lroundf(km);
  if (rfl[at].n < 65535) rfl[at].n++;
  rflDirty = true;
  if (fresh) {
    if (km >= 200.0f) Serial.printf("RF baglantisi: %s > %s %u km\n", a, b, (unsigned)rfl[at].km);
    if (rfLinksMap && screen == SCR_APRS) aprsDirty = true;
  }
}

// aprsHandleLine'dan, her paket satırı için (istasyon tablosu güncellendikten sonra)
static void rfLinksLine(const char* line) {
  const char* gt = strchr(line, '>');
  const char* colon = strchr(line, ':');
  if (!gt || !colon || gt > colon || gt == line || gt - line > 9 || colon[1] == '}') return;
  char node[10][10];                                      // zincir: kaynak, kullanılmış yol öğeleri, geçit
  int  nodes = 0, lastUsed = 0;
  snprintf(node[0], sizeof(node[0]), "%.*s", (int)(gt - line), line);
  nodes = 1;
  const char* p = strchr(gt, ',');                        // (hedef atlanır)
  if (!p || p > colon) return;
  bool gotQ = false;
  while (p && p < colon) {
    p++;
    const char* e = p;
    while (e < colon && *e != ',') e++;
    const int len = (int)(e - p);
    if (len >= 3 && p[0] == 'q' && p[1] == 'A') {         // q yapısı: sonraki öğe geçit
      if (p[2] != 'R' && p[2] != 'O' && p[2] != 'o') return;
      if (e >= colon) return;
      const char* g = e + 1;
      const char* ge = g;
      while (ge < colon && *ge != ',') ge++;
      if (ge - g < 1 || ge - g > 9) return;
      nodes = lastUsed + 1;                               // kullanılmamış öğeler zincire girmez
      snprintf(node[nodes], sizeof(node[0]), "%.*s", (int)(ge - g), g);
      nodes++;
      gotQ = true;
      break;
    }
    if (len < 1 || len > 10 || nodes >= 9) return;
    if (strncmp(p, "TCPIP", 5) == 0 || strncmp(p, "TCPXX", 5) == 0) return;   // radyodan gelmemiş
    const bool star = p[len - 1] == '*';
    snprintf(node[nodes], sizeof(node[0]), "%.*s", star ? len - 1 : (len > 9 ? 9 : len), p);
    if (star) lastUsed = nodes;
    nodes++;
    p = e < colon ? e : nullptr;
  }
  if (!gotQ || nodes < 2) return;
  aprsNetPath(node, nodes, stations != nullptr && aprsFindStation(node[0]) >= 0);   // aktarıcı istatistikleri, kendi paketimizin yolu (73_aprs_ag.ino)
  float la[10], lo[10];
  bool  ok[10];
  for (int i = 0; i < nodes; i++) ok[i] = rfLinkWhere(node[i], la[i], lo[i], i == 0);
  for (int i = 0; i + 1 < nodes; i++) if (ok[i] && ok[i + 1]) rfLinkAdd(node[i], la[i], lo[i], node[i + 1], la[i + 1], lo[i + 1]);
}

// Gösterilecek bağlantılar: son 60 dakika, (süzgeç varsa o istasyonunkiler), uzaktan yakına
static void rfLinksSort() {
  const uint32_t unix = (uint32_t)time(nullptr);
  rflShown = 0;
  for (int i = 0; i < rflCount; i++) {
    if (!rfLinkLive(rfl[i].unix, unix)) continue;
    if (rflFilter[0] && strcmp(rfl[i].a, rflFilter) && strcmp(rfl[i].b, rflFilter)) continue;
    int k = rflShown++;
    while (k > 0 && rfl[rflOrder[k - 1]].km < rfl[i].km) { rflOrder[k] = rflOrder[k - 1]; k--; }
    rflOrder[k] = (int16_t)i;
  }
}

// Özet: canlı bağlantı sayısı, 200 km'den uzun olanlar, en uzunu (yoksa -1)
static int rfLinksStats(int& farN, int& longest) {
  const uint32_t unix = (uint32_t)time(nullptr);
  int n = 0;
  farN = 0; longest = -1;
  for (int i = 0; i < rflCount; i++) {
    if (!rfLinkLive(rfl[i].unix, unix)) continue;
    n++;
    if (rfl[i].km >= 200) farN++;
    if (longest < 0 || rfl[i].km > rfl[longest].km) longest = i;
  }
  return n;
}

// PROPAGATION sayfasındaki kutunun alt yazısı; uzun bağlantı varsa true (kutu sarı)
static bool rfLinksTileHint(char* out, size_t cap) {
  int farN, longest;
  const int n = rfLinksStats(farN, longest);
  if (n == 0) snprintf(out, cap, tr("who hears whom, APRS"));
  else snprintf(out, cap, tr("%d links, max %u km"), n, (unsigned)rfl[longest].km);
  return farN > 0;
}

// APRS haritasına çizim (drawAprsScreen'den, istasyon simgelerinden önce)
static void rfLinksDrawMap() {
  if (!rfLinksMap || rflCount == 0) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  const double world = 256.0 * (double)(1L << mapZoom);
  for (int pass = 0; pass < 2; pass++) {                  // uzun bağlantılar üstte kalsın
    for (int i = 0; i < rflCount; i++) {
      const RfLink& l = rfl[i];
      if (!rfLinkLive(l.unix, unix) || (l.km >= 200) != (pass == 1)) continue;
      double ax = mapWorldX(l.aLon, mapZoom) - (double)mapOriginX, bx = mapWorldX(l.bLon, mapZoom) - (double)mapOriginX;
      if (ax < -world * 0.5) ax += world; else if (ax > world * 0.5) ax -= world;
      if (bx < -world * 0.5) bx += world; else if (bx > world * 0.5) bx -= world;
      const double ay = mapWorldY(l.aLat, mapZoom) - (double)mapOriginY, by = mapWorldY(l.bLat, mapZoom) - (double)mapOriginY;
      if ((ax < 0 && bx < 0) || (ax > 479 && bx > 479) || (ay < 0 && by < 0) || (ay > 479 && by > 479)) continue;
      if (fabs(ax) > 4000 || fabs(bx) > 4000 || fabs(ay) > 4000 || fabs(by) > 4000) continue;
      const int x0 = (int)lround(ax), y0 = (int)lround(ay), x1 = (int)lround(bx), y1 = (int)lround(by);
      const uint16_t c = rfLinkColor(l.km);
      aprsFrame.drawLine(x0, y0, x1, y1, c);
      if (abs(x1 - x0) >= abs(y1 - y0)) aprsFrame.drawLine(x0, y0 + 1, x1, y1 + 1, c);
      else                              aprsFrame.drawLine(x0 + 1, y0, x1 + 1, y1, c);
    }
  }
  // Renk anahtarı (sol altta, ölçek çubuğunun üstünde)
  static const int16_t KM[6] = {25, 75, 150, 250, 350, 450};
  static const char* const LB[6] = {"<50", "100", "200", "300", "400", "+"};
  aprsFrame.fillRect(12, 418, 186, 18, TFT_BLACK);
  aprsFrame.setTextSize(1);
  aprsFrame.setTextDatum(middle_left);
  aprsFrame.setTextColor(TFT_WHITE, TFT_BLACK);
  aprsFrame.drawString(tr("km"), 16, 427);
  for (int i = 0; i < 6; i++) {
    aprsFrame.fillRect(34 + i * 27, 422, 6, 10, rfLinkColor(KM[i]));
    aprsFrame.drawString(LB[i], 42 + i * 27, 427);
  }
}

static void rfLinkAge(uint32_t t, char* out, size_t cap) {
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t s = unix > t ? unix - t : 0;
  snprintf(out, cap, "%lum", (unsigned long)(s / 60));
}

static void drawRfLinksBody() {
  char buf[112], g[8], age[8];
  lcd.fillRect(MARGIN + 1, 44, 468, 356, TFT_BLACK);
  rfLinksSort();
  int farN, longest;
  const int total = rfLinksStats(farN, longest);
  const int pages = rflShown > 0 ? (rflShown + RFL_ROWS - 1) / RFL_ROWS : 1;
  if (rflPage >= pages) rflPage = 0;
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  if (total == 0) {
    lcd.setTextSize(2);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(aprsState == APRS_ONLINE ? tr("LISTENING...") : WiFi.status() == WL_CONNECTED ? tr("CONNECTING TO APRS-IS...") : tr("NEEDS WIFI"), 240, 150);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("Every APRS packet names the stations that relayed it. From that this page"), 240, 196);
    lcd.drawString(tr("works out who heard whom directly by radio, and how far apart they are."), 240, 210);
    lcd.drawString(tr("Links appear here as packets arrive (a station must have sent its position)."), 240, 232);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("Normal local links are green. Long yellow, orange or red links: a VHF opening."), 240, 262);
  } else {
    lcd.setTextColor(green, TFT_BLACK);
    if (rflFilter[0]) snprintf(buf, sizeof(buf), tr("%s: %d links in the last 60 minutes (of %d in the area)"), rflFilter, rflShown, total);
    else              snprintf(buf, sizeof(buf), tr("last 60 minutes: %d direct radio links, %d longer than 200 km"), total, farN);
    lcd.drawString(buf, 240, 46);
    lcd.setTextColor(farN ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("longest: %s heard by %s, %u km"), rfl[longest].a, rfl[longest].b, (unsigned)rfl[longest].km);
    lcd.drawString(buf, 240, 60);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(greenDim, TFT_BLACK);
    if (rflFilter[0]) lcd.drawString(tr("                 STATION    LOCATOR  BEARING     km   AGO   PKTS  xPHG"), 20, 78);
    else              lcd.drawString(tr("SENT BY      HEARD BY       LOCATOR  BEARING     km   AGO   PKTS  xPHG"), 20, 78);
    for (int r = 0; r < RFL_ROWS; r++) {
      const int k = rflPage * RFL_ROWS + r;
      if (k >= rflShown) break;
      const RfLink& l = rfl[rflOrder[k]];
      const int y = RFL_Y0 + r * RFL_DY;
      rfLinkAge(l.unix, age, sizeof(age));
      lcd.setTextDatum(top_left);
      lcd.setTextColor(l.km >= 200 ? (uint16_t)TFT_WHITE : green, TFT_BLACK);
      if (rflFilter[0]) {                                 // seçili istasyondan bakış: öteki istasyonun yeri ve yönü
        const bool hears = !strcmp(l.b, rflFilter);
        maidenhead(hears ? l.aLat : l.bLat, hears ? l.aLon : l.bLon, g);
        const int brg = (int)lroundf(hears ? bearingDeg(l.bLat, l.bLon, l.aLat, l.aLon) : bearingDeg(l.aLat, l.aLon, l.bLat, l.bLon)) % 360;
        snprintf(buf, sizeof(buf), "%-16s %-9s  %-6s  %3d %-3s", hears ? tr("hears") : tr("is heard by"), hears ? l.a : l.b, g, brg, compass16(brg));
      } else {
        maidenhead(l.aLat, l.aLon, g);
        const int brg = (int)lroundf(bearingDeg(l.bLat, l.bLon, l.aLat, l.aLon)) % 360;
        snprintf(buf, sizeof(buf), "%-9s >  %-9s      %-6s  %3d %-3s", l.a, l.b, g, brg, compass16(brg));
      }
      lcd.drawTablo(buf, 20, y);
      lcd.fillRect(290, y - 2, 44, 13, rfLinkColor(l.km));
      lcd.setTextDatum(top_right);
      lcd.setTextColor(TFT_BLACK, rfLinkColor(l.km));
      snprintf(buf, sizeof(buf), "%u", (unsigned)l.km);
      lcd.drawTablo(buf, 330, y);
      lcd.setTextColor(green, TFT_BLACK);
      lcd.drawString(age, 372, y);
      snprintf(buf, sizeof(buf), "%u", (unsigned)l.n);
      lcd.drawString(buf, 416, y);
      const float ra = axPhgRangeKm(l.a), rb = axPhgRangeKm(l.b);   // iki ucun PHG menzili biliniyorsa: bağlantı bunun kaç katı
      if (ra > 0 && rb > 0) {
        const float ratio = (float)l.km / (ra + rb);
        lcd.setTextColor(ratio >= 1.5f ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
        snprintf(buf, sizeof(buf), "%.1f", ratio);
        lcd.drawString(buf, 462, y);
      }
    }
  }
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (total) lcd.drawString(rflFilter[0] ? tr("tap a row: that station  -  bearing is from the selected station") : tr("tap a call sign: only that station  -  bearing is from the hearing station"), 240, 386);
  else {
    snprintf(buf, sizeof(buf), tr("area: about %d km around your APRS map (zoom the map out for more)"), aprsFilterKm > 0 ? aprsFilterKm : aprsViewRadiusKm());
    lcd.drawString(buf, 240, 386);
  }
}

static void drawRfLinksButtons() {
  char b[16];
  const int pages = rflShown > 0 ? (rflShown + RFL_ROWS - 1) / RFL_ROWS : 1;
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  if (rflFilter[0]) snprintf(b, sizeof(b), "ALL");
  else if (pages > 1) snprintf(b, sizeof(b), "NEXT %d/%d", rflPage + 1, pages);
  else b[0] = 0;
  lcd.fillRect(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, TFT_BLACK);
  if (b[0]) uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, b, false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("ON MAP"), false);
}

static void drawRfLinks() {
  char t[32];
  if (rflFilter[0]) snprintf(t, sizeof(t), tr("%s RF LINKS"), rflFilter); else snprintf(t, sizeof(t), tr("APRS RF LINKS"));
  uiTitle(t);
  drawRfLinksBody();
  drawRfLinksButtons();
  rflDirty = false;
  rflDrawMs = millis();
}

// Saniyede bir: yeni bağlantı geldiyse (en çok 4 saniyede bir) ya da yarım dakikada bir yenile
static void rfLinksTick() {
  const uint32_t now = millis();
  if ((rflDirty && now - rflDrawMs >= 4000UL) || now - rflDrawMs >= 30000UL) {
    drawRfLinksBody();
    drawRfLinksButtons();
    rflDirty = false;
    rflDrawMs = now;
  }
}

static void rfLinksTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {
    rflFilter[0] = 0;
    rflPage = 0;
    if (appMode == MODE_APRS) aprsNetOpen(); else showScreen(SCR_PROP_MENU);   // APRS tarafından açıldıysa NETWORK sayfasına döner
  } else if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    if (rflFilter[0]) rflFilter[0] = 0;
    else rflPage++;                                       // (son sayfadan sonra başa döner: drawRfLinksBody)
    showScreen(SCR_RF_LINKS);
  } else if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) {
    rflFilter[0] = 0;
    rflPage = 0;
    if (!rfLinksMap) {
      rfLinksMap = true;
      lcd.fillScreen(TFT_BLACK);                          // (flaşa yazarken ekran titrer)
      saveSettings();
    }
    setMode(MODE_APRS);                                   // APRS haritası, bağlantılar çizili
  } else if (y >= RFL_Y0 - 2 && y < RFL_Y0 + RFL_ROWS * RFL_DY) {
    const int k = rflPage * RFL_ROWS + (y - (RFL_Y0 - 2)) / RFL_DY;
    if (k < 0 || k >= rflShown) return;
    const RfLink& l = rfl[rflOrder[k]];
    char pick[10];
    if (rflFilter[0]) snprintf(pick, sizeof(pick), "%s", !strcmp(l.b, rflFilter) ? l.a : l.b);
    else              snprintf(pick, sizeof(pick), "%s", x < 104 ? l.a : l.b);
    snprintf(rflFilter, sizeof(rflFilter), "%s", pick);
    rflPage = 0;
    showScreen(SCR_RF_LINKS);
  }
}

// ---------- APRS istasyon sayfası: çağrı işareti röle listesinde varsa rölenin bilgileri (5.28.1) ----------
// Çağrı işaretinin SSID'siz hâli röle listesindeki çağrı işaretiyle karşılaştırılır (YM6KTK-3 -> YM6KTK).
// Bulunanların rpts[] sıraları out'a yazılır (etkin olanlar önce); dönen değer toplam eşleşme sayısıdır.
static int aprsRptFind(const char* name, int* out, int cap) {
  char base[10];
  size_t n = 0;
  for (const char* p = name; *p && *p != '-' && n < sizeof(base) - 1; p++) base[n++] = (char)toupper((unsigned char)*p);
  base[n] = 0;
  if (n < 4) return 0;
  if (!rptLoaded) {                                       // liste bu açılışta henüz okunmadı
    if (tileInUse || rptBusy || !rptAlloc()) return 0;
    rptLoadFile();
  }
  if (rpts == nullptr) return 0;
  int total = 0, got = 0;
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i < rptCount; i++) {
      if ((rpts[i].status == RST_ACTIVE) != (pass == 0) || !rpts[i].rxHz) continue;
      size_t m = 0;
      while (rpts[i].call[m] && rpts[i].call[m] != '-' && rpts[i].call[m] != '/') m++;
      if (m != n || strncasecmp(rpts[i].call, base, n) != 0) continue;
      total++;
      if (got < cap) out[got++] = i;
    }
  }
  return total;
}

// Başlık ile satırlar arasındaki boşluğa en çok iki röle satırı
static void aprsStationRepeater() {
  if (selStation.isObject) return;
  int idx[2];
  const int total = aprsRptFind(selStation.name, idx, 2);
  char buf[48], f[16], sh[16];
  lcd.setTextDatum(top_center);
  for (int k = 0; k < total && k < 2; k++) {
    const Rpt& r = rpts[idx[k]];
    bpFmt(f, sizeof(f), r.rxHz);
    snprintf(buf, sizeof(buf), tr("RPT %s"), f);
    if (r.txHz && r.txHz != r.rxHz) { rptFmtShift(sh, sizeof(sh), (long)r.txHz - (long)r.rxHz); appendf(buf, sizeof(buf), " %s", sh); }
    if (r.toneD) appendf(buf, sizeof(buf), " T%d.%d", r.toneD / 10, r.toneD % 10);
    if (r.dmrId || r.cc) appendf(buf, sizeof(buf), " DMR CC%d", (int)r.cc);
    else if (r.mode[0] && strcasecmp(r.mode, "FM") != 0 && strlen(buf) + strlen(r.mode) < 36) appendf(buf, sizeof(buf), " %s", r.mode);
    if (r.status != RST_ACTIVE) appendf(buf, sizeof(buf), " ?");
    buf[37] = 0;
    lcd.setTextSize(2);
    lcd.setTextColor(r.status == RST_ACTIVE ? (uint16_t)TFT_CYAN : greenDim, TFT_BLACK);
    lcd.drawString(buf, 240, 91 + k * 18);
  }
  if (total > 2) {
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("+%d more under this call sign: HAM RADIO > REPEATERS"), total - 2);
    lcd.setTextDatum(top_right);
    lcd.drawString(buf, 462, 120);
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_72_rf_baglanti() {
  rflOrder = (int16_t*)memTab((sizeof(int16_t) * (RFL_MAX)));
}
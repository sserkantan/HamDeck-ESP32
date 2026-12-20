// =====================================================================================================
// MODÜL: arkadaş uyarısı (APRS MENU > NETWORK > FRIENDS)                                  sürüm 5.31
// Listedeki bir çağrı işaretinden APRS paketi duyulunca (ilk kez ya da 30 dakikalık sessizlikten sonra)
// sesli uyarı, ekranın köşesinde ve haritanın durum satırında ad, uzaklık ve yön.
//
//   Eşleşme : "TA1ABC" her SSID'yi (TA1ABC, TA1ABC-7, TA1ABC-9) kapsar; "TA1ABC-9" yalnızca kendisini.
//   Kaynak  : APRS-IS akışı (APRS modunda ya da STAY CONNECTED açıkken) ve RF DECODER (mikrofondan).
//             Yol bilgisinden: bir geçidin radyodan duyduğu (qAR / qAO), internetten gelen (TCPIP) ya da
//             bu cihazın kendisinin çözdüğü paket.
//   Uyarı   : SOUND (ses + ekranı uyandırır), SILENT (yalnızca ekranda), OFF. Ses düzeyi ve sessiz saatler
//             SETTINGS > SOUND'daki gibidir. Aynı istasyon 30 dakika susmadan yeniden uyarı vermez.
//   Saklama : liste NVS'te ("frnd", virgülle ayrılmış; "fral" uyarı türü). Son duyulma bilgisi yalnızca
//             bellekte (açılışta boş).
//
// Ana dosyayla bağlantısı: friendLine (aprsHandleLine ve 57_aprs_rf.ino), friendService (loop), friendTick,
// drawFriends / friendTap (SCR_APRS_FRIENDS), friendKeyboardDone (KB_FRIEND), friendBadge (badgeService,
// drawHomeCounts), friendMapNote (APRS haritasının durum satırı), friendDrawMap (drawAprsScreen),
// friendTileHint (NETWORK kutusu). Web paneli (80_web.ino) friends[] ve friendAlert'i doğrudan okur.
// =====================================================================================================

const int FR_MAX = 8;
const uint32_t FR_GAP_S = 1800;                           // bu kadar susup yeniden duyulan istasyon yeniden uyarır
const uint32_t FR_NOTE_S = 600;                           // köşedeki ve haritadaki yazı en çok bu kadar kalır
enum { FR_VIA_NONE = 0, FR_VIA_NET, FR_VIA_GATE, FR_VIA_RF };
enum { FRA_OFF = 0, FRA_SOUND, FRA_SILENT };
const int FR_Y0 = 78, FR_DY = 40, FR_H = 36, FR_DEL_X = 410, FR_DEL_W = 56;
const int FR_BACK_W = 110, FR_ALERT_X = 138, FR_ALERT_W = 192, FR_PROX_X = 338, FR_PROX_W = 122;   // 5.49: BACK, ALERT, PROXIMITY

struct FriendRec {
  char     call[10];                                      // listedeki yazılış (SSID'siz: her SSID)
  char     heardAs[10];                                   // son duyulan tam çağrı işareti
  char     gate[10];                                      // radyodan duyan geçit (FR_VIA_GATE)
  uint32_t unix;                                          // son duyulma (0: duyulmadı)
  float    lat, lon;
  bool     hasPos;
  uint8_t  via;
};
static FriendRec* friends = nullptr;   // 5.52: PSRAM (memInit)
static int      friendN = 0;
static uint8_t  friendAlert = FRA_SOUND;
static bool     friendLoaded = false;
static int      friendNew = -1;                           // son uyarı veren kayıt (görülene ya da 10 dakika dolana dek)
static uint32_t friendNewUnix = 0;
static uint32_t friendAlerts = 0;                         // açılıştan beri verilen uyarı sayısı
static int      friendSlot = 0;                           // klavyeyle eklenecek satır
static uint32_t friendDrawMs = 0;
static bool     friendDirty = false;

static void friendLoad() {
  friendLoaded = true;
  Preferences pf;
  pf.begin("airradar", true);
  char s[FR_MAX * 11 + 2];
  s[0] = 0;
  pf.getString("frnd", s, sizeof(s));
  friendAlert = pf.getUChar("fral", FRA_SOUND);
  pf.end();
  if (friendAlert > FRA_SILENT) friendAlert = FRA_SOUND;
  memset(friends, 0, (sizeof(FriendRec) * (FR_MAX)));
  friendN = 0;
  char* save = nullptr;
  for (char* t = strtok_r(s, ",", &save); t && friendN < FR_MAX; t = strtok_r(nullptr, ",", &save)) {
    if (!normalizeCallsign(t)) continue;
    snprintf(friends[friendN++].call, sizeof(friends[0].call), "%.9s", t);
  }
}

static void friendSave() {
  char s[FR_MAX * 11 + 2];
  s[0] = 0;
  for (int i = 0; i < friendN; i++) appendf(s, sizeof(s), i ? ",%s" : "%s", friends[i].call);
  Preferences pf;
  pf.begin("airradar", false);
  if (friendN) pf.putString("frnd", s); else pf.remove("frnd");
  pf.putUChar("fral", friendAlert);
  pf.end();
}

// Çağrı işaretinin listedeki karşılığı; yoksa -1
static int friendMatch(const char* call) {
  if (!friendLoaded) friendLoad();
  for (int i = 0; i < friendN; i++) {
    const char* f = friends[i].call;
    if (strchr(f, '-')) { if (strcasecmp(f, call) == 0) return i; continue; }
    const size_t n = strlen(f);
    if (strncasecmp(f, call, n) == 0 && (call[n] == 0 || call[n] == '-')) return i;
  }
  return -1;
}

// Listeyi baştan kurar (web panelinden). calls: boş olanlar atlanır, aynı yazılış bir kez alınır.
static void friendSetAll(char calls[][10], int n, uint8_t alert) {
  if (!friendLoaded) friendLoad();
  FriendRec old[FR_MAX];
  memcpy(old, friends, sizeof(old));
  const int oldN = friendN;
  memset(friends, 0, (sizeof(FriendRec) * (FR_MAX)));
  friendN = 0;
  for (int i = 0; i < n && friendN < FR_MAX; i++) {
    if (!calls[i][0]) continue;
    bool dup = false;
    for (int k = 0; k < friendN; k++) if (strcasecmp(friends[k].call, calls[i]) == 0) dup = true;
    if (dup) continue;
    FriendRec& f = friends[friendN++];
    for (int k = 0; k < oldN; k++) if (strcasecmp(old[k].call, calls[i]) == 0) f = old[k];      // son duyulma bilgisi kalsın
    snprintf(f.call, sizeof(f.call), "%.9s", calls[i]);
  }
  friendAlert = alert > FRA_SILENT ? (uint8_t)FRA_SOUND : alert;
  friendNew = -1;
  friendSave();
  uiBadgeKey = -1;
}

static void friendDelete(int k) {
  if (k < 0 || k >= friendN) return;
  for (int i = k; i < friendN - 1; i++) friends[i] = friends[i + 1];
  friendN--;
  memset(&friends[friendN], 0, sizeof(FriendRec));
  if (friendNew == k) friendNew = -1; else if (friendNew > k) friendNew--;
  friendSave();
  uiBadgeKey = -1;
}

static void friendDistBrg(int k, char* out, size_t cap) {      // (kendi türümüz imzada olmaz: dizin alır)
  const FriendRec& f = friends[k];
  char d[16];
  const float km = distanceKm(homeLat, homeLon, f.lat, f.lon);
  fmtDistance(d, sizeof(d), km);
  if (km < 0.05f) { snprintf(out, cap, "%s", d); return; }
  snprintf(out, cap, "%s %s", d, compass16(bearingDeg(homeLat, homeLon, f.lat, f.lon)));
}

static void friendAlertNow(int k) {
  FriendRec& f = friends[k];
  char where[32];
  if (f.hasPos) friendDistBrg(k, where, sizeof(where)); else snprintf(where, sizeof(where), tr("no position"));
  friendAlerts++;
  if (friendAlert == FRA_OFF) return;
  friendNew = k;
  friendNewUnix = f.unix;
  friendDirty = true;
  uiBadgeKey = -1;
  aprsDirty = true;
  Serial.printf("Arkadas uyarisi: %s duyuldu (%s, %s)\n", f.heardAs, where,
                f.via == FR_VIA_RF ? "RF DECODER" : f.via == FR_VIA_GATE ? f.gate : f.via == FR_VIA_NET ? "internet" : "?");
  if (friendAlert != FRA_SOUND) return;
  if (sndQuietNow()) { Serial.println("Arkadas uyarisi: sessiz saat, ses yok"); return; }
  screenWake();
  if (sndBegin()) { audioBeep(880, 80); audioBeep(1109, 80); audioBeep(1319, 80); audioBeep(1760, 160); }
}

// Her APRS satırı için (aprsHandleLine; RF DECODER'dan rf = true). parsed: aprsP bu satırdan mı dolu.
static void friendLine(const char* line, bool parsed, bool rf) {
  if (!friendLoaded) friendLoad();
  if (friendN == 0 || line == nullptr) return;
  char src[10];
  int n = 0;
  while (line[n] && line[n] != '>' && n < 9) { src[n] = line[n]; n++; }
  if (line[n] != '>' || n < 3) return;
  src[n] = 0;
  if (strcasecmp(src, cfgCall) == 0) return;              // bu cihazın kendi paketi
  const int k = friendMatch(src);
  if (k < 0) return;
  FriendRec& f = friends[k];
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t prev = f.unix;
  snprintf(f.heardAs, sizeof(f.heardAs), "%s", src);
  f.unix = unix ? unix : 1;
  // Nereden: bu cihazın çözücüsü, radyodan duyan geçit ya da internet
  const char* colon = strchr(line, ':');
  const size_t pathLen = colon ? (size_t)(colon - line) : strlen(line);
  f.gate[0] = 0;
  if (rf) f.via = FR_VIA_RF;
  else {
    f.via = FR_VIA_NET;
    static const char* const QR[4] = {",qAR,", ",qAr,", ",qAO,", ",qAo,"};
    for (int q = 0; q < 4; q++) {
      const char* p = strstr(line, QR[q]);
      if (!p || (size_t)(p - line) >= pathLen) continue;
      p += 5;
      int g = 0;
      while (p[g] && p[g] != ',' && p[g] != ':' && g < 9) { f.gate[g] = p[g]; g++; }
      f.gate[g] = 0;
      f.via = FR_VIA_GATE;
      break;
    }
  }
  // Konum: bu paketten (nesne değilse), yoksa istasyon tablosundaki son bilinen yer
  if (parsed && aprsP.hasPos && !aprsP.isObject && strcasecmp(aprsP.name, src) == 0) { f.lat = aprsP.lat; f.lon = aprsP.lon; f.hasPos = true; }
  else if (stations != nullptr) {
    const int si = aprsFindStation(src);
    if (si >= 0) { f.lat = stations[si].lat; f.lon = stations[si].lon; f.hasPos = true; }
  }
  friendDirty = true;
  if (prev == 0 || unix - prev > FR_GAP_S) friendAlertNow(k);
}

// Köşe etiketi (başlıklı sayfalar) için kısa yazı; etkin uyarı yoksa false
static bool friendBadge(char* out, size_t cap) {
  if (friendNew < 0 || friendNew >= friendN) return false;
  snprintf(out, cap, "FRIEND %s", friends[friendNew].heardAs);
  return true;
}
static int friendBadgeKey() {
  return friendNew < 0 ? 0 : (8 + friendNew) * 10000000;
}

// APRS haritasının durum satırı
static bool friendMapNote(char* out, size_t cap) {
  if (friendNew < 0 || friendNew >= friendN) return false;
  const FriendRec& f = friends[friendNew];
  char w[32];
  if (f.hasPos) friendDistBrg(friendNew, w, sizeof(w)); else snprintf(w, sizeof(w), tr("position not known"));
  snprintf(out, cap, " FRIEND %s on the air: %s ", f.heardAs, w);
  return true;
}

// Haritada listedeki istasyonların çevresine çift halka (simgelerin üstüne)
static void friendDrawMap() {
  if (stations == nullptr || friendN == 0) return;
  for (int i = 0; i < stationCount; i++) {
    const AprsStation& st = stations[i];
    if (st.isObject || friendMatch(st.name) < 0) continue;
    int x, y;
    if (!axMapXY(st.lat, st.lon, x, y) || x < -20 || x > 500 || y < -20 || y > 500) continue;
    aprsFrame.drawCircle(x, y, 15, TFT_BLACK);
    aprsFrame.drawCircle(x, y, 14, TFT_CYAN);
    aprsFrame.drawCircle(x, y, 13, TFT_CYAN);
    aprsFrame.drawCircle(x, y, 12, TFT_BLACK);
  }
}

// NETWORK kutusunun alt yazısı
static bool friendTileHint(char* out, size_t cap) {
  if (!friendLoaded) friendLoad();
  const uint32_t unix = (uint32_t)time(nullptr);
  int on = 0;
  for (int i = 0; i < friendN; i++) if (friends[i].unix && unix - friends[i].unix <= FR_GAP_S) on++;
  if (friendN == 0) snprintf(out, cap, tr("alert on a call sign"));
  else if (on) snprintf(out, cap, tr("%d of %d on the air"), on, friendN);
  else snprintf(out, cap, "%d watched%s", friendN, friendAlert == FRA_OFF ? ", alert off" : "");
  return on > 0;
}

// Ana döngüden: uyarı yazısı görülünce (sayfa ya da istasyonun sayfası açılınca) ya da 10 dakika sonra kalkar
static void friendService(uint32_t now) {
  (void)now;
  if (friendNew < 0) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  const bool seen = screen == SCR_APRS_FRIENDS || (screen == SCR_STATION && friendMatch(selStation.name) == friendNew);
  if (!seen && unix - friendNewUnix < FR_NOTE_S) return;
  friendNew = -1;
  uiBadgeKey = -1;
  aprsDirty = true;
}

// ---------- Sayfa ----------
static void drawFriendRows() {
  char buf[96], a[12], w[32];
  const uint32_t unix = (uint32_t)time(nullptr);
  lcd.fillRect(MARGIN + 1, 44, 468, FR_Y0 + FR_MAX * FR_DY - 44, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("A sound when one of these is heard after 30 minutes of silence."), 240, 48);
  if (appMode != MODE_APRS && !bgAprs) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("Outside APRS mode only with APRS SETTINGS > STAY CONNECTED on."), 240, 61);
  } else {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("TA1ABC = every SSID, TA1ABC-9 = only that one. Tap a row for the station."), 240, 61);
  }
  for (int r = 0; r < FR_MAX; r++) {
    const int y = FR_Y0 + r * FR_DY;
    lcd.setTextDatum(top_left);
    if (r >= friendN) {
      lcd.drawRoundRect(12, y, 456, FR_H, 6, greenDark);
      if (r == friendN) {
        lcd.setTextSize(1);
        lcd.setTextColor(greenDim, TFT_BLACK);
        lcd.drawString(tr("+ tap to add a call sign"), 26, y + 14);
      }
      continue;
    }
    const FriendRec& f = friends[r];
    const bool on = f.unix && unix - f.unix <= FR_GAP_S;
    lcd.drawRoundRect(12, y, 456, FR_H, 6, on ? (uint16_t)TFT_CYAN : greenDim);
    lcd.setTextSize(2);
    lcd.setTextColor(on ? (uint16_t)TFT_CYAN : (uint16_t)TFT_WHITE, TFT_BLACK);
    lcd.drawString(f.call, 24, y + 10);
    lcd.setTextSize(1);
    if (!f.unix) {
      lcd.setTextColor(greenDim, TFT_BLACK);
      lcd.drawString(tr("not heard since power-on"), 154, y + 14);
    } else {
      axFmtAge(f.unix, a, sizeof(a));
      if (f.hasPos) friendDistBrg(r, w, sizeof(w)); else snprintf(w, sizeof(w), tr("no position"));
      lcd.setTextColor(on ? (uint16_t)TFT_CYAN : green, TFT_BLACK);
      snprintf(buf, sizeof(buf), tr("%s   %s ago"), w, a);
      lcd.drawString(buf, 154, y + 7);
      lcd.setTextColor(greenDim, TFT_BLACK);
      if (f.via == FR_VIA_RF)        snprintf(buf, sizeof(buf), tr("heard by this device (RF DECODER)"));
      else if (f.via == FR_VIA_GATE) snprintf(buf, sizeof(buf), "radio, gate %s", f.gate);
      else                           snprintf(buf, sizeof(buf), "internet");
      if (strcasecmp(f.heardAs, f.call)) appendf(buf, sizeof(buf), "  as %s", f.heardAs);
      lcd.drawString(buf, 154, y + 21);
    }
    lcd.drawRoundRect(FR_DEL_X, y + 4, FR_DEL_W - 4, FR_H - 8, 4, greenDim);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("X", FR_DEL_X + (FR_DEL_W - 4) / 2, y + FR_H / 2);
  }
  friendDirty = false;
  friendDrawMs = millis();
}

static void drawFriends() {
  if (!friendLoaded) friendLoad();
  uiTitle(tr("FRIEND ALERT"));
  drawFriendRows();
  static const char* const AL[3] = {"ALERT: OFF", "ALERT: SOUND", "ALERT: SILENT"};
  uiButton(SP3_BACK_X, SATB_Y, FR_BACK_W, SATB_H, tr("BACK"), false);
  uiButton(FR_PROX_X, SATB_Y, FR_PROX_W, SATB_H, tr("PROXIMITY"), false);      // yaklaşma alarmı (77_yakinlik.ino)
  uiButton(FR_ALERT_X, SATB_Y, FR_ALERT_W, SATB_H, tr(AL[friendAlert % 3]), friendAlert != FRA_OFF);
}

// Saniyede bir: yeni duyulma olduysa (en çok 3 saniyede bir) ya da yarım dakikada bir yenile
static void friendTick() {
  const uint32_t now = millis();
  if ((friendDirty && now - friendDrawMs >= 3000UL) || now - friendDrawMs >= 30000UL) drawFriendRows();
}

static void friendTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, FR_BACK_W, SATB_H)) { showScreen(SCR_APRS_NET); return; }
  if (inRect(x, y, FR_PROX_X, SATB_Y, FR_PROX_W, SATB_H)) { showScreen(SCR_APRS_PROX); return; }
  if (inRect(x, y, FR_ALERT_X, SATB_Y, FR_ALERT_W, SATB_H)) {
    friendAlert = (uint8_t)(friendAlert == FRA_SOUND ? FRA_SILENT : friendAlert == FRA_SILENT ? FRA_OFF : FRA_SOUND);
    friendSave();
    showScreen(SCR_APRS_FRIENDS);
    return;
  }
  if (y < FR_Y0 || y >= FR_Y0 + FR_MAX * FR_DY) return;
  const int r = (y - FR_Y0) / FR_DY;
  if (r >= friendN) {                                     // boş satır: yeni çağrı işareti
    if (friendN >= FR_MAX) return;
    friendSlot = friendN;
    openKeyboard(KB_FRIEND, "FRIEND", "call sign: TA1ABC (any SSID) or TA1ABC-9", "", 9, 1);
    return;
  }
  if (x >= FR_DEL_X) { friendDelete(r); drawFriendRows(); return; }
  if (stations == nullptr) return;
  const int si = aprsFindStation(friends[r].heardAs[0] ? friends[r].heardAs : friends[r].call);
  if (si < 0) return;
  selStation = stations[si];
  stationFromList = false;
  showScreen(SCR_STATION);
}

static void friendKeyboardDone(bool ok) {
  if (ok && kbText[0]) {
    if (!normalizeCallsign(kbText)) { kbShowError("INVALID: e.g. TA1ABC or TA1ABC-9"); return; }
    for (int i = 0; i < friendN; i++) if (strcasecmp(friends[i].call, kbText) == 0) { kbShowError("ALREADY IN THE LIST"); return; }
    if (friendN < FR_MAX) {
      memset(&friends[friendN], 0, sizeof(FriendRec));
      snprintf(friends[friendN].call, sizeof(friends[0].call), "%.9s", kbText);
      friendN++;
      friendSave();
    }
  }
  showScreen(SCR_APRS_FRIENDS);
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_74_arkadas() {
  static_assert(std::is_trivially_copyable<FriendRec>::value, "FriendRec PSRAM'e sifirlanarak konur");
  friends = (FriendRec*)memTab((sizeof(FriendRec) * (FR_MAX)));
}
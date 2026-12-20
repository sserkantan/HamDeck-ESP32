// SPDX-License-Identifier: GPL-3.0-or-later
// 59_hesaplar.ino - ACCOUNTS sayfası (SETTINGS > ACCOUNTS; 5.56)
//
// Giriş bilgisi isteyen her şey tek sayfada: çağrı işareti (APRS-IS girişi ondan hesaplanır), Wi-Fi, DMR hesabı,
// MESH MQTT hesabı, DX CLUSTER sunucusu. Her satır durumunu gösterir (ayarlı mı, bağlı mı) ve dokununca o hesabın
// KENDİ sayfasını açar; o sayfanın BACK düğmesi buraya döner (accReturn). Burada hiçbir parola gösterilmez ya da
// saklanmaz: sayfa yalnızca bir yol göstericidir. Neden: ayarlar silindiğinde (yeniden kurulum, RESET) nerelere
// yeniden giriş yapılacağını hatırlamak gerekmesin.
//
// Bu dosya ana dosyadan sonra geldiği için ana dosya buradaki DEĞİŞKENLERİ göremez; işlevleri çağırır.

enum { ACR_CALL = 0, ACR_WIFI, ACR_DMR, ACR_MESH, ACR_DXC, ACR_ROWS };
static bool     accFrom = false;                        // hesap sayfalarından birine buradan gidildi: BACK buraya döner
static uint32_t accDrawMs = 0;

// Satırın değeri. Dönen: 0 ayarlı değil (sarı), 1 ayarlı (yeşil), 2 bağlı (parlak)
static int accRowState(int row, char* out, size_t n) {
  switch (row) {
    case ACR_CALL:
      if (!cfgCall[0]) { snprintf(out, n, tr("not set >")); return 0; }
      if (aprsState == APRS_ONLINE && aprsVerified) { snprintf(out, n, "%s  APRS-IS ok >", cfgCall); return 2; }
      snprintf(out, n, "%s >", cfgCall);
      return 1;
    case ACR_WIFI:
      if (WiFi.status() == WL_CONNECTED) { snprintf(out, n, "%.18s >", WiFi.SSID().c_str()); return 2; }
      if (wifiNetCount > 0) { snprintf(out, n, tr("%d saved, offline >"), wifiNetCount); return 1; }
      snprintf(out, n, tr("no network saved >"));
      return 0;
    case ACR_DMR:
      if (dmrUserId == 0 && !dmrPassword[0]) { snprintf(out, n, tr("not set >")); return 0; }
      if (dmrUserId == 0) { snprintf(out, n, tr("DMR ID missing >")); return 0; }
      if (!dmrPassword[0]) { snprintf(out, n, tr("password missing >")); return 0; }
      if (dmrState == DMR_ONLINE) { snprintf(out, n, "%lu  connected >", (unsigned long)dmrUserId); return 2; }
      snprintf(out, n, "%lu >", (unsigned long)dmrUserId);
      return 1;
    case ACR_MESH:
      if (!meshUser[0] || !meshPass[0]) { snprintf(out, n, "%s >", !meshUser[0] && !meshPass[0] ? tr("user / password not set") : !meshUser[0] ? tr("user missing") : tr("password missing")); return 0; }
      if (meshState == MESH_ONLINE) { snprintf(out, n, tr("%.14s  connected >"), meshUser); return 2; }
      snprintf(out, n, "%.20s >", meshUser);
      return 1;
    default:
      if (dxcState == DXC_ONLINE) { snprintf(out, n, "%.20s  on >", dxcHost); return 2; }
      snprintf(out, n, "%.26s >", dxcHost);
      return 1;
  }
}

// Ayarlı olmayan hesap sayısı (DX CLUSTER'ın varsayılan sunucusu olduğu için sayılmaz)
static int accMissing() {
  char t[40];
  int n = 0;
  for (int i = 0; i < ACR_ROWS; i++) if (accRowState(i, t, sizeof(t)) == 0) n++;
  return n;
}

// SETTINGS kutusunun alt yazısı. true: hepsi ayarlı
static bool accTileHint(char* out, size_t n) {
  const int miss = accMissing();
  if (!cfgCall[0]) snprintf(out, n, miss > 1 ? tr("callsign + %d not set") : tr("callsign not set"), miss - 1);
  else if (miss > 0) snprintf(out, n, tr("%s, %d not set"), cfgCall, miss);
  else snprintf(out, n, "%s", cfgCall);
  return miss == 0;
}

static void drawAccountsRow(int row) {
  static const char* const NAME[ACR_ROWS] = {"CALLSIGN", "WIFI", "DMR", "MESH", "DX CLUSTER"};
  char v[40];
  const int st = accRowState(row, v, sizeof(v));
  const int y = SET_Y0 + row * SET_DY;
  lcd.fillRect(SET_X, y, SET_W, SET_H, TFT_BLACK);
  lcd.drawRect(SET_X, y, SET_W, SET_H, greenDim);
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(tr(NAME[row]), SET_X + 12, y + SET_H / 2);
  lcd.setTextDatum(middle_right);
  lcd.setTextColor(st == 0 ? (uint16_t)TFT_YELLOW : st == 2 ? greenBright : green, TFT_BLACK);
  lcd.drawString(v, SET_X + SET_W - 12, y + SET_H / 2);
}

static void drawAccounts() {
  accFrom = false;                                      // bu sayfa çizildiyse dönüş tamamlanmıştır
  accDrawMs = millis();
  uiTitle(tr("ACCOUNTS"));
  for (int i = 0; i < ACR_ROWS; i++) drawAccountsRow(i);
  uiCenterText(tr("Tap a row to open its own page."), 312, green);
  uiCenterText(tr("Passwords are not in the web backup:"), 342, greenDim);
  uiCenterText(tr("enter them again after a reset."), 364, greenDim);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

// Hesap sayfalarının BACK düğmesi çağırır. true: ACCOUNTS'tan gelinmişti ve oraya dönüldü
static bool accReturn() {
  if (!accFrom) return false;
  accFrom = false;
  if (appMode == MODE_MESH && screen == SCR_SETTINGS) appMode = MODE_HOME;     // MESH ayarları için girilen moddan çık
  showScreen(SCR_ACCOUNTS);
  return true;
}

static void accountsTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_COMMON); return; }
  for (int row = 0; row < ACR_ROWS; row++) {
    if (!inRect(x, y, SET_X, SET_Y0 + row * SET_DY, SET_W, SET_H)) continue;
    if (row == ACR_CALL) {
      char now[40];
      snprintf(now, sizeof(now), tr("now: %s"), cfgCall[0] ? cfgCall : tr("(not set)"));
      openKeyboard(KB_CALLSIGN, "YOUR CALLSIGN", now, "", 9, 1);
      return;
    }
    accFrom = true;
    if (row == ACR_WIFI) enterWifiSetup(false);
    else if (row == ACR_DMR) showScreen(SCR_DMR_ACCOUNT);
    else if (row == ACR_MESH) {                          // MESH ayarları mod ayar sayfasıdır: o sayfa moda bakar
      appMode = MODE_MESH;
      settingsPage = 0;
      showScreen(SCR_SETTINGS);
    } else {
      dxcPage = 0;
      showScreen(SCR_DXC);
    }
    accFrom = true;                                     // (açılan sayfanın çizimi bayrağa dokunmaz; yine de açıkça)
    return;
  }
}

// Ana döngüden: sayfa açıkken bağlantı durumları iki saniyede bir yenilenir
static void accService(uint32_t now) {
  if (screen != SCR_ACCOUNTS || (int32_t)(now - accDrawMs) < 2000) return;
  accDrawMs = now;
  for (int i = 0; i < ACR_ROWS; i++) drawAccountsRow(i);
}

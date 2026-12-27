// 62_gunun_bilgisi.ino - günün bilgisi şeridi ve saat haritasında ISS                          sürüm 5.46
//
// Günün bilgisi: STATION CLOCK ekranında güneş satırı ile harita arasında tek satır (en çok 75 harf). Tamamen
// çevrimdışıdır: aşağıdaki tablodan saatte bir sıradaki bilgi (Q kodu, fonetik, anten, işletme, bant). Tek sayılı
// dakikalarda, varsa hatırlatma gösterilir: süren ya da 24 saat içinde başlayacak yarışma, süren ya da bir saat içinde
// başlayacak çevrim (63_yarismalar.ino'daki ctReminder; yalnızca ELDEKİ listelerden - bunun için indirme yapılmaz).
// AUTO CYCLE saat ekranını da gösterdiği için şerit döngüde de görünür.
// Saat haritasında ISS: uydu öğeleri eldeyse (SATELLITES için indirilenler) ISS'in şimdiki yeri ve önündeki bir turluk
// yer izi çizilir. Ek indirme yapılmaz; öğe yoksa hiçbir şey çizilmez.

const int TIP_Y = 162;                     // güneş satırı (144-160) ile harita çerçevesi (171) arası
static const char* const TIPS[] = {
  "Q CODE  QRZ? - who is calling me?",
  "Q CODE  QTH - my location is ...   QTH? - what is your location?",
  "Q CODE  QSL - I acknowledge receipt   QSL? - can you acknowledge?",
  "Q CODE  QRM - interference from other stations   QRN - atmospheric noise",
  "Q CODE  QSB - your signal is fading",
  "Q CODE  QRP - reduce power (also: low power operating, 5 W or less)",
  "Q CODE  QRO - increase power   QRT - stop sending, closing down",
  "Q CODE  QSY - change frequency   QRX - wait, I will call you again",
  "Q CODE  QRV - I am ready   QRL? - is this frequency in use?",
  "Q CODE  QSO - a contact   QRG - exact frequency   QRS - send more slowly",
  "PHONETIC  A Alfa  B Bravo  C Charlie  D Delta  E Echo  F Foxtrot  G Golf",
  "PHONETIC  H Hotel  I India  J Juliett  K Kilo  L Lima  M Mike  N November",
  "PHONETIC  O Oscar  P Papa  Q Quebec  R Romeo  S Sierra  T Tango  U Uniform",
  "PHONETIC  V Victor  W Whiskey  X X-ray  Y Yankee  Z Zulu",
  "ANTENNA  half-wave dipole: total length in metres = 142.5 / MHz",
  "ANTENNA  quarter-wave vertical: length in metres = 71.25 / MHz",
  "ANTENNA  full-wave loop: circumference in metres = 306 / MHz",
  "ANTENNA  wavelength in metres = 300 / MHz",
  "ANTENNA  reflected power: SWR 1.5 - 4%, SWR 2 - 11%, SWR 3 - 25%",
  "ANTENNA  twice the power is +3 dB; one S unit is 6 dB, four times the power",
  "ANTENNA  a dipole is about 73 ohm in free space; an inverted V is nearer 50",
  "ANTENNA  coax loss grows with frequency: on 70 cm keep the cable short",
  "REPORT  RST: Readability 1-5, Strength 1-9, Tone 1-9 (tone only for CW)",
  "REPORT  59 is loud and clear, 599 on CW; on FT8 the report is the SNR in dB",
  "OPERATING  listen first, then ask: is this frequency in use?",
  "OPERATING  on a repeater leave a pause between overs so others can break in",
  "OPERATING  give your callsign at the start, the end and every ten minutes",
  "OPERATING  CQ DX means: only stations outside my own continent, please",
  "OPERATING  in a pile-up send your full callsign once, then listen",
  "OPERATING  UP or SPLIT: the DX station listens above its own frequency",
  "OPERATING  73 means best regards - one is enough; 88 means love and kisses",
  "BAND  grey line: at sunrise and sunset the low bands open along it",
  "BAND  20 m is the daytime DX band; 40 m goes far at night, local by day",
  "BAND  10 m and 6 m: sporadic E peaks from May to August and around December",
  "BAND  FM calling in Region 1: 145.500 MHz on 2 m, 433.500 MHz on 70 cm",
  "BAND  APRS 144.800 MHz; FT8 on 7.074, 14.074, 21.074, 28.074, 50.313 MHz",
  "BAND  a high K index (5 and above) weakens HF and can bring aurora on VHF",
  "BAND  solar flux above 150 opens 15, 12 and 10 m; low flux favours 40, 80",
  "TIME  contests, logs and schedules use UTC; Turkey is UTC+3 all year",
  "SAFETY  disconnect the antennas when a thunderstorm is near",
  "SAFETY  never touch an antenna while transmitting; keep people away from it",
  "EMERGENCY  IARU R1 centres of activity: 3760, 7110, 14300, 18160, 21360 kHz",
};
const int TIP_N = sizeof(TIPS) / sizeof(TIPS[0]);

// Şu an gösterilecek satır. reminder: hatırlatma mı (sarı çizilir)
static void tipText(uint32_t unix, char* out, size_t n, bool& reminder) {
  reminder = false;
  if (unix > 1700000000UL && ((unix / 60UL) & 1UL) && ctReminder(out, n)) {
    reminder = true;
    return;
  }
  snprintf(out, n, "%s", tr(TIPS[(unix / 3600UL) % (uint32_t)TIP_N]));
}

static void tipDrawClock() {
  char buf[96];
  bool rem;
  tipText((uint32_t)time(nullptr), buf, sizeof(buf), rem);
  lcd.fillRect(15, TIP_Y - 1, 450, 9, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(rem ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
  lcd.drawString(buf, 240, TIP_Y);
}

// ---------- saat haritasında ISS ----------
static int issIndex() {
  for (int i = 0; i < SAT_COUNT; i++) {
    if (SAT_LIST[i].catnr == 25544) return i;
  }
  return -1;
}

// Haritaya (x0, y0 sol üst köşe) ISS'in yer izini ve şimdiki yerini çizer. false: öğeler elde değil
static bool issDrawOnMap(int x0, int y0, uint32_t unix) {
  const int k = issIndex();
  if (k < 0 || satOrbits == nullptr || !(satHaveMask & (uint16_t)(1u << k))) return false;
  SatLook s;
  int px = -1, py = -1;
  const uint16_t cTrack = uiRgb(0, 180, 255);
  for (uint32_t t = unix; t <= unix + 93UL * 60UL; t += 90UL) {                   // önündeki bir tur (yaklaşık 93 dakika)
    if (!satLookAt(satOrbits[k], (double)t, homeLat, homeLon, 0.0, s)) return false;
    const int x = x0 + (int)((s.subLonDeg + 180.0) * WORLD_W / 360.0), y = y0 + (int)((90.0 - s.subLatDeg) * WORLD_H / 180.0);
    if (px >= 0 && abs(x - px) < WORLD_W / 2 && ((t - unix) / 90UL) % 2UL == 1UL) lcd.drawLine(px, py, x, y, cTrack);
    px = x;
    py = y;
  }
  if (!satLookAt(satOrbits[k], (double)unix, homeLat, homeLon, 0.0, s)) return false;
  const int x = x0 + (int)((s.subLonDeg + 180.0) * WORLD_W / 360.0), y = y0 + (int)((90.0 - s.subLatDeg) * WORLD_H / 180.0);
  const uint16_t c = s.elDeg > 0.0 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE;  // ufkumuzun üstündeyse sarı
  lcd.fillRect(x - 2, y - 2, 5, 5, c);
  lcd.drawFastHLine(x - 7, y, 15, c);                   // güneş panelleri
  lcd.drawFastVLine(x - 7, y - 2, 5, c);
  lcd.drawFastVLine(x + 7, y - 2, 5, c);
  lcd.setTextSize(1);
  lcd.setTextColor(c, TFT_BLACK);
  lcd.setTextDatum(x > x0 + WORLD_W - 40 ? middle_right : middle_left);
  lcd.drawString(tr("ISS"), x > x0 + WORLD_W - 40 ? x - 11 : x + 11, y - 7 < y0 + 4 ? y + 8 : y - 7);
  return true;
}

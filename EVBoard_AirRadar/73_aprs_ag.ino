// =====================================================================================================
// MODÜL: APRS ağı (APRS MENU > NETWORK)                                                  sürüm 5.29
// APRS paketlerinden çıkarılan ek bilgiler. Hepsi zaten bağlı olduğumuz APRS-IS akışından gelir.
//
//   PHG          : paketteki PHGphgd alanı (güç, anten yüksekliği, kazanç, yön). İstasyon sayfasında yazar,
//                  beklenen menzil hesaplanır; RF LINKS'te bağlantının bu menzilin kaç katı olduğu ve
//                  (katman açıkken) haritada kapsama dairesi.
//   FREQUENCIES  : yorumdaki "145.675MHz T088 -060" frekans bildirimi, adı frekans olan nesneler ve
//                  "QRV 145.500" gibi yazılar. Yakından uzağa listelenir.
//   BULLETINS    : BLNx adresli genel duyurular (son 16).
//   TELEMETRY    : T# paketleri ve PARM. / UNIT. / EQNS. tanımları; son değerler ve küçük çizgi grafiği.
//   DIGIPEATERS  : yol bilgisinden aktarıcı ve geçit istatistiği (saatlik paket, kaç istasyonu doğrudan
//                  duyduğu, en uzun bağlantı, son duyulma; bir saatten uzun susan SILENT), atlama dağılımı.
//   MY PACKETS   : kendi çağrı işaretimizden (her SSID) radyoyla çıkan paketlerin izlediği yol.
//   Harita       : hareketli istasyonun hız ve yönünden şu anki tahmini yeri; hava istasyonlarının sıcaklığı.
//
// Sınırlar: yalnızca radyodan girip bir geçidin APRS-IS'e aktardığı paketler yol bilgisi taşır (bu cihazın
// internetten gönderdikleri MY PACKETS'te görünmez). APRS-IS aynı paketin kopyalarını kendisi ayıkladığı
// için "kaç kopya geldi" sayılamaz. Konumsuz paketlerin (telemetri, bülten) gelmesi sunucunun süzgecine
// bağlıdır. PHG menzili kaba bir tahmindir (düz arazi).
//
// Ana dosyayla bağlantısı: axLine (aprsHandleLine), aprsNetPath (rfLinksLine), aprsXDrawMap (drawAprsScreen),
// aprsXStationRows / aprsXStationTap (SCR_STATION), drawAprsNet / aprsNetTap / aprsNetTick (SCR_APRS_NET),
// axPhgRangeKm (RF LINKS), aprsNetTileHint (APRS menüsü).
// =====================================================================================================

enum { AXV_HUB = 0, AXV_DIGI, AXV_MINE, AXV_FREQ, AXV_BLN, AXV_TLMLIST, AXV_TLM };
const int AX_INFO_MAX = 100, AX_DIGI_MAX = 48, AX_MINE_MAX = 8, AX_BLN_MAX = 16, AX_TLM_MAX = 12, AX_HIST = 24;
const int AX_ROWS = 17, AX_Y0 = 94, AX_DY = 17;

struct AxInfo {                                           // PHG ve frekans bilgisi (istasyon ya da nesne adına göre)
  char     name[10];
  uint8_t  phg[4];
  bool     hasPhg, dcs;
  uint32_t freqKHz;                                       // 0: yok
  int16_t  offKHz;                                        // kayma; 0: yok / bilinmiyor
  uint16_t toneD;                                         // CTCSS x10 ya da DCS kodu
  uint32_t unix;
};
struct AxDigi {                                           // aktarıcı / geçit
  char     name[10];
  uint32_t first, last, total;
  uint32_t tag[6];                                        // 10 dakikalık dilimler (unix / 600)
  uint16_t cnt[6];
  bool     digi, gate;
};
struct AxMine { uint32_t unix; uint8_t hops; char path[60]; };
struct AxBln  { uint32_t unix; char from[10]; char id[10]; char text[68]; };
struct AxTlm {
  char     name[10];
  uint32_t unix;
  uint16_t seq;
  uint8_t  n, hn;                                         // kanal sayısı, geçmişteki örnek sayısı
  bool     hasBits, hasEq;
  uint8_t  bits;
  float    a[5];
  char     parm[5][9], unit[5][7];
  float    eq[5][3];
  float    hist[5][AX_HIST];
};
struct AxStore {
  AxInfo info[AX_INFO_MAX];  int infoN;
  AxDigi digi[AX_DIGI_MAX];  int digiN;
  AxMine mine[AX_MINE_MAX];  int mineN;
  AxBln  bln[AX_BLN_MAX];    int blnN;
  AxTlm  tlm[AX_TLM_MAX];    int tlmN;
  uint32_t hopTag[6];
  uint16_t hop[6][4];                                     // 0 atlama (doğrudan geçide), 1, 2, 3+
};
static AxStore* ax = nullptr;                             // PSRAM'de, ilk kullanımda
static int   axView = AXV_HUB;
static int   axSel = -1;                                  // telemetri sayfasında seçili kayıt
static bool  axDirty = false;
static uint32_t axDrawMs = 0;
static int16_t axOrder[AX_INFO_MAX];
static int   axShown = 0;
static int   axTlmRow = -1;                               // istasyon sayfasındaki TELEMETRY satırı (dokunma için)
static int   screenBeforeTlm = 0;                         // telemetri sayfası nereden açıldı (BACK için)

static bool axAlloc() {
  if (ax != nullptr) return true;
  ax = (AxStore*)ps_malloc(sizeof(AxStore));
  if (ax == nullptr) return false;
  memset(ax, 0, sizeof(AxStore));
  return true;
}

static void axBase(const char* call, char* out, size_t cap) {      // SSID'siz, büyük harf
  size_t n = 0;
  for (const char* p = call; *p && *p != '-' && n < cap - 1; p++) out[n++] = (char)toupper((unsigned char)*p);
  out[n] = 0;
}

static int axInfoFind(const char* name, bool create) {
  if (!axAlloc()) return -1;
  int oldest = 0;
  for (int i = 0; i < ax->infoN; i++) {
    if (!strcmp(ax->info[i].name, name)) return i;
    if (ax->info[i].unix < ax->info[oldest].unix) oldest = i;
  }
  if (!create) return -1;
  const int at = ax->infoN < AX_INFO_MAX ? ax->infoN++ : oldest;
  memset(&ax->info[at], 0, sizeof(AxInfo));
  snprintf(ax->info[at].name, sizeof(ax->info[at].name), "%s", name);
  return at;
}

// ---------- PHG ----------
// Güç = p^2 W, yükseklik = 10 * 2^h ft, kazanç = g dB, yön = d * 45 derece (0: her yöne)
static int axPhgWatts(const uint8_t* p)  { return (int)p[0] * (int)p[0]; }
static float axPhgHeightM(const uint8_t* p) { return 10.0f * powf(2.0f, (float)p[1]) * 0.3048f; }
static float axPhgRange(const uint8_t* p) {                // km; APRS tanımındaki kaba menzil formülü
  const float hFt = 10.0f * powf(2.0f, (float)p[1]);
  const float gain = powf(10.0f, (float)p[2] / 10.0f);
  const float miles = sqrtf(2.0f * hFt * sqrtf(((float)axPhgWatts(p) / 10.0f) * (gain / 2.0f)));
  return miles * 1.609f;
}
// Bir istasyonun PHG'den beklenen menzili; bilinmiyorsa 0
static float axPhgRangeKm(const char* name) {
  if (ax == nullptr) return 0;
  const int i = axInfoFind(name, false);
  return (i >= 0 && ax->info[i].hasPhg) ? axPhgRange(ax->info[i].phg) : 0.0f;
}

// ---------- Frekans ----------
static const uint16_t AX_CTCSS[] = {670, 693, 719, 744, 770, 797, 825, 854, 885, 915, 948, 974, 1000, 1035, 1072, 1109, 1148, 1188, 1230, 1273, 1318, 1365,
                                    1413, 1462, 1514, 1567, 1622, 1679, 1738, 1799, 1862, 1928, 2035, 2065, 2107, 2181, 2257, 2291, 2336, 2418, 2503, 2541};

// s'de "ddd.ddd" biçiminde bir sayı başlıyorsa kHz olarak verir ve kaç karakter tuttuğunu yazar
static uint32_t axFreqAt(const char* s, int& used) {
  int i = 0, whole = 0, wd = 0;
  while (isdigit((unsigned char)s[i]) && wd < 4) { whole = whole * 10 + (s[i] - '0'); i++; wd++; }
  if (wd < 2 || s[i] != '.') return 0;
  i++;
  int frac = 0, fd = 0;
  while (isdigit((unsigned char)s[i]) && fd < 4) { if (fd < 3) frac = frac * 10 + (s[i] - '0'); i++; fd++; }
  if (fd < 1) return 0;
  for (int k = fd; k < 3; k++) frac *= 10;
  if (isdigit((unsigned char)s[i])) return 0;
  if (whole < 28 || whole > 1300) return 0;
  used = i;
  return (uint32_t)whole * 1000UL + (uint32_t)frac;
}

// Yazıdan frekans, ton ve kayma. byName: nesnenin adı frekanssa (ör. "145.675-R")
static bool axParseFreq(const char* name, const char* text, uint32_t& kHz, int& offKHz, int& toneD, bool& dcs) {
  kHz = 0; offKHz = 0; toneD = 0; dcs = false;
  int used = 0;
  const char* rest = text;
  uint32_t f = axFreqAt(text, used);                     // (1) standart: yorumun başında "FFF.FFFMHz"
  if (f) {
    const char* p = text + used;
    while (*p == ' ') p++;
    if (strncasecmp(p, "MHz", 3) == 0) { kHz = f; rest = p + 3; }
  }
  if (!kHz) {                                            // (2) nesne adı frekans
    f = axFreqAt(name, used);
    if (f) kHz = f;
  }
  if (!kHz) {                                            // (3) yazının içinde "QRV 145.500" ya da "145.500 MHz"
    for (const char* p = text; *p; p++) {
      if (strncasecmp(p, "QRV", 3) == 0) {
        const char* q = p + 3;
        int skip = 0;
        while (*q && !isdigit((unsigned char)*q) && skip < 6) { q++; skip++; }
        f = axFreqAt(q, used);
        if (f) { kHz = f; rest = q + used; break; }
      }
      if (isdigit((unsigned char)*p) && (p == text || !isdigit((unsigned char)p[-1]) )) {
        f = axFreqAt(p, used);
        if (f) {
          const char* q = p + used;
          while (*q == ' ') q++;
          if (strncasecmp(q, "MHz", 3) == 0) { kHz = f; rest = q + 3; break; }
        }
      }
    }
  }
  if (!kHz) return false;
  for (const char* p = rest; *p; p++) {                   // ton ve kayma: " T088", " D023", " +060", " -760"
    if (p != rest && p[-1] != ' ') continue;
    if ((p[0] == 'T' || p[0] == 't' || p[0] == 'C' || p[0] == 'c') && isdigit((unsigned char)p[1]) && isdigit((unsigned char)p[2]) && isdigit((unsigned char)p[3]) && !isdigit((unsigned char)p[4])) {
      const int n = (p[1] - '0') * 100 + (p[2] - '0') * 10 + (p[3] - '0');
      toneD = n * 10;
      for (size_t k = 0; k < sizeof(AX_CTCSS) / sizeof(AX_CTCSS[0]); k++) if (AX_CTCSS[k] / 10 == n) { toneD = AX_CTCSS[k]; break; }
    } else if ((p[0] == 'D' || p[0] == 'd') && isdigit((unsigned char)p[1]) && isdigit((unsigned char)p[2]) && isdigit((unsigned char)p[3]) && !isdigit((unsigned char)p[4])) {
      toneD = (p[1] - '0') * 100 + (p[2] - '0') * 10 + (p[3] - '0');
      dcs = true;
    } else if ((p[0] == '+' || p[0] == '-') && isdigit((unsigned char)p[1]) && isdigit((unsigned char)p[2]) && isdigit((unsigned char)p[3]) && !isdigit((unsigned char)p[4])) {
      offKHz = ((p[1] - '0') * 100 + (p[2] - '0') * 10 + (p[3] - '0')) * 10 * (p[0] == '-' ? -1 : 1);
    }
  }
  return true;
}

static void axFmtFreq(char* out, size_t cap, int i) {
  const AxInfo& f = ax->info[i];
  snprintf(out, cap, "%lu.%03lu", (unsigned long)(f.freqKHz / 1000), (unsigned long)(f.freqKHz % 1000));
  if (f.offKHz) appendf(out, cap, " %+.1f", f.offKHz / 1000.0f);
  if (f.toneD && f.dcs) appendf(out, cap, " D%03d", (int)f.toneD);
  else if (f.toneD)     appendf(out, cap, " T%d.%d", f.toneD / 10, f.toneD % 10);
}

// ---------- Telemetri ----------
static int axTlmFind(const char* name, bool create) {
  if (!axAlloc()) return -1;
  int oldest = 0;
  for (int i = 0; i < ax->tlmN; i++) {
    if (!strcmp(ax->tlm[i].name, name)) return i;
    if (ax->tlm[i].unix < ax->tlm[oldest].unix) oldest = i;
  }
  if (!create) return -1;
  const int at = ax->tlmN < AX_TLM_MAX ? ax->tlmN++ : oldest;
  memset(&ax->tlm[at], 0, sizeof(AxTlm));
  snprintf(ax->tlm[at].name, sizeof(ax->tlm[at].name), "%s", name);
  if (axSel == at) axSel = -1;
  return at;
}

// Ölçeklenmiş değer: EQNS varsa a*v^2 + b*v + c
static float axTlmValue(int t, int ch, float raw) {
  const AxTlm& m = ax->tlm[t];
  if (!m.hasEq) return raw;
  return m.eq[ch][0] * raw * raw + m.eq[ch][1] * raw + m.eq[ch][2];
}

// "T#005,199,000,255,073,123,01101001"
static void axTelemetry(const char* src, const char* p) {
  if (!isdigit((unsigned char)p[2])) return;              // (T#MIC gibi eski biçimler alınmaz)
  const int t = axTlmFind(src, true);
  if (t < 0) return;
  AxTlm& m = ax->tlm[t];
  p += 2;
  m.seq = (uint16_t)atoi(p);
  int n = 0;
  while (n < 5) {
    p = strchr(p, ',');
    if (!p) break;
    p++;
    if (!(isdigit((unsigned char)*p) || *p == '.' || *p == '-')) break;
    m.a[n++] = (float)atof(p);
  }
  if (n == 0) return;
  m.n = (uint8_t)n;
  m.hasBits = false;
  if (p && (p = strchr(p, ',')) != nullptr) {
    p++;
    int b = 0, k = 0;
    while (k < 8 && (p[k] == '0' || p[k] == '1')) { b = (b << 1) | (p[k] - '0'); k++; }
    if (k == 8) { m.bits = (uint8_t)b; m.hasBits = true; }
  }
  if (m.hn == AX_HIST) { for (int c = 0; c < 5; c++) memmove(&m.hist[c][0], &m.hist[c][1], sizeof(float) * (AX_HIST - 1)); m.hn--; }
  for (int c = 0; c < 5; c++) m.hist[c][m.hn] = c < n ? m.a[c] : 0.0f;
  m.hn++;
  m.unix = (uint32_t)time(nullptr);
  axDirty = true;
}

// Tanımlar: "PARM.Volt,Temp,...", "UNIT.V,C,...", "EQNS.a,b,c,a,b,c,..."
static void axTelemetryDef(const char* who, const char* text) {
  const int kind = strncmp(text, "PARM.", 5) == 0 ? 0 : strncmp(text, "UNIT.", 5) == 0 ? 1 : strncmp(text, "EQNS.", 5) == 0 ? 2 : -1;
  if (kind < 0) return;
  const int t = axTlmFind(who, true);
  if (t < 0) return;
  AxTlm& m = ax->tlm[t];
  const char* p = text + 5;
  if (kind == 2) {
    float v[15];
    int n = 0;
    while (n < 15 && *p) { v[n++] = (float)atof(p); p = strchr(p, ','); if (!p) break; p++; }
    if (n < 3) return;
    for (int c = 0; c < 5; c++) for (int k = 0; k < 3; k++) m.eq[c][k] = (c * 3 + k < n) ? v[c * 3 + k] : (k == 1 ? 1.0f : 0.0f);
    m.hasEq = true;
  } else {
    for (int c = 0; c < 5 && *p; c++) {
      const char* e = strchr(p, ',');
      const int len = e ? (int)(e - p) : (int)strlen(p);
      if (kind == 0) snprintf(m.parm[c], sizeof(m.parm[c]), "%.*s", len > 8 ? 8 : len, p);
      else           snprintf(m.unit[c], sizeof(m.unit[c]), "%.*s", len > 6 ? 6 : len, p);
      if (!e) break;
      p = e + 1;
    }
  }
  if (!m.unix) m.unix = 1;                                // (tanım geldi, ölçüm bekleniyor)
  axDirty = true;
}

// ---------- Bültenler ----------
// Bültenler dünyanın her yerinden gelir (g/BLN*). Tutulanlar: göndericisi haritamızın alanında olanlar
// (konumunu duyduklarımız) ya da çağrı işareti bizimkiyle aynı ülkeden olanlar.
static bool axBulletinWanted(const char* from) {
  if (stations != nullptr && aprsFindStation(from) >= 0) return true;
  char b1[12], b2[12], c1[10], c2[10];
  axBase(cfgCall, c1, sizeof(c1));
  axBase(from, c2, sizeof(c2));
  const char* mine = c1[0] ? pfxLookup(c1, b1, sizeof(b1)) : nullptr;
  const char* theirs = pfxLookup(c2, b2, sizeof(b2));
  return mine != nullptr && theirs != nullptr && !strcmp(mine, theirs);
}

static void axBulletin(const char* from, const char* id, const char* text) {
  if (!text[0] || !axBulletinWanted(from) || !axAlloc()) return;
  int at = -1, oldest = 0;
  for (int i = 0; i < ax->blnN; i++) {
    if (!strcmp(ax->bln[i].from, from) && !strcmp(ax->bln[i].id, id)) { at = i; break; }
    if (ax->bln[i].unix < ax->bln[oldest].unix) oldest = i;
  }
  if (at < 0) at = ax->blnN < AX_BLN_MAX ? ax->blnN++ : oldest;
  snprintf(ax->bln[at].from, sizeof(ax->bln[at].from), "%s", from);
  snprintf(ax->bln[at].id, sizeof(ax->bln[at].id), "%s", id);
  snprintf(ax->bln[at].text, sizeof(ax->bln[at].text), "%s", text);
  ax->bln[at].unix = (uint32_t)time(nullptr);
  axDirty = true;
}

// aprsHandleLine'dan, her paket satırı için. parsed: aprsParseLine bu satırı çözdü (aprsP dolu)
static void axLine(const char* line, bool parsed) {
  const char* gt = strchr(line, '>');
  const char* colon = strchr(line, ':');
  if (!gt || !colon || gt > colon || gt == line || gt - line > 9) return;
  const char* payload = colon + 1;
  if (payload[0] == '}') return;                          // başka ağdan aktarılmış paketler karıştırılmaz
  char src[10];
  snprintf(src, sizeof(src), "%.*s", (int)(gt - line), line);
  if (payload[0] == 'T' && payload[1] == '#') { axTelemetry(src, payload); return; }
  if (!parsed) return;
  if (aprsP.isMessage) {
    if (aprsP.isAck || aprsP.isRej) return;
    if (strncmp(aprsP.msgTo, "BLN", 3) == 0) axBulletin(src, aprsP.msgTo, aprsP.text);
    else axTelemetryDef(aprsP.msgTo, aprsP.text);
    return;
  }
  if (aprsP.killed) return;
  // PHG: yükün içinde "PHG" ve dört karakter
  const char* ph = strstr(payload, "PHG");
  if (ph && isdigit((unsigned char)ph[3]) && ph[4] >= '0' && ph[4] <= '9' && isdigit((unsigned char)ph[5]) && isdigit((unsigned char)ph[6])) {
    const int i = axInfoFind(aprsP.name, true);
    if (i >= 0) {
      for (int k = 0; k < 4; k++) ax->info[i].phg[k] = (uint8_t)(ph[3 + k] - '0');
      ax->info[i].hasPhg = true;
      ax->info[i].unix = (uint32_t)time(nullptr);
    }
  }
  uint32_t kHz; int off, tone; bool dcs;
  if (axParseFreq(aprsP.isObject ? aprsP.name : "", aprsP.text, kHz, off, tone, dcs)) {
    const int i = axInfoFind(aprsP.name, true);
    if (i >= 0) {
      if (ax->info[i].freqKHz != kHz) axDirty = true;
      ax->info[i].freqKHz = kHz; ax->info[i].offKHz = (int16_t)off; ax->info[i].toneD = (uint16_t)tone; ax->info[i].dcs = dcs;
      ax->info[i].unix = (uint32_t)time(nullptr);
    }
  }
}

// ---------- Yol istatistikleri (rfLinksLine'dan: zincir = kaynak, kullanılmış aktarıcılar, geçit) ----------
// local: kaynağın konumu biliniyor (haritamızın alanında). Dünyanın öbür ucundan gelen bültenlerin yolu
// istatistiğe katılmaz; kendi paketimiz her durumda kaydedilir.
static void aprsNetPath(char node[][10], int nodes, bool local) {
  if (nodes < 2 || !axAlloc()) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  char mine[10], who[10];
  axBase(cfgCall, mine, sizeof(mine));
  axBase(node[0], who, sizeof(who));
  const bool own = mine[0] && strlen(mine) >= 4 && !strcmp(mine, who);
  if (!local && !own) return;
  const uint32_t slot = unix / 600;
  const int si = (int)(slot % 6);
  const int hops = nodes - 2;
  if (local) {
    if (ax->hopTag[si] != slot) { ax->hopTag[si] = slot; memset(ax->hop[si], 0, sizeof(ax->hop[si])); }
    ax->hop[si][hops > 3 ? 3 : hops]++;
  }
  for (int i = 1; i < nodes && local; i++) {
    if (rfLinkAlias(node[i])) continue;
    int at = -1, oldest = 0;
    for (int k = 0; k < ax->digiN; k++) {
      if (!strcmp(ax->digi[k].name, node[i])) { at = k; break; }
      if (ax->digi[k].last < ax->digi[oldest].last) oldest = k;
    }
    if (at < 0) {
      at = ax->digiN < AX_DIGI_MAX ? ax->digiN++ : oldest;
      memset(&ax->digi[at], 0, sizeof(AxDigi));
      snprintf(ax->digi[at].name, sizeof(ax->digi[at].name), "%s", node[i]);
      ax->digi[at].first = unix;
    }
    AxDigi& d = ax->digi[at];
    if (d.tag[si] != slot) { d.tag[si] = slot; d.cnt[si] = 0; }
    if (d.cnt[si] < 65535) d.cnt[si]++;
    d.total++;
    d.last = unix;
    if (i == nodes - 1) d.gate = true; else d.digi = true;
  }
  // Kendi paketimiz (çağrı işaretimizin her SSID'si)
  if (own) {
    if (ax->mineN == AX_MINE_MAX) { memmove(&ax->mine[0], &ax->mine[1], sizeof(AxMine) * (AX_MINE_MAX - 1)); ax->mineN--; }
    AxMine& m = ax->mine[ax->mineN++];
    m.unix = unix;
    m.hops = (uint8_t)hops;
    m.path[0] = 0;
    for (int i = 0; i < nodes; i++) appendf(m.path, sizeof(m.path), i ? " > %s" : "%s", node[i]);
  }
  axDirty = true;
}

static int axDigiHour(int k, uint32_t unix) {             // son 60 dakikadaki paket sayısı
  int n = 0;
  const uint32_t slot = unix / 600;
  for (int s = 0; s < 6; s++) if (ax->digi[k].tag[s] + 6 > slot && ax->digi[k].tag[s] <= slot) n += ax->digi[k].cnt[s];
  return n;
}

static void axFmtAge(uint32_t t, char* out, size_t cap) {
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t s = unix > t ? unix - t : 0;
  if (s < 5940) snprintf(out, cap, "%lum", (unsigned long)(s / 60));
  else snprintf(out, cap, "%luh%02lu", (unsigned long)(s / 3600), (unsigned long)((s % 3600) / 60));
}

// APRS menüsündeki kutunun alt yazısı
static void aprsNetTileHint(char* out, size_t cap) {
  int farN, longest;
  const int n = rfLinksStats(farN, longest);
  if (n == 0) snprintf(out, cap, tr("links, digis, freqs"));
  else snprintf(out, cap, tr("%d links, max %u km"), n, (unsigned)rfl[longest].km);
}

// ---------- Harita eklemeleri (drawAprsScreen'den) ----------
static bool axMapXY(double lat, double lon, int& x, int& y) {
  const double world = 256.0 * (double)(1L << mapZoom);
  double fx = mapWorldX(lon, mapZoom) - (double)mapOriginX;
  if (fx < -world * 0.5) fx += world; else if (fx > world * 0.5) fx -= world;
  const double fy = mapWorldY(lat, mapZoom) - (double)mapOriginY;
  if (fabs(fx) > 3000 || fabs(fy) > 3000) return false;
  x = (int)lround(fx); y = (int)lround(fy);
  return true;
}

static void aprsXDrawMap() {
  if (stations == nullptr) return;
  const uint32_t now = millis();
  for (int i = 0; i < stationCount; i++) {
    const AprsStation& st = stations[i];
    int x, y;
    if (!axMapXY(st.lat, st.lon, x, y)) continue;
    // Kapsama dairesi (PHG): yalnızca RF LINKS katmanı açıkken
    if (rfLinksMap && ax != nullptr && !st.isObject) {
      const float km = axPhgRangeKm(st.name);
      if (km > 0) {
        const double mPerPx = 156543.03392 * cos(st.lat * DEG_TO_RAD) / (double)(1L << mapZoom);
        const int r = (int)lround(km * 1000.0 / mPerPx);
        if (r >= 6 && r < 700 && x > -r && x < 480 + r && y > -r && y < 480 + r) aprsFrame.drawCircle(x, y, r, uiRgb(0, 150, 170));
      }
    }
    if (x < 0 || x > 479 || y < 0 || y > 479) continue;
    // Hava istasyonu: sıcaklık (çağrı işareti yazıları açıkken)
    if (aprsLabels && st.hasWx && st.tempC > -900) {
      char t[12];
      snprintf(t, sizeof(t), "%dC", (int)lroundf(st.tempC));
      aprsFrame.setTextSize(1);
      aprsFrame.setTextDatum(top_center);
      aprsFrame.setTextColor(TFT_YELLOW, TFT_BLACK);
      aprsFrame.drawString(t, x, y + 11);
    }
    // Hareketli istasyon: hız ve yönden şu anki tahmini yer (yarım dakika - 10 dakika arası eski konumlar)
    const uint32_t age = (now - st.heardMs) / 1000;
    if (!st.isObject && st.speedKmh >= 5.0f && st.course >= 0 && age >= 30 && age <= 600) {
      const double dKm = st.speedKmh * (double)age / 3600.0;
      const double br = st.course * DEG_TO_RAD;
      const double la2 = st.lat + (dKm / 111.19) * cos(br);
      const double lo2 = st.lon + (dKm / (111.19 * cos(st.lat * DEG_TO_RAD))) * sin(br);
      int px, py;
      if (axMapXY(la2, lo2, px, py) && (abs(px - x) > 5 || abs(py - y) > 5)) {
        aprsFrame.drawLine(x, y, px, py, TFT_WHITE);
        aprsFrame.drawCircle(px, py, 4, TFT_WHITE);
        aprsFrame.drawCircle(px, py, 5, TFT_BLACK);
      }
    }
  }
}

// ---------- İstasyon sayfası: ek satırlar ----------
static int aprsXStationRows(int row) {
  axTlmRow = -1;
  if (ax == nullptr) return row;
  char v[48];
  const int i = axInfoFind(selStation.name, false);
  if (i >= 0 && ax->info[i].hasPhg && row < DET_ROWS) {
    const uint8_t* p = ax->info[i].phg;
    static const char* const DIR[9] = {"omni", "NE", "E", "SE", "S", "SW", "W", "NW", "N"};
    snprintf(v, sizeof(v), "%dW %dm %ddB %s ~%dkm", axPhgWatts(p), (int)lroundf(axPhgHeightM(p)), (int)p[2], DIR[p[3] > 8 ? 0 : p[3]], (int)lroundf(axPhgRange(p)));
    detailRow(row++, "PHG", v, TFT_CYAN);
  }
  if (i >= 0 && ax->info[i].freqKHz && row < DET_ROWS) {
    axFmtFreq(v, sizeof(v), i);
    appendf(v, sizeof(v), " MHz");
    detailRow(row++, "FREQUENCY", v, TFT_CYAN);
  }
  const int t = axTlmFind(selStation.name, false);
  if (t >= 0 && ax->tlm[t].n > 0 && row < DET_ROWS) {
    const AxTlm& m = ax->tlm[t];
    v[0] = 0;
    for (int c = 0; c < m.n && c < 2; c++) appendf(v, sizeof(v), "%s%s %.1f%s", c ? "  " : "", m.parm[c][0] ? m.parm[c] : (c ? "A2" : "A1"), axTlmValue(t, c, m.a[c]), m.unit[c]);
    v[23] = 0;
    appendf(v, sizeof(v), " >");
    axTlmRow = row;
    detailRow(row++, "TELEMETRY", v, TFT_CYAN);
  }
  return row;
}

// İstasyon sayfasında TELEMETRY satırına dokunuldu mu
static bool aprsXStationTap(int x, int y) {
  if (axTlmRow < 0 || ax == nullptr) return false;
  if (y < DET_ROW_Y0 + axTlmRow * DET_ROW_H - 4 || y >= DET_ROW_Y0 + (axTlmRow + 1) * DET_ROW_H - 4) return false;
  const int t = axTlmFind(selStation.name, false);
  if (t < 0) return false;
  axSel = t;
  axView = AXV_TLM;
  screenBeforeTlm = SCR_STATION;
  showScreen(SCR_APRS_NET);
  return true;
}

// ---------- Sayfalar ----------
static void axEmpty(const char* big, const char* l1, const char* l2) {
  big = tr(big); l1 = tr(l1); l2 = tr(l2);   // v5.60: language
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(big, 240, 150);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(l1, 240, 196);
  lcd.drawString(l2, 240, 210);
}

static const char* axListening() {
  return aprsState == APRS_ONLINE ? "LISTENING..." : WiFi.status() == WL_CONNECTED ? "CONNECTING TO APRS-IS..." : "NEEDS WIFI";
}

static void drawAxHub() {
  char h[32];
  const uint32_t unix = (uint32_t)time(nullptr);
  rfLinksTileHint(h, sizeof(h));
  tileBox(0, HAM_Y0, TI_LINK, tr("RF LINKS"), h, green, false);
  int act = 0, sil = 0;
  if (ax) for (int k = 0; k < ax->digiN; k++) { if (unix - ax->digi[k].last <= 3600) act++; else if (unix - ax->digi[k].last <= 86400 && ax->digi[k].total >= 5) sil++; }
  if (act + sil == 0) snprintf(h, sizeof(h), tr("relays and gates")); else if (sil) snprintf(h, sizeof(h), tr("%d active, %d silent"), act, sil); else snprintf(h, sizeof(h), tr("%d active"), act);
  tileBox(1, HAM_Y0, TI_VHF, tr("DIGIPEATERS"), h, sil ? (uint16_t)TFT_YELLOW : green, false);
  if (ax && ax->mineN) { char a[10]; axFmtAge(ax->mine[ax->mineN - 1].unix, a, sizeof(a)); snprintf(h, sizeof(h), tr("last %s ago, %d hop%s"), a, ax->mine[ax->mineN - 1].hops, trPl(ax->mine[ax->mineN - 1].hops)); }
  else snprintf(h, sizeof(h), tr("path of my packets"));
  tileBox(2, HAM_Y0, TI_CALL, tr("MY PACKETS"), h, green, false);
  int fn = 0;
  if (ax) for (int i = 0; i < ax->infoN; i++) if (ax->info[i].freqKHz) fn++;
  if (fn) snprintf(h, sizeof(h), tr("%d heard"), fn); else snprintf(h, sizeof(h), tr("repeaters, QRV"));
  tileBox(3, HAM_Y0, TI_WAVE, tr("FREQUENCIES"), h, green, false);
  if (ax && ax->blnN) snprintf(h, sizeof(h), tr("%d bulletin%s"), ax->blnN, trPl(ax->blnN)); else snprintf(h, sizeof(h), tr("announcements"));
  tileBox(4, HAM_Y0, TI_MAIL, tr("BULLETINS"), h, (ax && ax->blnN) ? (uint16_t)TFT_YELLOW : green, false);
  if (ax && ax->tlmN) snprintf(h, sizeof(h), tr("%d station%s"), ax->tlmN, trPl(ax->tlmN)); else snprintf(h, sizeof(h), tr("voltage, temperature"));
  tileBox(5, HAM_Y0, TI_LIST, tr("TELEMETRY"), h, green, false);
  { const bool fr = friendTileHint(h, sizeof(h)); char p[32]; const bool px = pxTileHint(p, sizeof(p));       // 5.49: FRIENDS ve PROXIMITY tek kutu
    tileBox(6, HAM_Y0, TI_SOUND, tr("ALERTS"), (px && !fr) ? p : h, (fr || px) ? (uint16_t)TFT_CYAN : green, false); }   // (74_arkadas.ino, 77_yakinlik.ino)
  tileBox(7, HAM_Y0, -1, "", "", green, false);
}

static void drawAxDigi() {
  char buf[112], a[12];
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t slot = unix / 600;
  long hop[4] = {0, 0, 0, 0}, tot = 0;
  if (ax) for (int s = 0; s < 6; s++) if (ax->hopTag[s] + 6 > slot && ax->hopTag[s] <= slot) for (int k = 0; k < 4; k++) { hop[k] += ax->hop[s][k]; tot += ax->hop[s][k]; }
  // Gösterilecekler: son 24 saatte duyulanlar; saatlik paket sayısına göre, susanlar sonda
  axShown = 0;
  if (ax) for (int k = 0; k < ax->digiN; k++) {
    if (unix - ax->digi[k].last > 86400) continue;
    const int hk = axDigiHour(k, unix);
    int j = axShown++;
    while (j > 0 && axDigiHour(axOrder[j - 1], unix) < hk) { axOrder[j] = axOrder[j - 1]; j--; }
    axOrder[j] = (int16_t)k;
  }
  if (axShown == 0) { axEmpty(axListening(), "Stations that relay APRS packets (digipeaters) and pass them to the internet (gates)", "are listed here with what they carried in the last hour."); return; }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (tot > 0) snprintf(buf, sizeof(buf), tr("last hour: %ld radio packets - no relay %ld%%, 1 relay %ld%%, 2: %ld%%, 3+: %ld%%"), tot, hop[0] * 100 / tot, hop[1] * 100 / tot, hop[2] * 100 / tot, hop[3] * 100 / tot);
  else snprintf(buf, sizeof(buf), tr("no packets by radio in the last hour"));
  lcd.drawString(buf, 240, 46);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("HEARS: stations it received directly. Tap a row for its links."), 240, 60);
  lcd.setTextDatum(top_left);
  lcd.drawString(tr("STATION    ROLE        HEARS   PKTS/h   LONGEST    LAST HEARD"), 20, 78);
  for (int r = 0; r < AX_ROWS && r < axShown; r++) {
    const AxDigi& d = ax->digi[axOrder[r]];
    const int y = AX_Y0 + r * AX_DY;
    int hears = 0, longest = 0;
    for (int i = 0; i < rflCount; i++) if (rfLinkLive(rfl[i].unix, unix) && !strcmp(rfl[i].b, d.name)) { hears++; if (rfl[i].km > longest) longest = rfl[i].km; }
    const bool silent = unix - d.last > 3600;
    axFmtAge(d.last, a, sizeof(a));
    lcd.setTextColor(silent ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%-9s  %-10s  %5d   %6d   ", d.name, d.digi && d.gate ? "digi+gate" : d.gate ? "gate" : "digipeater", hears, axDigiHour(axOrder[r], unix));
    if (longest) appendf(buf, sizeof(buf), "%4d km", longest); else appendf(buf, sizeof(buf), "      -");
    appendf(buf, sizeof(buf), tr("    %s%s ago"), silent ? tr("SILENT ") : "", a);
    lcd.drawTablo(buf, 20, y);
  }
}

static void drawAxMine() {
  char buf[112], a[12];
  char mine[10];
  axBase(cfgCall, mine, sizeof(mine));
  if (strlen(mine) < 4) { axEmpty("NO CALL SIGN", "Set your call sign in APRS SETTINGS.", "Packets sent by radio under any SSID of it are followed here."); return; }
  const int top = siteData ? siteDrawHeard() : 50;        // SITE DATA açıksa üstte bizi duyanlar (81_site.ino)
  if (siteData && (ax == nullptr || ax->mineN == 0)) {
    lcd.setTextDatum(top_center);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("no live radio packet from %s (any SSID) seen yet"), mine);
    lcd.drawString(buf, 240, top + 20);
    return;
  }
  if (ax == nullptr || ax->mineN == 0) {
    snprintf(buf, sizeof(buf), tr("When a packet from %s (any SSID) is sent by RADIO and a gate passes it"), mine);
    axEmpty(axListening(), buf, "to APRS-IS, its path shows here. What this device sends over the internet does not.");
    return;
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("paths of radio packets from %s (newest first): sender > relays > gate"), mine);
  lcd.drawString(buf, 240, top);
  lcd.setTextDatum(top_left);
  for (int r = 0; r < ax->mineN; r++) {
    const AxMine& m = ax->mine[ax->mineN - 1 - r];
    const int y = top + 26 + r * 38;
    if (y > 372) break;
    axFmtAge(m.unix, a, sizeof(a));
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("%s ago   %d relay%s"), a, m.hops, trPl(m.hops));
    lcd.drawString(buf, 20, y);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString(m.path, 20, y + 14);
  }
}

static void drawAxFreq() {
  char buf[112], f[32], a[12], d[16];
  axShown = 0;
  float dist[AX_INFO_MAX];
  if (ax) for (int i = 0; i < ax->infoN; i++) {
    if (!ax->info[i].freqKHz) continue;
    const int si = stations ? aprsFindStation(ax->info[i].name) : -1;
    dist[i] = si >= 0 ? distanceKm(homeLat, homeLon, stations[si].lat, stations[si].lon) : 99999.0f;
    int j = axShown++;
    while (j > 0 && dist[axOrder[j - 1]] > dist[i]) { axOrder[j] = axOrder[j - 1]; j--; }
    axOrder[j] = (int16_t)i;
  }
  if (axShown == 0) { axEmpty(axListening(), "Repeaters and stations that announce a frequency in their APRS packet", "(\"145.675MHz T088 -060\", an object named after a frequency, or \"QRV 145.500\")."); return; }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("%d frequencies announced on APRS, nearest first. Tap a row for the station."), axShown);
  lcd.drawString(buf, 240, 50);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("NAME       FREQUENCY  SHIFT  TONE        DISTANCE   BEARING    HEARD"), 20, 78);
  for (int r = 0; r < AX_ROWS && r < axShown; r++) {
    const int i = axOrder[r];
    const int y = AX_Y0 + r * AX_DY;
    axFmtFreq(f, sizeof(f), i);
    axFmtAge(ax->info[i].unix, a, sizeof(a));
    const int si = stations ? aprsFindStation(ax->info[i].name) : -1;
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%-9s  %-28s", ax->info[i].name, f);
    lcd.drawTablo(buf, 20, y);
    lcd.setTextColor(green, TFT_BLACK);
    if (si >= 0) {
      fmtDistance(d, sizeof(d), dist[i]);
      const int brg = (int)lroundf(bearingDeg(homeLat, homeLon, stations[si].lat, stations[si].lon)) % 360;
      snprintf(buf, sizeof(buf), "%8s   %3d %-3s", d, brg, compass16(brg));
      lcd.drawTablo(buf, 262, y);
    }
    lcd.setTextDatum(top_right);
    lcd.drawString(a, 452, y);
    lcd.setTextDatum(top_left);
  }
}

static void drawAxBln() {
  char buf[112], a[12];
  if (ax == nullptr || ax->blnN == 0) { axEmpty(axListening(), "Bulletins are short announcements addressed to everyone (BLN0 - BLN9, BLNA - BLNZ).", "Shown: those from stations on your map or from your own country (by call sign)."); return; }
  int ord[AX_BLN_MAX], n = 0;
  for (int i = 0; i < ax->blnN; i++) { int j = n++; while (j > 0 && ax->bln[ord[j - 1]].unix < ax->bln[i].unix) { ord[j] = ord[j - 1]; j--; } ord[j] = i; }
  lcd.setTextSize(1);
  for (int r = 0; r < n && r < 8; r++) {
    const AxBln& b = ax->bln[ord[r]];
    const int y = 50 + r * 43;
    axFmtAge(b.unix, a, sizeof(a));
    lcd.setTextDatum(top_left);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("%s  from %s"), b.id, b.from);
    lcd.drawString(buf, 20, y);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("%s ago"), a);
    lcd.drawString(buf, 460, y);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    int cut = (int)strlen(b.text);                        // ilk satır büyük yazı (36 karakter); sözcük ortasından bölünmez
    if (cut > 36) { cut = 36; while (cut > 20 && b.text[cut] != ' ') cut--; if (b.text[cut] != ' ') cut = 36; }
    snprintf(buf, sizeof(buf), "%.*s", cut, b.text);
    lcd.drawString(buf, 20, y + 11);
    lcd.setTextSize(1);
    if (b.text[cut]) { snprintf(buf, sizeof(buf), "%.60s", b.text + cut + (b.text[cut] == ' ' ? 1 : 0)); lcd.drawString(buf, 20, y + 30); }
  }
}

static void drawAxTlmList() {
  char buf[112], a[12];
  if (ax == nullptr || ax->tlmN == 0) { axEmpty(axListening(), "Some stations send measurements (battery voltage, temperature, ...) as telemetry.", "Stations heard sending it are listed here."); return; }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("stations sending telemetry. Tap a row for all channels and their history."), 240, 50);
  lcd.setTextDatum(top_left);
  for (int r = 0; r < ax->tlmN && r < AX_ROWS; r++) {
    const AxTlm& m = ax->tlm[r];
    const int y = 76 + r * 24;
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString(m.name, 20, y);
    buf[0] = 0;
    for (int c = 0; c < m.n && c < 2; c++) appendf(buf, sizeof(buf), "%s%.1f%s", c ? " " : "", axTlmValue(r, c, m.a[c]), m.unit[c]);
    buf[18] = 0;
    lcd.setTextColor(m.n ? (uint16_t)TFT_CYAN : greenDim, TFT_BLACK);
    lcd.drawString(m.n ? buf : tr("(waiting)"), 142, y);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(greenDim, TFT_BLACK);
    if (m.unix > 1) { axFmtAge(m.unix, a, sizeof(a)); snprintf(buf, sizeof(buf), tr("%s ago"), a); lcd.drawString(buf, 460, y + 4); }
    lcd.setTextDatum(top_left);
  }
}

static void drawAxTlm() {
  char buf[64], a[12];
  if (ax == nullptr || axSel < 0 || axSel >= ax->tlmN) { axEmpty("NO TELEMETRY", "", ""); return; }
  const AxTlm& m = ax->tlm[axSel];
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(green, TFT_BLACK);
  if (m.unix > 1) { axFmtAge(m.unix, a, sizeof(a)); snprintf(buf, sizeof(buf), tr("packet #%u, %s ago - %s"), (unsigned)m.seq, a, m.hasEq ? tr("scaled with the station's own formula") : tr("raw values (the station has not sent its scaling yet)")); }
  else snprintf(buf, sizeof(buf), tr("names received, waiting for the first measurement"));
  lcd.drawString(buf, 240, 50);
  for (int c = 0; c < 5; c++) {
    const int y = 72 + c * 56;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%d  %s", c + 1, m.parm[c][0] ? m.parm[c] : tr("(no name)"));
    lcd.drawString(buf, 20, y);
    uiKutu(230, y, 230, 48, 0, greenDark);
    if (c >= m.n) continue;
    lcd.setTextSize(3);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.1f", axTlmValue(axSel, c, m.a[c]));
    lcd.drawString(buf, 20, y + 14);
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(m.unit[c], 26 + (int)strlen(buf) * 18, y + 22);
    // Çizgi grafiği: son örnekler (en çok 24)
    float lo = 1e30f, hi = -1e30f;
    for (int k = 0; k < m.hn; k++) { const float v = axTlmValue(axSel, c, m.hist[c][k]); if (v < lo) lo = v; if (v > hi) hi = v; }
    if (m.hn < 2) continue;
    if (hi - lo < 1e-6f) { hi += 1.0f; lo -= 1.0f; }
    int px = 0, py = 0;
    for (int k = 0; k < m.hn; k++) {
      const float v = axTlmValue(axSel, c, m.hist[c][k]);
      const int x = 236 + k * 218 / (AX_HIST - 1), yy = y + 43 - (int)lroundf((v - lo) / (hi - lo) * 38.0f);
      if (k) lcd.drawLine(px, py, x, yy, TFT_CYAN);
      px = x; py = yy;
    }
  }
  if (m.hasBits) {
    lcd.setTextSize(1);
    lcd.setTextDatum(top_center);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), "switches: %d%d%d%d%d%d%d%d", (m.bits >> 7) & 1, (m.bits >> 6) & 1, (m.bits >> 5) & 1, (m.bits >> 4) & 1, (m.bits >> 3) & 1, (m.bits >> 2) & 1, (m.bits >> 1) & 1, m.bits & 1);
    lcd.drawString(buf, 240, 354);
  }
}

static void drawAprsNetBody() {
  lcd.fillRect(MARGIN + 1, 44, 468, 356, TFT_BLACK);
  switch (axView) {
    case AXV_HUB:     drawAxHub();     break;
    case AXV_DIGI:    drawAxDigi();    break;
    case AXV_MINE:    drawAxMine();    break;
    case AXV_FREQ:    drawAxFreq();    break;
    case AXV_BLN:     drawAxBln();     break;
    case AXV_TLMLIST: drawAxTlmList(); break;
    default:          drawAxTlm();     break;
  }
  axDirty = false;
  axDrawMs = millis();
}

static void drawAprsNet() {
  char t[32];
  switch (axView) {
    case AXV_HUB:     snprintf(t, sizeof(t), tr("APRS NETWORK")); break;
    case AXV_DIGI:    snprintf(t, sizeof(t), tr("DIGIPEATERS AND GATES")); break;
    case AXV_MINE:    snprintf(t, sizeof(t), tr("MY PACKETS")); break;
    case AXV_FREQ:    snprintf(t, sizeof(t), tr("APRS FREQUENCIES")); break;
    case AXV_BLN:     snprintf(t, sizeof(t), tr("BULLETINS")); break;
    case AXV_TLMLIST: snprintf(t, sizeof(t), tr("TELEMETRY")); break;
    default:          snprintf(t, sizeof(t), tr("%s TELEMETRY"), (ax && axSel >= 0 && axSel < ax->tlmN) ? ax->tlm[axSel].name : ""); break;
  }
  uiTitle(t);
  drawAprsNetBody();
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

// Saniyede bir: yeni veri geldiyse (en çok 4 saniyede bir) ya da yarım dakikada bir yenile
static void aprsNetTick() {
  const uint32_t now = millis();
  if ((axDirty && now - axDrawMs >= 4000UL) || now - axDrawMs >= 30000UL) drawAprsNetBody();
}

// site cevabı geldi (81_site.ino)
static void siteHeardRedraw() {
  if (screen == SCR_APRS_NET && axView == AXV_MINE) drawAprsNetBody();
}

static void aprsNetOpen() {
  axView = AXV_HUB;
  showScreen(SCR_APRS_NET);
}

static void aprsNetTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) {
    if (axView == AXV_HUB) { if (appMode == MODE_APRS) showScreen(SCR_MENU); else showScreen(SCR_PROP_MENU); }
    else if (axView == AXV_TLM && screenBeforeTlm == SCR_STATION) { axView = AXV_HUB; showScreen(SCR_STATION); }
    else { axView = axView == AXV_TLM ? (int)AXV_TLMLIST : (int)AXV_HUB; showScreen(SCR_APRS_NET); }
    return;
  }
  if (axView == AXV_HUB) {
    switch (tileAt(x, y, HAM_Y0, 7)) {
      case 0: showScreen(SCR_RF_LINKS); return;
      case 1: axView = AXV_DIGI; break;
      case 2: axView = AXV_MINE; siteHeardOpen(); break;
      case 3: axView = AXV_FREQ; break;
      case 4: axView = AXV_BLN; break;
      case 5: axView = AXV_TLMLIST; break;
      case 6: showScreen(SCR_APRS_FRIENDS); return;     // arkadaş uyarısı (74_arkadas.ino)
      default: return;
    }
    showScreen(SCR_APRS_NET);
  } else if (axView == AXV_DIGI && y >= AX_Y0 - 2 && y < AX_Y0 + AX_ROWS * AX_DY) {
    const int r = (y - (AX_Y0 - 2)) / AX_DY;
    if (ax == nullptr || r >= axShown) return;
    snprintf(rflFilter, sizeof(rflFilter), "%s", ax->digi[axOrder[r]].name);
    rflPage = 0;
    showScreen(SCR_RF_LINKS);
  } else if (axView == AXV_FREQ && y >= AX_Y0 - 2 && y < AX_Y0 + AX_ROWS * AX_DY) {
    const int r = (y - (AX_Y0 - 2)) / AX_DY;
    if (ax == nullptr || r >= axShown || stations == nullptr) return;
    const int si = aprsFindStation(ax->info[axOrder[r]].name);
    if (si < 0) return;
    selStation = stations[si];
    stationFromList = false;
    showScreen(SCR_STATION);
  } else if (axView == AXV_TLMLIST && y >= 72) {
    const int r = (y - 72) / 24;
    if (ax == nullptr || r >= ax->tlmN) return;
    axSel = r;
    axView = AXV_TLM;
    screenBeforeTlm = SCR_APRS_NET;
    showScreen(SCR_APRS_NET);
  }
}

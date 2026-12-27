// 69_dx_yeni_ulke.ino - DX CLUSTER: defterime göre "yeni ülke" ve "bu bantta yeni" işareti (v5.35)
//
// Yeni bir veri kaynağı yoktur. Spotun ülkesi cihazdaki önek tablosundan (PFX[], HAM RADIO > PREFIX ile aynı tablo)
// bulunur; görüşülen ülkeler cihazın kendi defterinden (LOGBOOK, qsoLog[]) sayılır. LOGBOOK > STATS'taki
// "countries" sayısıyla aynı kuraldır. Bu, DXCC varlık listesinin tamamı DEĞİLDİR: tabloda ayrı satırı olmayan
// bölgeler bağlı oldukları ülkeyle birlikte sayılır. QRZ / LoTW / Club Log hesabı istenmez, onay (QSL) durumu bilinmez.
//
// Hesap: defter değiştiğinde (imza) tablonun her satırı için "hangi bantlarda görüşüldü" bit maskesi bir kez kurulur;
// satır çizerken yalnızca maskeye bakılır. Aynı ülke adını taşıyan satırlar (ör. TA-TC ve YM) tek ülke sayılır.

static uint32_t* dxnMask = nullptr;                     // bit 0..20: QSO_BANDS[] sırası; bit 31: herhangi bir bantta görüşüldü
static int16_t* dxnCanon = nullptr;                    // aynı ülke adını taşıyan ilk satır
static bool     dxnCanonOk = false, dxnBuilt = false;
static uint32_t dxnSig = 0;                             // maskenin kurulduğu defterin imzası
static int      dxnCountries = 0;                       // defterde, tabloda bulunan ülke sayısı

// Defterin imzası (FNV-1a): kayıt sayısı, çağrı işaretleri ve frekanslar. Ekleme, silme, düzeltme ve içe aktarma değiştirir.
static uint32_t dxnSignature() {
  uint32_t h = 2166136261UL ^ (uint32_t)qsoCount;
  if (qsoLog == nullptr) return h;
  for (int i = 0; i < qsoCount; i++) {
    for (const char* p = qsoLog[i].call; *p; p++) h = (h ^ (uint8_t)*p) * 16777619UL;
    h = (h ^ qsoLog[i].freqHz) * 16777619UL;
  }
  return h;
}

// Defter değiştiyse görüşülen ülke / bant maskesini yeniden kurar (DX CLUSTER listesi her çizilişte çağırır; değişmediyse hemen döner)
static void dxnRefresh() {
  qsoLoad();
  const uint32_t sig = dxnSignature();
  if (dxnBuilt && sig == dxnSig) return;
  if (!dxnCanonOk) {
    for (int i = 0; i < PFX_COUNT; i++) {
      int c = i;
      for (int j = 0; j < i; j++) {
        if (!strcmp(PFX[j].name, PFX[i].name)) { c = j; break; }
      }
      dxnCanon[i] = (int16_t)c;
    }
    dxnCanonOk = true;
  }
  memset(dxnMask, 0, (sizeof(uint32_t) * (PFX_COUNT)));
  dxnCountries = 0;
  for (int i = 0; qsoLog != nullptr && i < qsoCount; i++) {
    const int r = pfxIndex(qsoLog[i].call);
    if (r < 0) continue;                                  // tabloda yok: sayılamaz
    const int c = dxnCanon[r];
    if (!dxnMask[c]) dxnCountries++;
    const int b = qsoBandIdx(qsoLog[i].freqHz);
    dxnMask[c] |= 0x80000000UL | (b >= 0 && b < 31 ? (1UL << b) : 0UL);
  }
  dxnSig = sig;
  dxnBuilt = true;
}

// Spotun defterime göre durumu: DXN_NONE (bilinmiyor: defter boş ya da ülke tabloda yok), DXN_WORKED,
// DXN_NEW_BAND (ülke defterde var ama bu bantta yok), DXN_NEW_CTY (ülke defterde hiç yok)
static int dxnState(const char* call, uint64_t hz) {
  if (!dxnBuilt || qsoCount <= 0) return DXN_NONE;
  const int r = pfxIndex(call);
  if (r < 0) return DXN_NONE;
  const uint32_t m = dxnMask[dxnCanon[r]];
  if (!m) return DXN_NEW_CTY;
  const int b = hz <= 0xFFFFFFFFULL ? qsoBandIdx((uint32_t)hz) : -1;
  if (b < 0 || b >= 31) return DXN_WORKED;                // amatör bandı dışında / tabloda olmayan bant: bant karşılaştırılmaz
  return (m & (1UL << b)) ? DXN_WORKED : DXN_NEW_BAND;
}

// Yeni ülke: eflatun; bu bantta yeni: açık mavi (WATCH altın sarısı ve RBN yeşilinden ayrı dursun diye)
static uint16_t dxnColor(int st) {
  if (st == DXN_NEW_CTY) return uiRgb(255, 110, 255);
  if (st == DXN_NEW_BAND) return uiRgb(90, 215, 255);
  return TFT_WHITE;
}

// Bu çağrı işaretiyle defterdeki görüşme sayısı
static int dxnCallCount(const char* call) {
  int n = 0;
  for (int i = 0; qsoLog != nullptr && i < qsoCount; i++) {
    if (!strcasecmp(qsoLog[i].call, call)) n++;
  }
  return n;
}

// DX SPOT sayfasındaki açıklama satırı; yazacak bir şey yoksa false
static bool dxnSpotLine(int st, const char* call, uint64_t hz, char* out, size_t n) {
  out[0] = 0;
  if (st == DXN_NONE) return false;
  const char* cty = pfxLookup(call, nullptr, 0);
  const char* band = hz <= 0xFFFFFFFFULL ? qsoBand((uint32_t)hz) : nullptr;
  const int calls = dxnCallCount(call);
  if (st == DXN_NEW_CTY)       snprintf(out, n, tr("NEW COUNTRY: no QSO with %.26s in your LOGBOOK"), cty ? cty : "it");
  else if (st == DXN_NEW_BAND) snprintf(out, n, tr("NEW BAND: %.26s is in your LOGBOOK, but not on %s"), cty ? cty : "it", band ? band : tr("this band"));
  else if (calls > 0)          snprintf(out, n, tr("%.12s is already in your LOGBOOK (%d QSO)"), call, calls);
  else if (band)               snprintf(out, n, "%.26s on %s is already in your LOGBOOK", cty ? cty : "it", band);
  else                         snprintf(out, n, tr("%.26s is already in your LOGBOOK"), cty ? cty : "it");
  return true;
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_69_dx_yeni_ulke() {
  dxnMask = (uint32_t*)memTab((sizeof(uint32_t) * (PFX_COUNT)));
  dxnCanon = (int16_t*)memTab((sizeof(int16_t) * (PFX_COUNT)));
}
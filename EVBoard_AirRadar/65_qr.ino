// 65_qr.ino - küçük bir QR kod üretici (v5.40): telefonla okutulacak kısa adresler için
//
// Yalnızca sürüm 3 (29 x 29 modül), hata düzeltme düzeyi L, bayt kipi, tek blok: en çok QR_MAX_TEXT (53) bayt.
// Maske deseni sabittir (0: satır + sütun çift); geçerli bir QR kod için yeterlidir (okuyucular her maskeyi çözer).
// qrMake() matrisi kurar, qrDraw() ekrana beyaz zemin üzerine çizer (çevresinde 4 modül boşlukla).

const int QR_SIZE = 29, QR_DATA_CW = 55, QR_EC_CW = 15, QR_MAX_TEXT = 53;
static uint8_t (*qrMod)[QR_SIZE] = nullptr;                 // 1: koyu
static uint8_t (*qrFn)[QR_SIZE] = nullptr;                  // 1: işlev modülü (veri yazılmaz, maskelenmez)

static void qrSetFn(int x, int y, bool dark) {
  if (x < 0 || y < 0 || x >= QR_SIZE || y >= QR_SIZE) return;
  qrMod[y][x] = dark ? 1 : 0;
  qrFn[y][x] = 1;
}

static void qrFinder(int cx, int cy) {
  for (int dy = -4; dy <= 4; dy++) {
    for (int dx = -4; dx <= 4; dx++) {
      const int d = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
      qrSetFn(cx + dx, cy + dy, d != 2 && d != 4);
    }
  }
}

static uint8_t qrGfMul(uint8_t a, uint8_t b) {
  int z = 0;
  for (int i = 7; i >= 0; i--) {
    z = (z << 1) ^ ((z >> 7) * 0x11D);
    z ^= ((b >> i) & 1) * a;
  }
  return (uint8_t)z;
}

// Metni QR koda çevirir (qrMod[][]). false: metin uzun
static bool qrMake(const char* text) {
  const size_t n = strlen(text);
  if (n == 0 || n > (size_t)QR_MAX_TEXT) return false;
  uint8_t cw[QR_DATA_CW + QR_EC_CW];
  memset(cw, 0, sizeof(cw));
  int bit = 0;                                          // veri: kip (0100), uzunluk (8 bit), baytlar, bitiş, dolgu
  for (int i = 3; i >= 0; i--, bit++) if ((0x4 >> i) & 1) cw[bit >> 3] |= (uint8_t)(0x80 >> (bit & 7));
  for (int i = 7; i >= 0; i--, bit++) if ((n >> i) & 1) cw[bit >> 3] |= (uint8_t)(0x80 >> (bit & 7));
  for (size_t k = 0; k < n; k++) {
    for (int i = 7; i >= 0; i--, bit++) if (((uint8_t)text[k] >> i) & 1) cw[bit >> 3] |= (uint8_t)(0x80 >> (bit & 7));
  }
  bit += 4;                                             // bitiş işareti (0000); sığmıyorsa kalan kadar
  if (bit > QR_DATA_CW * 8) bit = QR_DATA_CW * 8;
  int used = (bit + 7) / 8;
  for (int pad = 0; used < QR_DATA_CW; used++, pad ^= 1) cw[used] = pad ? 0x11 : 0xEC;
  uint8_t gen[QR_EC_CW];                                // Reed-Solomon üreteç çokterimi (kökler a^0 .. a^14)
  memset(gen, 0, sizeof(gen));
  gen[QR_EC_CW - 1] = 1;
  uint8_t root = 1;
  for (int i = 0; i < QR_EC_CW; i++) {
    for (int j = 0; j < QR_EC_CW; j++) {
      gen[j] = qrGfMul(gen[j], root);
      if (j + 1 < QR_EC_CW) gen[j] ^= gen[j + 1];
    }
    root = qrGfMul(root, 0x02);
  }
  uint8_t* ec = cw + QR_DATA_CW;
  for (int i = 0; i < QR_DATA_CW; i++) {
    const uint8_t f = cw[i] ^ ec[0];
    memmove(ec, ec + 1, QR_EC_CW - 1);
    ec[QR_EC_CW - 1] = 0;
    for (int j = 0; j < QR_EC_CW; j++) ec[j] ^= qrGfMul(gen[j], f);
  }
  memset(qrMod, 0, (sizeof(uint8_t) * (QR_SIZE) * (QR_SIZE)));
  memset(qrFn, 0, (sizeof(uint8_t) * (QR_SIZE) * (QR_SIZE)));
  for (int i = 0; i < QR_SIZE; i++) {                   // zamanlama çizgileri
    qrSetFn(6, i, i % 2 == 0);
    qrSetFn(i, 6, i % 2 == 0);
  }
  qrFinder(3, 3);
  qrFinder(QR_SIZE - 4, 3);
  qrFinder(3, QR_SIZE - 4);
  for (int dy = -2; dy <= 2; dy++) {                    // hizalama deseni (22, 22)
    for (int dx = -2; dx <= 2; dx++) qrSetFn(22 + dx, 22 + dy, (abs(dx) > abs(dy) ? abs(dx) : abs(dy)) != 1);
  }
  int fmt = 1 << 3;                                     // biçim bilgisi: düzey L (01), maske 0
  int rem = fmt;
  for (int i = 0; i < 10; i++) rem = (rem << 1) ^ ((rem >> 9) * 0x537);
  fmt = ((fmt << 10) | rem) ^ 0x5412;
  for (int i = 0; i <= 5; i++) qrSetFn(8, i, (fmt >> i) & 1);
  qrSetFn(8, 7, (fmt >> 6) & 1);
  qrSetFn(8, 8, (fmt >> 7) & 1);
  qrSetFn(7, 8, (fmt >> 8) & 1);
  for (int i = 9; i < 15; i++) qrSetFn(14 - i, 8, (fmt >> i) & 1);
  for (int i = 0; i < 8; i++) qrSetFn(QR_SIZE - 1 - i, 8, (fmt >> i) & 1);
  for (int i = 8; i < 15; i++) qrSetFn(8, QR_SIZE - 15 + i, (fmt >> i) & 1);
  qrSetFn(8, QR_SIZE - 8, true);                        // her zaman koyu modül
  int idx = 0;                                          // veri ve düzeltme baytları: sağ alttan yukarı aşağı zikzak
  for (int right = QR_SIZE - 1; right >= 1; right -= 2) {
    if (right == 6) right = 5;
    for (int vert = 0; vert < QR_SIZE; vert++) {
      for (int j = 0; j < 2; j++) {
        const int x = right - j;
        const bool upward = ((right + 1) & 2) == 0;
        const int y = upward ? QR_SIZE - 1 - vert : vert;
        if (qrFn[y][x]) continue;
        bool dark = false;
        if (idx < (QR_DATA_CW + QR_EC_CW) * 8) dark = (cw[idx >> 3] >> (7 - (idx & 7))) & 1;
        idx++;
        if ((x + y) % 2 == 0) dark = !dark;             // maske 0
        qrMod[y][x] = dark ? 1 : 0;
      }
    }
  }
  return true;
}

// Son kurulan kodu (x, y) sol üst köşesinden, modül başına scale piksel ve 4 modül beyaz çerçeveyle çizer
static void qrDraw(int x, int y, int scale) {
  const int total = (QR_SIZE + 8) * scale;
  lcd.fillRect(x, y, total, total, TFT_WHITE);
  for (int r = 0; r < QR_SIZE; r++) {
    for (int c = 0; c < QR_SIZE; c++) {
      if (qrMod[r][c]) lcd.fillRect(x + (c + 4) * scale, y + (r + 4) * scale, scale, scale, TFT_BLACK);
    }
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_65_qr() {
  qrMod = (uint8_t (*)[QR_SIZE])memTab((sizeof(uint8_t) * (QR_SIZE) * (QR_SIZE)));
  qrFn = (uint8_t (*)[QR_SIZE])memTab((sizeof(uint8_t) * (QR_SIZE) * (QR_SIZE)));
}
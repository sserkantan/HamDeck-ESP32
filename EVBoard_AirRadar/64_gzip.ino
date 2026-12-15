// 64_gzip.ino - gzip ile sıkıştırılmış bir cevabı açar (v5.42)
//
// Neden var: SondeHub'ın tahmin servisi cevabını HER ZAMAN gzip ile sıkıştırılmış gönderir (istemci istemese de;
// sunucu kodunda "Content-Encoding: gzip" sabittir). ESP32'nin HTTP istemcisi bunu kendiliğinden açmaz.
// Burada küçük bir "inflate" (RFC 1951) ve gzip sarmalı (RFC 1952) çözücü var: düz, sabit ve dinamik Huffman
// blokları. Çıkış tek parça bir tampona yazılır (geri başvurular o tampondan okunur), ek sözlük belleği gerekmez.
// Sonunda gzip'in kendi CRC-32'si ve boyutu denetlenir: bozuk ya da yarım veri "açıldı" sayılmaz.
// Aynı anda tek bir çağrı çalışır (durum dosya düzeyindedir); arka plan görevinden çağrılır.
//
// Kullanım:  size_t n = gzipSize(src, len);   // açılmış boyut (sondaki 4 bayt); 0: gzip değil
//            int e = gzipInflate(src, len, out, cap, n);   // 0: tamam; <0: hata

static const uint8_t* gzIn = nullptr;
static size_t   gzInLen = 0, gzInPos = 0;
static uint32_t gzBitBuf = 0;
static int      gzBitCnt = 0;
static uint8_t* gzOut = nullptr;
static size_t   gzOutCap = 0, gzOutPos = 0;
static bool     gzErr = false;
static uint16_t gzLenCount[16], gzLenSym[288], gzDistCount[16], gzDistSym[30];

// Girişten "need" bit (en çok 16) okur; giriş biterse gzErr
static int gzBits(int need) {
  uint32_t val = gzBitBuf;
  while (gzBitCnt < need) {
    if (gzInPos >= gzInLen) {
      gzErr = true;
      return 0;
    }
    val |= (uint32_t)gzIn[gzInPos++] << gzBitCnt;
    gzBitCnt += 8;
  }
  gzBitBuf = val >> need;
  gzBitCnt -= need;
  return (int)(val & ((1UL << need) - 1UL));
}

// Kanonik Huffman kodu çözer (count: uzunluk başına kod sayısı, symbol: sıralı simgeler). <0: hata
static int gzDecode(const uint16_t* count, const uint16_t* symbol) {
  int code = 0, first = 0, index = 0;
  for (int len = 1; len <= 15; len++) {
    code |= gzBits(1);
    if (gzErr) return -1;
    const int cnt = count[len];
    if (code - cnt < first) return symbol[index + (code - first)];
    index += cnt;
    first += cnt;
    first <<= 1;
    code <<= 1;
  }
  return -1;
}

// Kod uzunluklarından çözme tablolarını kurar. 0: tam kod; >0: eksik; <0: fazla (geçersiz)
static int gzBuild(uint16_t* count, uint16_t* symbol, const uint8_t* length, int n) {
  uint16_t offs[16];
  for (int len = 0; len <= 15; len++) count[len] = 0;
  for (int s = 0; s < n; s++) count[length[s]]++;
  if (count[0] == n) return 0;
  int left = 1;
  for (int len = 1; len <= 15; len++) {
    left <<= 1;
    left -= count[len];
    if (left < 0) return left;
  }
  offs[1] = 0;
  for (int len = 1; len < 15; len++) offs[len + 1] = (uint16_t)(offs[len] + count[len]);
  for (int s = 0; s < n; s++) {
    if (length[s] != 0) symbol[offs[length[s]]++] = (uint16_t)s;
  }
  return left;
}

// Bir bloğun sıkıştırılmış verisi: harfler ve (uzunluk, uzaklık) çiftleri
static bool gzCodes() {
  static const uint16_t LENS[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
  static const uint8_t  LEXT[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
  static const uint16_t DISTS[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
  static const uint8_t  DEXT[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
  for (;;) {
    int sym = gzDecode(gzLenCount, gzLenSym);
    if (sym < 0) return false;
    if (sym < 256) {
      if (gzOutPos >= gzOutCap) return false;
      gzOut[gzOutPos++] = (uint8_t)sym;
    } else if (sym == 256) {
      return true;
    } else {
      sym -= 257;
      if (sym >= 29) return false;
      int len = LENS[sym] + gzBits(LEXT[sym]);
      sym = gzDecode(gzDistCount, gzDistSym);
      if (sym < 0 || sym >= 30) return false;
      const size_t dist = (size_t)DISTS[sym] + (size_t)gzBits(DEXT[sym]);
      if (gzErr || dist > gzOutPos || gzOutPos + (size_t)len > gzOutCap) return false;
      while (len-- > 0) {
        gzOut[gzOutPos] = gzOut[gzOutPos - dist];
        gzOutPos++;
      }
    }
  }
}

static bool gzStored() {
  gzBitBuf = 0;                                         // bayt sınırına gel
  gzBitCnt = 0;
  if (gzInPos + 4 > gzInLen) return false;
  const size_t len = (size_t)gzIn[gzInPos] | ((size_t)gzIn[gzInPos + 1] << 8);
  const size_t nlen = (size_t)gzIn[gzInPos + 2] | ((size_t)gzIn[gzInPos + 3] << 8);
  gzInPos += 4;
  if ((len ^ 0xFFFFu) != nlen) return false;
  if (gzInPos + len > gzInLen || gzOutPos + len > gzOutCap) return false;
  memcpy(gzOut + gzOutPos, gzIn + gzInPos, len);
  gzInPos += len;
  gzOutPos += len;
  return true;
}

static bool gzFixed() {
  uint8_t length[288];
  int s = 0;
  for (; s < 144; s++) length[s] = 8;
  for (; s < 256; s++) length[s] = 9;
  for (; s < 280; s++) length[s] = 7;
  for (; s < 288; s++) length[s] = 8;
  gzBuild(gzLenCount, gzLenSym, length, 288);
  for (s = 0; s < 30; s++) length[s] = 5;
  gzBuild(gzDistCount, gzDistSym, length, 30);
  return gzCodes();
}

static bool gzDynamic() {
  static const uint8_t ORDER[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
  uint8_t length[320];
  const int nlen = gzBits(5) + 257, ndist = gzBits(5) + 1, ncode = gzBits(4) + 4;
  if (gzErr || nlen > 286 || ndist > 30) return false;
  int index = 0;
  for (; index < ncode; index++) length[ORDER[index]] = (uint8_t)gzBits(3);
  for (; index < 19; index++) length[ORDER[index]] = 0;
  if (gzErr || gzBuild(gzLenCount, gzLenSym, length, 19) != 0) return false;   // uzunluk kodu tam olmalı
  index = 0;
  while (index < nlen + ndist) {
    int sym = gzDecode(gzLenCount, gzLenSym);
    if (sym < 0) return false;
    if (sym < 16) {
      length[index++] = (uint8_t)sym;
    } else {
      uint8_t rep = 0;
      if (sym == 16) {
        if (index == 0) return false;
        rep = length[index - 1];
        sym = 3 + gzBits(2);
      } else if (sym == 17) {
        sym = 3 + gzBits(3);
      } else {
        sym = 11 + gzBits(7);
      }
      if (gzErr || index + sym > nlen + ndist) return false;
      while (sym-- > 0) length[index++] = rep;
    }
  }
  if (length[256] == 0) return false;                   // blok sonu simgesi yok
  uint8_t dlen[30];
  memcpy(dlen, length + nlen, (size_t)ndist);
  int e = gzBuild(gzLenCount, gzLenSym, length, nlen);
  if (e < 0 || (e > 0 && nlen - gzLenCount[0] != 1)) return false;
  e = gzBuild(gzDistCount, gzDistSym, dlen, ndist);
  if (e < 0 || (e > 0 && ndist - gzDistCount[0] != 1)) return false;
  return gzCodes();
}

static uint32_t gzCrc32(const uint8_t* p, size_t n) {
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) {
    c ^= p[i];
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return c ^ 0xFFFFFFFFu;
}

// gzip verisinin açılmış boyutu (sondaki 4 bayttan). 0: gzip başlığı yok ya da çok kısa
static size_t gzipSize(const uint8_t* src, size_t len) {
  if (src == nullptr || len < 18 || src[0] != 0x1F || src[1] != 0x8B || src[2] != 8) return 0;
  return (size_t)src[len - 4] | ((size_t)src[len - 3] << 8) | ((size_t)src[len - 2] << 16) | ((size_t)src[len - 1] << 24);
}

// gzip verisini out'a açar. 0: tamam (outLen açılmış boyut); -1 başlık, -2 veri, -3 CRC ya da boyut tutmuyor
static int gzipInflate(const uint8_t* src, size_t len, uint8_t* out, size_t cap, size_t& outLen) {
  outLen = 0;
  if (gzipSize(src, len) == 0 && !(len >= 18 && src[0] == 0x1F && src[1] == 0x8B && src[2] == 8)) return -1;
  const uint8_t flg = src[3];
  size_t pos = 10;
  if (flg & 0x04) {                                     // ek alan
    if (pos + 2 > len) return -1;
    pos += 2 + ((size_t)src[pos] | ((size_t)src[pos + 1] << 8));
  }
  if (flg & 0x08) {                                     // dosya adı
    while (pos < len && src[pos] != 0) pos++;
    pos++;
  }
  if (flg & 0x10) {                                     // açıklama
    while (pos < len && src[pos] != 0) pos++;
    pos++;
  }
  if (flg & 0x02) pos += 2;                             // başlık CRC'si
  if (pos + 8 > len) return -1;
  gzIn = src + pos;
  gzInLen = len - pos - 8;
  gzInPos = 0;
  gzBitBuf = 0;
  gzBitCnt = 0;
  gzOut = out;
  gzOutCap = cap;
  gzOutPos = 0;
  gzErr = false;
  bool ok = true;
  int last = 0;
  while (ok && !last) {
    last = gzBits(1);
    const int type = gzBits(2);
    if (gzErr) ok = false;
    else if (type == 0) ok = gzStored();
    else if (type == 1) ok = gzFixed();
    else if (type == 2) ok = gzDynamic();
    else ok = false;
  }
  gzIn = nullptr;
  gzOut = nullptr;
  if (!ok || gzErr) return -2;
  const uint8_t* t = src + len - 8;
  const uint32_t crc = (uint32_t)t[0] | ((uint32_t)t[1] << 8) | ((uint32_t)t[2] << 16) | ((uint32_t)t[3] << 24);
  const uint32_t isz = (uint32_t)t[4] | ((uint32_t)t[5] << 8) | ((uint32_t)t[6] << 16) | ((uint32_t)t[7] << 24);
  if ((uint32_t)gzOutPos != isz || gzCrc32(out, gzOutPos) != crc) return -3;
  outLen = gzOutPos;
  return 0;
}

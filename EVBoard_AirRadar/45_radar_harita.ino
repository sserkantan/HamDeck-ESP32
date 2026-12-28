// ============================================================================
//  Uçak radarının altındaki harita (5.79): kıyılar, göller, ülke ve il sınırları, meydanlar, pistler
// ----------------------------------------------------------------------------
// Veri flaştadır (src/radar_harita.h; Natural Earth ve OurAirports, kamu malı), ağdan bir şey istenmez. Halka / yazı
// katmanının altına çizilir (drawRadarOverlay): arka plan tuvaline bir kez girer, menzil ya da konum değişince yenilenir.
// Uçaklarla aynı izdüşüm (merkezden uzaklık ve kerteriz) kullanılır. Ayar: RADAR SETTINGS > MAP (radarMap, NVS rmap).
#include "src/radar_harita.h"

static float rhSin0, rhCos0, rhLon0;                    // merkez (radyan)

// Enlem / boylam (derece) -> merkezden doğu ve kuzey yönünde km
static void rhProject(float lat, float lon, float& x, float& y) {
  const float la = lat * (float)DEG_TO_RAD, dl = lon * (float)DEG_TO_RAD - rhLon0;
  const float sl = sinf(la), cl = cosf(la), cd = cosf(dl);
  const float e = cl * sinf(dl), n = rhCos0 * sl - rhSin0 * cl * cd, z = rhSin0 * sl + rhCos0 * cl * cd;
  const float h = sqrtf(e * e + n * n);
  const float k = h > 1e-7f ? 6371.0f * atan2f(h, z) / h : 6371.0f;
  x = e * k;
  y = n * k;
}

// Doğru parçasını (km) menzil dairesine kırpıp çizer
static void rhLine(LGFX_Sprite& cv, float x0, float y0, float x1, float y1, int col) {
  const float dx = x1 - x0, dy = y1 - y0, a = dx * dx + dy * dy;
  if (a <= 0) return;
  const float b = x0 * dx + y0 * dy, c = x0 * x0 + y0 * y0 - rangeKm * rangeKm;
  const float d = b * b - a * c;
  if (d <= 0) return;                                   // daireye hiç girmiyor
  const float s = sqrtf(d);
  const float t0 = max(0.0f, (-b - s) / a), t1 = min(1.0f, (-b + s) / a);
  if (t0 >= t1) return;
  const float kx = R * X_CORR / rangeKm, ky = R * Y_CORR / rangeKm;
  cv.drawLine(CX + (int)lroundf((x0 + dx * t0) * kx), CY - (int)lroundf((y0 + dy * t0) * ky),
              CX + (int)lroundf((x0 + dx * t1) * kx), CY - (int)lroundf((y0 + dy * t1) * ky), col);
}

static int32_t rhS24(const uint8_t* p) {                // 3 baytlık işaretli sayı
  return (int32_t)(((uint32_t)p[0] << 8) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 24)) >> 8;
}

static void rhDrawLines(LGFX_Sprite& cv, float dLat, float dLon) {
  static const float U = 360.0f / 65536.0f;
  const int wy = (int)(dLat / U) + 130, wx = (int)min(32767.0f, dLon / U + 130.0f);   // (+130: tek adımın en uzunu)
  const int cy = (int)lround(homeLat / U), cx = (int)lround(homeLon / U);
  const uint8_t* p = HARITA_CIZGI;
  const uint8_t* const end = p + sizeof(HARITA_CIZGI);
  while (p < end) {
    const int col = p[0] == 0 ? C_COAST : p[0] == 1 ? C_TRAIL + 5 : C_TRAIL + 3;
    const int n = p[1];
    uint16_t ux = (uint16_t)(p[2] | (p[3] << 8));
    int y = (int16_t)(p[4] | (p[5] << 8));
    p += 6;
    bool have = false;                                  // önceki nokta izdüşürüldü mü
    float px = 0, py = 0;
    for (int i = 0; i < n; i++) {
      if (i > 0) { ux = (uint16_t)(ux + (int8_t)p[0]); y += (int8_t)p[1]; p += 2; }
      const int ddx = (int16_t)(uint16_t)(ux - (uint16_t)cx);     // (180 derece çizgisinde sarar)
      if (abs(y - cy) > wy || abs(ddx) > wx) { have = false; continue; }
      float x1, y1;
      rhProject(y * U, (float)homeLon + (ddx + (cx - (float)(homeLon / U))) * U, x1, y1);
      if (have) rhLine(cv, px, py, x1, y1, col);
      px = x1; py = y1; have = true;
    }
  }
}

static void rhDrawAirports(LGFX_Sprite& cv, float dLat, float dLon) {
  const int LBL_MAX = 24;
  int16_t bx[LBL_MAX], by[LBL_MAX];
  int labels = 0;
  const float kx = R * X_CORR / rangeKm, ky = R * Y_CORR / rangeKm;
  cv.setTextSize(1);
  cv.setTextDatum(middle_center);
  cv.setTextColor(C_GREEN);                             // (zeminsiz: haritanın çizgilerini silmesin)
  for (int pass = 0; pass < 2; pass++) {                // önce büyük meydanlar: yer kalmazsa küçüklerin adı yazılmaz
    const uint8_t* p = HARITA_MEYDAN;
    const uint8_t* const end = p + sizeof(HARITA_MEYDAN);
    while (p < end) {
      const uint8_t* const m = p;
      const int nr = m[10] & 0x7F;
      const bool big = (m[10] & 0x80) != 0;
      p += 11 + nr * 4;
      if (big != (pass == 0)) continue;
      const float lat = rhS24(m) / 46000.0f, lon = rhS24(m + 3) / 46000.0f;
      float dl = lon - (float)homeLon;
      if (dl > 180.0f) dl -= 360.0f; else if (dl < -180.0f) dl += 360.0f;
      if (fabsf(lat - (float)homeLat) > dLat || fabsf(dl) > dLon) continue;
      float x, y;
      rhProject(lat, lon, x, y);
      if (x * x + y * y > rangeKm * rangeKm * 0.97f) continue;
      const int sx = CX + (int)lroundf(x * kx), sy = CY - (int)lroundf(y * ky);
      bool drawn = false;
      for (int r = 0; r < nr; r++) {
        const uint8_t* q = m + 11 + r * 4;
        const float hl = q[3] * 0.025f, a = q[2] * 2.0f * (float)DEG_TO_RAD;      // yarı boy (km), yön
        if (hl * 2 * kx < 4.0f) continue;               // bu menzilde nokta kadar kalıyor
        const float mx = x + (int8_t)q[0] * 0.05f, my = y + (int8_t)q[1] * 0.05f, ex = sinf(a) * hl, ey = cosf(a) * hl;
        rhLine(cv, mx - ex, my - ey, mx + ex, my + ey, C_BRIGHT);
        drawn = true;
      }
      if (!drawn) cv.drawRect(sx - 1, sy - 1, 3, 3, C_GREEN);
      if (labels >= LBL_MAX || (!big && rangeKm > 210.0f)) continue;
      const int lx = sx, ly = sy + 11;
      bool room = true;
      for (int i = 0; i < labels && room; i++) room = abs(bx[i] - lx) > 28 || abs(by[i] - ly) > 10;
      if (!room) continue;
      char code[5];
      memcpy(code, m + 6, 4);
      code[4] = '\0';
      cv.drawString(code, lx, ly);
      bx[labels] = (int16_t)lx;
      by[labels++] = (int16_t)ly;
    }
  }
}

static void rhDraw(LGFX_Sprite& cv) {
  if (radarMap == RMAP_OFF) return;
  const float la = (float)homeLat * (float)DEG_TO_RAD;
  rhSin0 = sinf(la);
  rhCos0 = cosf(la);
  rhLon0 = (float)homeLon * (float)DEG_TO_RAD;
  const float dLat = rangeKm / 111.2f;                  // menzilin enlem ve boylam olarak karşılığı
  const float edge = min(89.9f, fabsf((float)homeLat) + dLat);
  const float dLon = min(180.0f, dLat / cosf(edge * (float)DEG_TO_RAD));
  rhDrawLines(cv, dLat, dLon);
  if (radarMap == RMAP_ALL) rhDrawAirports(cv, dLat, dLon);
}

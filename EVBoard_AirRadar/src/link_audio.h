// SPDX-License-Identifier: GPL-3.0-or-later
// link_audio.h - S3 ile yardımcı kart arasındaki ses akışının ölçümü ve sınama tonu (docs/BAGLANTI_PROTOKOLU.md 5.1)
// İki taraf da aynı kodu kullanır. Bu dosya EVBoard_AirRadar/src/ ve HamDeckC6/src/ altında BİREBİR AYNI durur.
#ifndef HAMDECK_LINK_AUDIO_H
#define HAMDECK_LINK_AUDIO_H
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "link_proto.h"

namespace lk {

// Sınama tonu üreteci: tamsayı faz biriktirici + 256 girişli sinüs tablosu
struct ToneGen {
  int16_t  table[256];
  uint32_t phase = 0, step = 0, counter = 0;
  void begin(uint32_t freqHz, int amplitude) {
    for (int i = 0; i < 256; i++) table[i] = (int16_t)lroundf(sinf(6.2831853f * i / 256.0f) * amplitude);
    step = (uint32_t)(((uint64_t)freqHz << 32) / (uint32_t)AUDIO_RATE);
    phase = 0;
    counter = 0;
  }
  // Bir parçayı (AUDIO_FRAME örnek) küçük bayt önce PCM olarak yazar
  void frame(uint8_t* pcm) {
    for (int i = 0; i < AUDIO_FRAME; i++) {
      const int16_t v = table[phase >> 24];
      pcm[2 * i] = (uint8_t)v;
      pcm[2 * i + 1] = (uint8_t)((uint16_t)v >> 8);
      phase += step;
    }
    counter += AUDIO_FRAME;
  }
};

// Alınan akışın ölçümü. Gerçek bir çalıcı gibi davranır: ilk parçadan PREFILL_MS sonra "çalmaya" başlar ve
// saniyede AUDIO_RATE örnek tüketir. Tampon boşalırsa (parçalar geç geldiyse) bu bir "kesinti"dir.
struct AudioMeter {
  static constexpr int PREFILL_MS = 60;
  bool     active = false;
  uint32_t frames = 0, lost = 0, under = 0, gapMaxMs = 0, peak = 0, crossings = 0, samples = 0;
  int32_t  levelMin = 0;
  uint32_t nextCounter = 0, lastMs = 0, startMs = 0, got = 0;
  int16_t  prev = 0;

  void reset() {
    active = false;
    frames = lost = under = gapMaxMs = peak = crossings = samples = 0;
    levelMin = 0;
    nextCounter = lastMs = startMs = got = 0;
    prev = 0;
  }
  // Çalıcının tamponundaki örnek sayısı (eksi: kesinti)
  int32_t level(uint32_t nowMs) const {
    const int32_t played = ((int32_t)(nowMs - startMs) - PREFILL_MS) * (AUDIO_RATE / 1000);
    return (int32_t)got - (played > 0 ? played : 0);
  }
  void onFrame(uint32_t counter, const uint8_t* pcm, size_t bytes, uint32_t nowMs) {
    const uint32_t n = (uint32_t)(bytes / 2);
    if (!active) {
      active = true;
      startMs = nowMs;
      got = 0;
      nextCounter = counter;
      levelMin = 0x7FFFFFFF;
    } else {
      const uint32_t gap = nowMs - lastMs;
      if (gap > gapMaxMs) gapMaxMs = gap;
      const int32_t lv = level(nowMs);                   // bu parça gelmeden hemen önceki düzey: en dar an
      if ((int32_t)(nowMs - startMs) > PREFILL_MS) {
        if (lv < levelMin) levelMin = lv;
        if (lv < 0) {                                    // tampon boşalmıştı: kesinti; çalıcı yeniden doldurur
          under++;
          startMs = nowMs;
          got = 0;
        }
      }
    }
    if (counter != nextCounter) lost += (counter - nextCounter) / AUDIO_FRAME;      // sayaç atladı: aradaki parçalar kayıp
    nextCounter = counter + n;
    lastMs = nowMs;
    frames++;
    got += n;
    for (uint32_t i = 0; i < n; i++) {
      const int16_t v = (int16_t)((uint16_t)pcm[2 * i] | ((uint16_t)pcm[2 * i + 1] << 8));
      const uint32_t a = (uint32_t)(v < 0 ? -(int32_t)v : v);
      if (a > peak) peak = a;
      if (prev < 0 && v >= 0) crossings++;
      prev = v;
    }
    samples += n;
  }
  // Ölçülen ton frekansı (Hz): yukarı doğru sıfır geçişi sayısından
  uint32_t freq() const {
    return samples ? (uint32_t)(((uint64_t)crossings * AUDIO_RATE + samples / 2) / samples) : 0;
  }
};

}  // namespace lk
#endif

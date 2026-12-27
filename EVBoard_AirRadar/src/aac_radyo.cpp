// SPDX-License-Identifier: GPL-3.0-or-later
// aac_radyo.cpp - bkz. aac_radyo.h
#include "aac_radyo.h"
#include <string.h>
#include "opencore_aac/pvmp4audiodecoder_api.h"

struct AacMem {
  tPVMP4AudioDecoderExternal ext;
  int                        head;                        // önceki çerçevenin hız + kanal alanı
  uint8_t                    pad[16];
};
static const size_t AAC_OFF = (sizeof(AacMem) + 15) & ~(size_t)15;

int aacFrameLen(const uint8_t* p) {
  if (p[0] != 0xFF || (p[1] & 0xF6) != 0xF0) return 0;    // eşzamanlama + katman 0
  const int prof = p[2] >> 6, sfi = (p[2] >> 2) & 15, cfg = ((p[2] & 1) << 2) | (p[3] >> 6);
  if (prof != 1 || sfi > 11 || cfg < 1 || cfg > 2) return 0;                       // AAC-LC çekirdeği, 8 .. 96 kHz, tek ya da iki kanal
  if (p[6] & 3) return 0;                                  // çerçevede tek ses bloğu (yayınlarda hep böyle)
  const int len = ((p[3] & 3) << 11) | (p[4] << 3) | (p[5] >> 5);
  return len > ((p[1] & 1) ? 7 : 9) && len <= AAC_FRAME_MAX ? len : 0;
}

size_t aacMemSize() {
  return AAC_OFF + PVMP4AudioDecoderGetMemRequirements();
}

bool aacInit(void* mem) {
  memset(mem, 0, aacMemSize());
  AacMem* m = (AacMem*)mem;
  m->ext.outputFormat = OUTPUTFORMAT_16PCM_INTERLEAVED;
  m->ext.desiredChannels = 2;
  m->ext.inputBufferMaxLength = PVMP4AUDIODECODER_INBUFSIZE;
  m->head = -1;
  return PVMP4AudioDecoderInitLibrary(&m->ext, (uint8_t*)mem + AAC_OFF) == 0;
}

int aacDecode(void* mem, uint8_t* frame, int len, int16_t* pcm, int& rate, int& ch) {
  AacMem* m = (AacMem*)mem;
  if (len < 8 || len > AAC_FRAME_MAX || aacFrameLen(frame) != len) return 0;
  const int head = ((frame[2] & 0x3D) << 8) | (frame[3] & 0xC0);
  if (head != m->head) {                                   // ilk çerçeve ya da yayının biçimi değişti: baştan
    if (!aacInit(mem)) return 0;
    m->head = head;
  }
  memset(frame + len, 0, AAC_IN_MAX - len);
  m->ext.pInputBuffer = frame;
  m->ext.inputBufferCurrentLength = len;
  m->ext.inputBufferUsedLength = 0;
  m->ext.remainderBits = 0;
  m->ext.pOutputBuffer = pcm;
  if (PVMP4AudioDecodeFrame(&m->ext, (uint8_t*)mem + AAC_OFF) != MP4AUDEC_SUCCESS || m->ext.frameLength != 1024 || m->ext.samplingRate < 8000) {
    m->head = -1;                                          // bozuk çerçevenin izi kalmasın
    return 0;
  }
  rate = m->ext.samplingRate;
  ch = 2;                                                  // desiredChannels = 2: tek kanallı yayın da iki kanala yazılır
  return 1024;
}

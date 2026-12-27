// SPDX-License-Identifier: GPL-3.0-or-later
// aac_radyo.h - internet radyosu için AAC (ADTS) çözme (86_radyo.ino; çözücü: opencore_aac/)
//
// Çözücünün başlıkları Int, AAC, TRUE, ON gibi kısa adlar tanımlar; ana dosyaya girmesin diye bu ince katmanın arkasında durur.
// Yalnızca AAC-LC çekirdeği çözülür. HE-AAC (AAC+) yayınının üst bandı (SBR) ve stereo eki (PS) atlanır: hoparlör yolu 16 kHz mono'dur,
// çekirdek (22 / 24 kHz) o bandın çoğunu zaten taşır; işlemci yükü ve bellek yarıdan aza iner.
#pragma once
#include <stddef.h>
#include <stdint.h>

const int AAC_FRAME_MAX = 1536 + 9;                       // iki kanallı bir çerçevenin en çoğu (ISO 14496-3: kanal başına 6144 bit) + başlık
const int AAC_IN_MAX    = AAC_FRAME_MAX + 64;             // çerçeve arabelleği: çözücü sondan birkaç bayt ileri okur, orası sıfırlanır
const int AAC_PCM_MAX   = 2048;                           // çerçeve başına örnek (iki kanal)

// ADTS başlığı (en az 7 bayt). 0: başlık değil ya da çalamayacağımız biçim, yoksa çerçevenin boyu (bayt)
int    aacFrameLen(const uint8_t* p);
size_t aacMemSize();
bool   aacInit(void* mem);
// frame: AAC_IN_MAX baytlık arabellek, ilk len baytı bir ADTS çerçevesi. Dönüş: kanal başına örnek; 0: bozuk çerçeve.
// Çıkış iki kanal iç içe (ch = 2) ya da tek kanal (ch = 1).
int    aacDecode(void* mem, uint8_t* frame, int len, int16_t* pcm, int& rate, int& ch);

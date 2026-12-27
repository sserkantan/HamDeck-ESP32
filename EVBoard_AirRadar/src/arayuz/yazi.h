// yazi.h : yumuşak kenarlı yazı tiplerinin biçimi (veriler: yazi_modern.h, yazi_mono.h; üreten: scripts/yazi_uret.py)
#pragma once
#include <stdint.h>
struct YaziGlif { uint16_t kod; uint32_t yer; int8_t dx, dy; uint8_t w, h, adim; };      // dy: taban çizgisine göre üst kenar; 4 bit / piksel
struct YaziBoy  { const uint8_t* veri; const YaziGlif* glif; uint16_t sayi; uint8_t px, buyuk, ust, alt; };   // buyuk: büyük harf yüksekliği; ust / alt: tabanın üstünde / altında en çok

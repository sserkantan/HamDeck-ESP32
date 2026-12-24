// Boş çerçeve belleği başlığı: LovyanGFX'in Linux paneli derlensin diye; web simülatörü bu paneli kullanmaz (ekran bellekteki tuvaldir)
#pragma once
#include <cstdint>
#define FBIOGET_VSCREENINFO 0x4600
#define FBIOPUT_VSCREENINFO 0x4601
#define FBIOGET_FSCREENINFO 0x4602
struct fb_bitfield { uint32_t offset, length, msb_right; };
struct fb_var_screeninfo { uint32_t xres, yres, xres_virtual, yres_virtual, xoffset, yoffset, bits_per_pixel, grayscale; fb_bitfield red, green, blue, transp; };
struct fb_fix_screeninfo { char id[16]; uint32_t smem_len, line_length; };

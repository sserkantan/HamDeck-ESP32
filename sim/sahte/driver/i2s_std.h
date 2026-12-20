#pragma once
#include <cstdint>
#include <cstddef>
typedef int esp_err_t;
#define ESP_OK 0
typedef int gpio_num_t; struct sim_i2s_chan { int d; }; typedef sim_i2s_chan* i2s_chan_handle_t;
enum { I2S_NUM_0 = 0 }; enum { I2S_ROLE_MASTER = 0 }; enum { I2S_DATA_BIT_WIDTH_16BIT = 16 }; enum { I2S_SLOT_MODE_MONO = 1 };
#define I2S_GPIO_UNUSED (-1)
struct i2s_chan_config_t { int id; int role; int a; int b; bool auto_clear; };
#define I2S_CHANNEL_DEFAULT_CONFIG(n, r) { n, r, 6, 240, false }
struct i2s_std_clk_config_t { uint32_t sample_rate_hz; int clk_src; int mclk_multiple; }; struct i2s_std_slot_config_t { int data_bit_width; int slot_bit_width; int slot_mode; };
struct i2s_std_gpio_config_t { gpio_num_t mclk, bclk, ws, dout, din; struct { bool mclk_inv, bclk_inv, ws_inv; } invert_flags; };
struct i2s_std_config_t { i2s_std_clk_config_t clk_cfg; i2s_std_slot_config_t slot_cfg; i2s_std_gpio_config_t gpio_cfg; };
#define I2S_STD_CLK_DEFAULT_CONFIG(rate) { rate, 0, 256 }
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(bits, mode) { bits, 0, mode }
inline esp_err_t i2s_new_channel(const i2s_chan_config_t*, i2s_chan_handle_t* tx, i2s_chan_handle_t* rx) { static sim_i2s_chan c, r; *tx = &c; if (rx) *rx = &r; return ESP_OK; }
inline esp_err_t i2s_channel_read(i2s_chan_handle_t, void*, size_t, size_t* got, uint32_t) { if (got) *got = 0; return ESP_OK; }
inline esp_err_t i2s_channel_init_std_mode(i2s_chan_handle_t, const i2s_std_config_t*) { return ESP_OK; }
inline esp_err_t i2s_channel_enable(i2s_chan_handle_t) { return ESP_OK; }
inline esp_err_t i2s_channel_write(i2s_chan_handle_t, const void*, size_t size, size_t* w, uint32_t) { if (w) *w = size; return ESP_OK; }

inline esp_err_t i2s_del_channel(i2s_chan_handle_t) { return ESP_OK; }
inline esp_err_t i2s_channel_disable(i2s_chan_handle_t) { return ESP_OK; }

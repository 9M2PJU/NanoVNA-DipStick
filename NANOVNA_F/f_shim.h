/* DipStick for the original NanoVNA-F: what the two driver files taken from the maker's
   public source (si5351_f.c, aic3204_f.c) need from the board. GPL v3 or later. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "hw.h"
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
int  i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t dat);                    /* rf_f1.c */
int  i2c_write_regs(uint8_t addr, uint8_t reg, uint8_t *dat, uint8_t cnt);
#define osDelay(ms) delay_ms(ms)
/* from the maker's nanovna.h */
#define BASE_MAX     270000000
typedef struct {
  int target_level;
  int gain_hysteresis;
  int attack;
  int attack_scale;
  int decay;
  int decay_scale;
} tlv320aic3204_agc_config_t;
void tlv320aic3204_adc_filter_enable(int enable);
void tlv320aic3204_init_slave(void);
void tlv320aic3204_select_in3(void);
void tlv320aic3204_set_gain(int lgain, int rgain);
void si5351_init(void);
int  si5351_set_frequency_with_offset_expand(int freq, int offset, uint8_t drive_strength);

/*
 * PC test for dt_import_old_cal() (vna_modules/dt_analyzer.c): calibrations kept
 * in the stock NanoVNA-D layout (7 slots of 16 KB, 401 points) must all arrive
 * in DipStick's slots. The real data_storage.c and dt_analyzer.c run against a
 * fake flash mapped at the STM32's own flash address, so every slot address and
 * every page erase is the firmware's.
 *   gcc -O1 -w -DNANOVNA_F303 -Istub -I../.. -I../../vna_modules -ffunction-sections \
 *       -Wl,--gc-sections -o import_test import_test.c -lm
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "ch.h"
#include "nanovna.h"

#ifndef NANOVNA_F303
#error "the stock-layout import exists only in the H4 build: build with -DNANOVNA_F303"
#endif

RTC_TypeDef fake_rtc;
config_t config;
properties_t current_props;

static uint8_t *flash;
void flash_erase_pages(uint32_t page_address, uint32_t size) {
  uint32_t end = page_address + size;
  for (; page_address < end; page_address += FLASH_PAGESIZE) memset((void *)(uintptr_t)page_address, 0xff, FLASH_PAGESIZE);
}
void flash_program_half_word_buffer(uint16_t *dst, uint16_t *data, uint16_t size) {
  flash_erase_pages((uint32_t)(uintptr_t)dst, size);
  memcpy(dst, data, size);
}
int load_properties(uint32_t id) { return caldata_recall(id); }

#include "../../data_storage.c"
#define MEASURE_UPD_SWEEP  (1<<0)          // as vna_modules/dt_plot.c defines it before this include
#include "../../vna_modules/dt_analyzer.c"

static int fails;
static void expect(const char *what, int ok) { printf("  %s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; }

// The stock layout, as NanoVNA-D keeps it (and as dt_analyzer.c reads it)
#define STOCK_SLOTS  7
#define STOCK_SIZE   0x4000
#define STOCK_POINTS 401
#define STOCK_BASE   (FLASH_START_ADDRESS + FLASH_TOTAL_SIZE - SAVE_CONFIG_SIZE - STOCK_SLOTS * STOCK_SIZE)
#define HDR          offsetof(properties_t, _cal_data)
#define STOCK_LEN    (HDR + CAL_TYPE_COUNT * STOCK_POINTS * 2 * sizeof(float))

static freq_t stock_f0(int j) { return 1000000U * (j + 1); }
static freq_t stock_f1(int j) { return 30000000U * (j + 1); }

// Write a valid stock record into stock slot j: header, 401-point error terms, checksum.
// With stale set, the header also carries settings left on in the stock firmware.
static void write_stock_slot_ex(int j, int stale) {
  uint8_t *dst = (uint8_t *)(uintptr_t)(STOCK_BASE + j * STOCK_SIZE);
  properties_t h;
  memset(&h, 0, sizeof h);
  h.magic = PROPERTIES_MAGIC;
  h._frequency0 = h._cal_frequency0 = stock_f0(j);
  h._frequency1 = h._cal_frequency1 = stock_f1(j);
  h._sweep_points = h._cal_sweep_points = STOCK_POINTS;
  h._cal_status = CALSTAT_LOAD | CALSTAT_ISOLN | CALSTAT_ES | CALSTAT_ER | CALSTAT_ET | CALSTAT_APPLY;
  h._portz = 50.0f;
  if (stale) {                       // port extension, an S21 offset, 75 ohm port and TDR left on
    h._electrical_delay[0] = 1e-9f; h._electrical_delay[1] = 2e-9f; h._var_delay = 1e-10f;
    h._s21_offset = 3.0f; h._portz = 75.0f; h._mode = DOMAIN_TIME | TD_FUNC_LOWPASS_STEP;
  }
  memcpy(dst, &h, HDR);
  float *d = (float *)(dst + HDR);
  for (int k = 0; k < CAL_TYPE_COUNT; k++)
    for (int i = 0; i < STOCK_POINTS; i++) {
      d[(k * STOCK_POINTS + i) * 2 + 0] = 0.1f * (j + 1) + 0.01f * k;   // smooth: spike repair leaves it alone
      d[(k * STOCK_POINTS + i) * 2 + 1] = -0.01f * k;
    }
  uint32_t sum = dt_old_checksum((const uint32_t *)dst, STOCK_LEN);
  memcpy(dst + STOCK_LEN, &sum, 4);
}
static void write_stock_slot(int j) { write_stock_slot_ex(j, 0); }

// The DipStick slot holding stock slot j's calibration, or -1
static int imported_slot(int j) {
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    const properties_t *p = get_properties(id);
    if (p && p->_reserved == DT_CAL_IMPORTED && p->_cal_frequency0 == stock_f0(j) && p->_cal_frequency1 == stock_f1(j))
      return id;
  }
  return -1;
}

static void fresh_flash(void) {
  memset(flash, 0xff, FLASH_TOTAL_SIZE);
  checksum_ok = 0;
  memset(&current_props, 0, sizeof current_props);
}

int main(void) {
  flash = mmap((void *)FLASH_START_ADDRESS, FLASH_TOTAL_SIZE, PROT_READ | PROT_WRITE,
               MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
  if (flash != (void *)FLASH_START_ADDRESS) { printf("can't map the fake flash at 0x%08x\n", FLASH_START_ADDRESS); return 2; }
  printf("Stock slots at 0x%08x (7 x 0x%x); DipStick slots at 0x%08x (%d x 0x%x)\n",
         (unsigned)STOCK_BASE, STOCK_SIZE, (unsigned)SAVE_PROP_CONFIG_ADDR, SAVEAREA_MAX, SAVE_PROP_CONFIG_SIZE);

  printf("1. One stock calibration (slot 0)\n");
  fresh_flash();
  write_stock_slot(0);
  expect("imports one", dt_import_old_cal() == 1);
  expect("stock slot 0 arrives, marked IMPORTED", imported_slot(0) >= 0);

  printf("2. All seven stock slots saved\n");
  fresh_flash();
  for (int j = 0; j < STOCK_SLOTS; j++) write_stock_slot(j);
  int n = dt_import_old_cal();
  char m[80];
  snprintf(m, sizeof m, "imports all seven (got %d)", n);
  expect(m, n == STOCK_SLOTS);
  for (int j = 0; j < STOCK_SLOTS; j++) {
    snprintf(m, sizeof m, "stock slot %d arrives", j);
    expect(m, imported_slot(j) >= 0);
  }

  printf("3. Stock slots 1 and 6 saved\n");
  fresh_flash();
  write_stock_slot(1);
  write_stock_slot(6);
  expect("imports both", dt_import_old_cal() == 2);
  expect("stock slot 1 arrives", imported_slot(1) >= 0);
  expect("stock slot 6 arrives", imported_slot(6) >= 0);

  printf("4. Data survives the import (401 -> %d points, same values)\n", SWEEP_POINTS_MAX);
  fresh_flash();
  write_stock_slot(3);
  dt_import_old_cal();
  int id = imported_slot(3);
  const properties_t *p = id >= 0 ? get_properties(id) : NULL;
  expect("resampled to this build's points", p && p->_cal_sweep_points == SWEEP_POINTS_MAX);
  expect("ER carried over", p && p->_cal_data[CAL_SHORT][SWEEP_POINTS_MAX / 2][0] == 0.1f * 4 + 0.01f * 2);

  printf("5. Settings left on in the stock firmware do not come with the calibration\n");
  fresh_flash();
  write_stock_slot_ex(2, 1);
  dt_import_old_cal();
  id = imported_slot(2);
  p = id >= 0 ? get_properties(id) : NULL;
  expect("imported", p != NULL);
  expect("no electrical delay (it rotates every R + jX, Smith and cable reading)",
         p && p->_electrical_delay[0] == 0.0f && p->_electrical_delay[1] == 0.0f && p->_var_delay == 0.0f);
  expect("no S21 offset", p && p->_s21_offset == 0.0f);
  expect("port impedance back to 50 ohm", p && p->_portz == 50.0f);
  expect("time domain off (every SWR would come from TDR data)", p && (p->_mode & DOMAIN_MODE) == DOMAIN_FREQ);
  expect("the error terms themselves are kept", p && p->_cal_data[CAL_SHORT][0][0] == 0.1f * 3 + 0.01f * 2);

  printf("\n%s: %d failure(s)\n", fails ? "FAILED" : "ALL PASSED", fails);
  return fails != 0;
}

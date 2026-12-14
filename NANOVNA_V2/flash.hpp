#pragma once
#include "common.hpp"
#include <board.hpp>

/*
 * flash.cpp
 */

#ifndef SAVEAREA_MAX
#define SAVEAREA_MAX  7
#endif

// allocated bytes per save area. must be a multiple of the flash page size (2048)
// SAA-2N DipStick build: -DSAVEAREA_BYTES_CFG=12288 (properties_t is ~11.2 KB at
// 201 points), so 5 slots + config end at 0x08030800 and the app gets 178 KB.
#ifndef SAVEAREA_BYTES_CFG
#define SAVEAREA_BYTES_CFG 18432
#endif
constexpr uint32_t SAVEAREA_BYTES = SAVEAREA_BYTES_CFG;
static_assert(SAVEAREA_BYTES % 2048 == 0, "SAVEAREA_BYTES must be a multiple of the flash page size");

// total bytes of save areas
constexpr uint32_t SAVETOTAL_BYTES = SAVEAREA_BYTES * SAVEAREA_MAX;

// allocated bytes for config data in flash. must be a multiple of the flash page size (2048)
constexpr uint32_t CONFIGAREA_BYTES = 2048;

// flash user area is at the very end of the flash, defined by USERFLASH_END in board.hpp
constexpr uint32_t USERFLASH_BEGIN = board::USERFLASH_END - SAVETOTAL_BYTES - CONFIGAREA_BYTES;

// locations of config and save areas
constexpr uint32_t CONFIGAREA_BEGIN = USERFLASH_BEGIN;
constexpr uint32_t SAVEAREA_BEGIN = CONFIGAREA_BEGIN + CONFIGAREA_BYTES;

static inline uint32_t SAVEAREA(int id) {
	//assert(id >= 0 && id < SAVEAREA_MAX);
	return SAVEAREA_BEGIN + id*SAVEAREA_BYTES;
}



uint32_t flash_program_data(uint32_t start_address, uint8_t *input_data, uint32_t num_elements);

int flash_caldata_save(int id);
int flash_caldata_recall(int id);
const properties_t *caldata_reference(void);

int flash_config_save(void);
int flash_config_recall(void);

void flash_clear_user(void);

// DipStick keeps its saved results in one page just below the config page
#ifdef DT_V2
constexpr uint32_t DT_RESULTS_BEGIN = USERFLASH_BEGIN - 2048;
constexpr uint32_t APP_REGION_END = DT_RESULTS_BEGIN;
#else
constexpr uint32_t APP_REGION_END = USERFLASH_BEGIN;
#endif

// The linker script's rom region must end exactly where the flash data begins.
// Builds with a custom layout pass -DAPP_FLASH_END=<address> to check it.
#ifdef APP_FLASH_END
static_assert(APP_REGION_END == APP_FLASH_END, "flash data overlaps or leaves a gap after the app region");
#endif

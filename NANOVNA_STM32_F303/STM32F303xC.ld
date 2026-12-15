/*
    ChibiOS - Copyright (C) 2006..2016 Giovanni Di Sirio

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

/*
 * STM32F303xC memory setup.
 */
MEMORY
{
    flash0  : org = 0x08000000, len = 182k   /* DipStick: 256k - 2k config - 7x10k cal - 2k saved results */
    flash1  : org = 0x00000000, len = 0
    flash2  : org = 0x00000000, len = 0
    flash3  : org = 0x00000000, len = 0
    flash4  : org = 0x00000000, len = 0
    flash5  : org = 0x00000000, len = 0
    flash6  : org = 0x00000000, len = 0
    flash7  : org = 0x0802D800, len = 74k
    ram0    : org = 0x20000000, len = 40k
    ram1    : org = 0x00000000, len = 0
    ram2    : org = 0x00000000, len = 0
    ram3    : org = 0x00000000, len = 0
    ram4    : org = 0x10000000, len = 8k
    ram5    : org = 0x00000000, len = 0
    ram6    : org = 0x00000000, len = 0
    ram7    : org = 0x00000000, len = 0
}

/* For each data/text section two region are defined, a virtual region
   and a load region (_LMA suffix).*/

/* Flash region to be used for exception vectors.*/
/* DipStick: keep fixed RAM inside the 32 KB that H4s with a 128 KB-reporting
   chip (STM32F303CB) are guaranteed. The rest of the 40 KB is there on those
   chips too, but untested; raise this only on purpose. */
DT_RAM_GUARANTEED = 32k;

REGION_ALIAS("VECTORS_FLASH", flash0);
REGION_ALIAS("VECTORS_FLASH_LMA", flash0);

/* Flash region to be used for constructors and destructors.*/
REGION_ALIAS("XTORS_FLASH", flash0);
REGION_ALIAS("XTORS_FLASH_LMA", flash0);

/* Flash region to be used for code text.*/
REGION_ALIAS("TEXT_FLASH", flash0);
REGION_ALIAS("TEXT_FLASH_LMA", flash0);

/* Flash region to be used for read only data.*/
REGION_ALIAS("RODATA_FLASH", flash0);
REGION_ALIAS("RODATA_FLASH_LMA", flash0);

/* Flash region to be used for various.*/
REGION_ALIAS("VARIOUS_FLASH", flash0);
REGION_ALIAS("VARIOUS_FLASH_LMA", flash0);

/* Flash region to be used for RAM(n) initialization data.*/
REGION_ALIAS("RAM_INIT_FLASH_LMA", flash0);

/* Flash region to be saved calibration data */
REGION_ALIAS("CALDATA_FLASH", flash7);

/* RAM region to be used for Main stack. This stack accommodates the processing
   of all exceptions and interrupts.*/
REGION_ALIAS("MAIN_STACK_RAM", ram0);

/* RAM region to be used for the process stack. This is the stack used by
   the main() function.*/
REGION_ALIAS("PROCESS_STACK_RAM", ram0);

/* RAM region to be used for data segment.*/
REGION_ALIAS("DATA_RAM", ram0);
REGION_ALIAS("DATA_RAM_LMA", flash0);

/* RAM region to be used for BSS segment.*/
REGION_ALIAS("BSS_RAM", ram0);

/* RAM region to be used for the default heap.*/
REGION_ALIAS("HEAP_RAM", ram0);

/* Generic rules inclusion.*/
INCLUDE rules.ld

SECTIONS
{
    .calsave (NOLOAD) : ALIGN(4)
    {
        *(.calsave)
    } > CALDATA_FLASH
}

/* DipStick: stop the build if fixed RAM (data, bss, stacks) passes the 32 KB guarantee */
ASSERT(__heap_base__ - ORIGIN(ram0) <= DT_RAM_GUARANTEED,
       "DipStick: fixed RAM is over 32 KB, the guaranteed RAM on 128 KB-reporting H4s")

/* DipStick: the firmware must end below the calibration area, and flash7 must
   start where the C code (hardware.h, SAVE_PROP_CONFIG_ADDR) puts it */
ASSERT(ORIGIN(flash7) == __dt_save_area,
       "flash7 does not start at SAVE_PROP_CONFIG_ADDR: keep the .ld and hardware.h in step")
ASSERT(ORIGIN(flash0) + LENGTH(flash0) <= __dt_save_area,
       "flash0 runs into the calibration area")

/* DipStick: the image must end before the stock NanoVNA-D calibration slot 0 (0x08023800,
   DT_OLD_BASE in vna_modules/dt_analyzer.c). dfu-util and CubeProgrammer erase every page the
   image touches, so a longer image erases a factory calibration before it can be imported.
   .data is the last section the image holds. */
ASSERT(LOADADDR(.data) + SIZEOF(.data) <= 0x08023800,
       "DipStick: the H4 image runs into stock calibration slot 0 (0x08023800)")

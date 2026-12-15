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
    flash0  : org = 0x08000000, len = 142k   /* DipStick part A: ends where the stock firmware's calibration slot 0 begins */
    flash1  : org = 0x08028000, len = 22k    /* DipStick part B: above stock slot 0, up to DipStick's own slots (flash7) */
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

/* DipStick 2.0: the firmware is in two parts.

     0x08000000  part A (flash0, 142 KB)  start-up, code and most constant data
     0x08023800  18 KB, NEVER WRITTEN     the stock firmware's calibration slot 0, the factory
                                          calibration: at 0x08023800 on NanoVNA-D and nanovna.com
                                          1.2.50, at 0x08024000 on nanovna.com 1.2.27
     0x08028000  part B (flash1, 22 KB)   constant data only: four of DipStick's fonts (huge,
                                          big, title and the key font)
     0x0802D800  flash7                   DipStick's calibration slots, saved results, settings

   The layout and the linker rule below are KJ5HST's (issue #147), tried on his H4.

   Part B starts and ends with a mark that carries this build's number (ui.c). Part A checks
   both before DipStick draws anything, so a part B that is missing, cut short or from another
   build is reported on the screen and never used. The end mark is the last thing written.

   A raw .bin of both parts would run from 0x08000000 to the end of part B, with zeros over
   the stock slot in between: flashing that erases the factory calibration. So the build makes
   a .hex and a DfuSe .dfu, which hold the two parts only, and its .bin is part A alone.

   This rule has to come before rules.ld, or the generic .rodata rule takes the fonts first. */
SECTIONS
{
    .dt_partb : ALIGN(4)
    {
        __dt_partb_start = .;
        KEEP(*(.dt_partb_head))
        *dt_fonts.o(.rodata.dt_font_huge* .rodata.dt_font_big* .rodata.dt_font_title* .rodata.dt_font_bodyb*)
        . = ALIGN(4);
        KEEP(*(.dt_partb_tail))
        __dt_partb_end = .;
    } > flash1
}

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

/* DipStick: part A must end before the stock NanoVNA-D calibration slot 0 (0x08023800,
   DT_OLD_BASE in vna_modules/dt_analyzer.c). dfu-util and CubeProgrammer erase every page the
   image touches, so a longer part A erases a factory calibration before it can be imported.
   .data is the last section part A holds. */
ASSERT(LOADADDR(.data) + SIZEOF(.data) <= 0x08023800,
       "DipStick: part A of the H4 image runs into stock calibration slot 0 (0x08023800)")
ASSERT(ORIGIN(flash0) + LENGTH(flash0) == 0x08023800,
       "DipStick: flash0 (part A) must end at stock calibration slot 0 (0x08023800)")

/* DipStick: part B lies between the stock slot 0 area (never written, up to 0x08028000 in
   both stock layouts) and DipStick's own slots. The flash is erased in pages of 2 KB, so both
   ends have to be on a page boundary. */
ASSERT(ORIGIN(flash1) == 0x08028000 && ORIGIN(flash1) % 0x800 == 0,
       "DipStick: part B must start at 0x08028000, above stock calibration slot 0 in both stock layouts")
ASSERT(ORIGIN(flash1) + LENGTH(flash1) == ORIGIN(flash7),
       "DipStick: part B must end where DipStick's calibration slots begin")
ASSERT(__dt_partb_start == ORIGIN(flash1) && __dt_partb_end <= ORIGIN(flash1) + LENGTH(flash1),
       "DipStick: part B does not fit between 0x08028000 and DipStick's calibration slots")
ASSERT(__dt_partb_end - __dt_partb_start >= 16,
       "DipStick: part B has lost its marks (.dt_partb_head, .dt_partb_tail in ui.c)")

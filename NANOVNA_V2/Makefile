# DipStick for the NanoVNA V2_2 / SAA-2N with the 4" screen (GigaDevice GD32F303CC).
#   git submodule update --init      once, after cloning: fetches mculib and libopencm3
#   make                             -> build/NanoVNA-V2_2-4inch_DipStick-$(VERSION).bin
#   make SCREEN=28                   -> build28/NanoVNA-V2_2-2.8inch_DipStick-$(VERSION).bin
# Needs arm-none-eabi-gcc with newlib, and Python 3 (libopencm3's build uses it).
# The file is linked to start at 0x08004000, behind the unit's own bootloader, which is never touched.
VERSION = V0.8-dev

CC      = arm-none-eabi-gcc
CXX     = arm-none-eabi-g++
OBJCOPY = arm-none-eabi-objcopy
NM      = arm-none-eabi-nm
SIZE    = arm-none-eabi-size

BOARD   = board_v2_2
DTDIR   = ../vna_modules
MCULIB  = mculib
OCM3    = libopencm3
OCM3LIB = $(OCM3)/lib/libopencm3_gd32f3_nofpu.a
LD      = gd32f303cc_with_bootloader_saa2n.ld
# SCREEN=28: the 2.8" V2_2 (ILI9341, 320 x 240). The screens use the smaller layout (DT_SMALL),
# the panel is not turned, and the build has its own folder so both can sit side by side.
SCREEN ?= 4
ifeq ($(SCREEN),28)
BUILD   = build28
OUT     = $(BUILD)/NanoVNA-V2_2-2.8inch_DipStick-$(VERSION)
PANEL   = -DDT_V2_28
else
BUILD   = build
OUT     = $(BUILD)/NanoVNA-V2_2-4inch_DipStick-$(VERSION)
PANEL   = -DDISPLAY_ST7796 -DDEFAULT_UI_OPTIONS=1
endif

# The screen, and the flash layout: five 12 KB calibration slots from 0x08031000.
# DEFAULT_UI_OPTIONS=1 is the SAA-2N's panel, which is fitted the other way up.
CONFIG  = -DDT_V2 -DDT_HOST_PORT_ARROW $(PANEL) \
          -DSWEEP_POINTS_MAX=201 -DSAVEAREA_MAX=5 -DSAVEAREA_BYTES_CFG=12288 -DAPP_FLASH_END=0x08030000

ARCH    = -mcpu=cortex-m4 -mthumb -msoft-float
# Built for size throughout. Timed on a real SAA-2N, a sweep takes the same time as with -O2:
# the hardware sets the pace, not the CPU. OPT=-O2 builds it the old way.
OPT     ?= -Os
INC     = -Idt -I$(DTDIR) -I$(BOARD) -I$(MCULIB)/include -I$(OCM3)/include
# mculib's debug message log is never read on this port: 256 bytes instead of 1 KB.
DEFS    = $(CONFIG) -DMESSAGELOG_SIZE=256 -DMCULIB_DEVICE_STM32F103 -DSTM32F103 -DSTM32F1 -D_XOPEN_SOURCE=600 \
          -DGD32F3_NOFPU -DGD32F303CC_NOFPU
FLAGS   = $(ARCH) $(OPT) -g -ffast-math -fstack-protector-strong -ffunction-sections -fdata-sections \
          -funsigned-char -fwrapv -fno-delete-null-pointer-checks -fno-strict-aliasing \
          -Wall -Wno-unused-function -Werror=implicit-fallthrough $(DEFS) $(INC) -MMD -MP
CXXONLY = -std=c++17 -fno-exceptions -fno-rtti
LDFLAGS = $(ARCH) -T$(LD) -static -nostartfiles -Wl,--exclude-libs,libssp -Wl,--gc-sections \
          -Wl,--print-memory-usage -L$(OCM3)/lib
LDLIBS  = -Wl,--start-group -lgcc -lnosys -Wl,--end-group -lm -lopencm3_gd32f3_nofpu

SRCS    = $(BOARD)/board.cpp Font5x7.c Font7x13b.c command_parser.cpp common.cpp fft.cpp flash.cpp \
          gain_cal.cpp globals.cpp ili9341.cpp main2.cpp numfont20x22.c sin_rom.cpp stream_fifo.cpp \
          synthesizers.cpp uihw.cpp vna_measurement.cpp xpt2046.cpp \
          $(DTDIR)/dt_gfx.c $(DTDIR)/dt_fonts.c $(DTDIR)/dt_screens.c \
          dt/dt_core.c dt/dt_host.cpp dt/dt_v2stubs.cpp \
          $(MCULIB)/dma_adc.cpp $(MCULIB)/dma_driver.cpp $(MCULIB)/fastwiring.cpp \
          $(MCULIB)/message_log.cpp $(MCULIB)/printf.cpp $(MCULIB)/si5351.cpp $(MCULIB)/usbserial.cpp
# Objects stay in build/, also those of DipStick's shared files
OBJS    = $(patsubst %,$(BUILD)/%.o,$(subst $(DTDIR)/,vna_modules/,$(SRCS)))

ifneq ($(MAKECMDGOALS),clean)
ifeq ($(wildcard $(MCULIB)/fastwiring.cpp),)
$(error mculib is missing. Run: git submodule update --init)
endif
ifeq ($(wildcard $(OCM3)/Makefile),)
$(error libopencm3 is missing. Run: git submodule update --init)
endif
endif

all: $(OUT).bin

$(OUT).bin: $(OUT).elf
	@vt=$$($(NM) $< | awk '$$3 == "vector_table" {print $$1}'); \
	  [ "$$vt" = 08004000 ] || { echo "vector_table is at $$vt, expected 08004000"; exit 1; }
	$(OBJCOPY) -O binary $< $@
	$(SIZE) $<

$(OUT).elf: $(OBJS) $(OCM3LIB) $(LD)
	@echo "  LD   $@"; $(CC) $(OBJS) $(LDLIBS) $(LDFLAGS) -o $@

# The library's headers are partly generated, so it has to be built before anything is compiled
$(OBJS): | $(OCM3LIB)
$(OBJS): Makefile

$(BUILD)/vna_modules/%.c.o: $(DTDIR)/%.c
	@mkdir -p $(@D)
	@echo "  CC   $<"; $(CC) $(FLAGS) -c -o $@ $<
$(BUILD)/%.c.o: %.c
	@mkdir -p $(@D)
	@echo "  CC   $<"; $(CC) $(FLAGS) -c -o $@ $<
$(BUILD)/%.cpp.o: %.cpp
	@mkdir -p $(@D)
	@echo "  CXX  $<"; $(CXX) $(CXXONLY) $(FLAGS) -c -o $@ $<

# Called this way because libopencm3's own top Makefile mis-quotes SRCLIBDIR with make 4.4, and
# its gd32 headers include an STM32F1 interrupt list that it only generates for that target.
$(OCM3LIB):
	$(MAKE) -C $(OCM3) include/libopencm3/stm32/f1/irq.json.genhdr
	$(MAKE) -C $(OCM3) SRCLIBDIR="$(CURDIR)/$(OCM3)/lib" TARGETS=gd32/f3_nofpu

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d)
.PHONY: all clean

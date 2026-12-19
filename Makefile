# Build times in the firmware (__DATE__/__TIME__) are always UTC
export TZ := UTC

##############################################################################
# Build global options
# NOTE: Can be overridden externally.
#

#Build target
ifeq ($(TARGET),)
  TARGET = F072
endif
#TARGET=F303

# Compiler options here.
ifeq ($(USE_OPT),)
# Both built for size. What runs per sweep point or per pixel stays at -O2:
# DT_HOT functions (nanovna.h) and DT_HOT_SRC below.
# The H4 image must also end before 0x08023800, where the stock NanoVNA-D firmware keeps
# calibration slot 0 (a seller's factory calibration): flashing erases every page the image
# touches, so a bigger image erases that calibration before DipStick can import it. The
# linker script stops the build if it grows past that.
USE_OPT = -Os -ggdb -fomit-frame-pointer --specs=nano.specs -fstack-usage -std=c11
#USE_OPT+=-fstack-protector-strong
endif
# additional options, use math optimisations
USE_OPT+= -ffast-math -fsingle-precision-constant
# additional size optimisations (also give small speedup)
USE_OPT+= -fno-reorder-blocks
# small size optimisations (slowdown code)
#USE_OPT+= -fno-jump-tables -fno-move-loop-invariants

# C specific options here (added to USE_OPT).
ifeq ($(USE_COPT),)
  USE_COPT =
endif

# C++ specific options here (added to USE_OPT).
ifeq ($(USE_CPPOPT),)
  USE_CPPOPT = -fno-rtti
endif

# Enable this if you want the linker to remove unused code and data
ifeq ($(USE_LINK_GC),)
  USE_LINK_GC = yes
endif

# Linker extra options here.
ifeq ($(USE_LDOPT),)
  USE_LDOPT =
endif

# Enable this if you want link time optimizations (LTO)
ifeq ($(USE_LTO),)
  USE_LTO = no
endif

# If enabled, this option allows to compile the application in THUMB mode.
ifeq ($(USE_THUMB),)
  USE_THUMB = yes
endif

# Enable this if you want to see the full log while compiling.
ifeq ($(USE_VERBOSE_COMPILE),)
  USE_VERBOSE_COMPILE = no
endif

# If enabled, this option makes the build process faster by not compiling
# modules not used in the current configuration.
ifeq ($(USE_SMART_BUILD),)
  USE_SMART_BUILD = yes
endif

#
# Build global options
##############################################################################

ifeq ($(VERSION),)
  VERSION="$(shell git describe --tags)"
endif

##############################################################################
# Architecture or project specific options
#
ifeq ($(TARGET),F303)
  USE_FPU = hard
endif

# Stack size to be allocated to the Cortex-M process stack. This stack is
# the stack used by the main() thread.
ifeq ($(USE_PROCESS_STACKSIZE),)
  USE_PROCESS_STACKSIZE = 0x200
endif
# Stack size to the allocated to the Cortex-M main/exceptions stack. This
# stack is used for processing interrupts and exceptions.
ifeq ($(USE_EXCEPTIONS_STACKSIZE),)
  USE_EXCEPTIONS_STACKSIZE = 0x100
endif
#
# Architecture or project specific options
##############################################################################

##############################################################################
# Project, sources and paths
#

# Define project name here
ifeq ($(TARGET),F303)
  PROJECT = H4
else
  PROJECT = H
endif

# Imported source files and paths
#CHIBIOS = ../ChibiOS-RT
CHIBIOS = ChibiOS
PROJ = .
# Startup files.
# HAL-OSAL files (optional).
ifeq ($(TARGET),F303)
 include $(CHIBIOS)/os/common/startup/ARMCMx/compilers/GCC/mk/startup_stm32f3xx.mk
 include $(CHIBIOS)/os/hal/hal.mk
 include $(CHIBIOS)/os/hal/ports/STM32/STM32F3xx/platform.mk
 include NANOVNA_STM32_F303/board.mk
else
 include $(CHIBIOS)/os/common/startup/ARMCMx/compilers/GCC/mk/startup_stm32f0xx.mk
 include $(CHIBIOS)/os/hal/hal.mk
 include $(CHIBIOS)/os/hal/ports/STM32/STM32F0xx/platform.mk
 include NANOVNA_STM32_F072/board.mk
endif

include $(CHIBIOS)/os/hal/osal/rt/osal.mk
# RTOS files (optional).
include $(CHIBIOS)/os/rt/rt.mk
ifeq ($(TARGET),F303)
include $(CHIBIOS)/os/common/ports/ARMCMx/compilers/GCC/mk/port_v7m.mk
else
include $(CHIBIOS)/os/common/ports/ARMCMx/compilers/GCC/mk/port_v6m.mk
endif
# Other files (optional).
#include $(CHIBIOS)/test/rt/test.mk
include $(CHIBIOS)/os/hal/lib/streams/streams.mk
#include $(CHIBIOS)/os/various/shell/shell.mk

# Define linker script file here
ifeq ($(TARGET),F303)
 LDSCRIPT= NANOVNA_STM32_F303/STM32F303xC.ld
else
 LDSCRIPT= NANOVNA_STM32_F072/STM32F072xB.ld
endif

# C sources that can be compiled in ARM or THUMB mode depending on the global
# setting.
CSRC = $(STARTUPSRC) \
       $(KERNSRC) \
       $(PORTSRC) \
       $(OSALSRC) \
       $(HALSRC) \
       $(PLATFORMSRC) \
       $(BOARDSRC) \
       $(STREAMSSRC) \
       FatFs/ff.c \
       FatFs/ffunicode.c \
       fonts/numfont16x22.c \
       fonts/Font5x7.c \
       fonts/Font6x10.c \
       fonts/Font7x11b.c \
       fonts/Font11x14.c \
       usbcfg.c \
       main.c common.c si5351.c tlv320aic3204.c dsp.c plot.c ui.c lcd.c data_storage.c hardware.c vna_math.c \
       vna_modules/dt_gfx.c vna_modules/dt_fonts.c vna_modules/dt_screens.c

# C++ sources that can be compiled in ARM or THUMB mode depending on the global
# setting.
CPPSRC =

# C sources to be compiled in ARM mode regardless of the global setting.
# NOTE: Mixing ARM and THUMB mode enables the -mthumb-interwork compiler
#       option that results in lower performance and larger code size.
ACSRC =

# C++ sources to be compiled in ARM mode regardless of the global setting.
# NOTE: Mixing ARM and THUMB mode enables the -mthumb-interwork compiler
#       option that results in lower performance and larger code size.
ACPPSRC =

# C sources to be compiled in THUMB mode regardless of the global setting.
# NOTE: Mixing ARM and THUMB mode enables the -mthumb-interwork compiler
#       option that results in lower performance and larger code size.
TCSRC =

# C sources to be compiled in THUMB mode regardless of the global setting.
# NOTE: Mixing ARM and THUMB mode enables the -mthumb-interwork compiler
#       option that results in lower performance and larger code size.
TCPPSRC =

# List ASM source files here
ASMSRC = $(STARTUPASM) $(PORTASM) $(OSALASM)

INCDIR = $(STARTUPINC) $(KERNINC) $(PORTINC) $(OSALINC) \
         $(HALINC) $(PLATFORMINC) $(BOARDINC)  \
         $(STREAMSINC)

#
# Project, sources and paths
##############################################################################

##############################################################################
# Compiler settings
#

ifeq ($(TARGET),F303)
 MCU  = cortex-m4
else
 MCU  = cortex-m0
endif

#TRGT = arm-elf-
TRGT = arm-none-eabi-
CC   = $(TRGT)gcc
CPPC = $(TRGT)g++
# Enable loading with g++ only if you need C++ runtime support.
# NOTE: You can use C++ even without C++ support if you are careful. C++
#       runtime support makes code size explode.
LD   = $(TRGT)gcc
#LD   = $(TRGT)g++
CP   = $(TRGT)objcopy
AS   = $(TRGT)gcc -x assembler-with-cpp
AR   = $(TRGT)ar
OD   = $(TRGT)objdump
SZ   = $(TRGT)size
HEX  = $(CP) -O ihex
BIN  = $(CP) -O binary
ELF  = $(CP) -O elf

# ARM-specific options here
AOPT =

# THUMB-specific options here
TOPT = -mthumb -DTHUMB

# Define C warning options here
CWARN = -Wall -Wextra -Wundef -Wstrict-prototypes

# Define C++ warning options here
CPPWARN = -Wall -Wextra -Wundef

#
# Compiler settings
##############################################################################

##############################################################################
# Start of user section
#

# List all user C define here, like -D_DEBUG=1
ifeq ($(TARGET),F303)
 UDEFS = -DARM_MATH_CM4 -DVERSION=\"$(VERSION)\" -DNANOVNA_F303
else
 UDEFS = -DARM_MATH_CM0 -DVERSION=\"$(VERSION)\" 
endif
ifeq ($(TARGET),F303)
# DipStick 2.0: the H4 firmware is in two parts, with the stock firmware's first calibration
# slot between them (NANOVNA_STM32_F303/STM32F303xC.ld). Every build gets a number, which both
# parts carry and part A checks at start-up (ui.c). SOURCE_DATE_EPOCH fixes it for a
# reproducible build.
 DT_BUILD_EPOCH := $(shell echo $${SOURCE_DATE_EPOCH:-$$(date +%s)})
 DT_BUILD_ID := 0x$(shell printf '%08x' $(DT_BUILD_EPOCH))
# The same moment as text, in UTC, for the About screen: it tells one build from another, and a
# test build that becomes the release stays the same file. (GNU date first, then BSD date.)
 DT_BUILD_DAY := $(shell date -u -d @$(DT_BUILD_EPOCH) +%Y-%m-%d 2>/dev/null || date -u -r $(DT_BUILD_EPOCH) +%Y-%m-%d)
 DT_BUILD_HM := $(shell date -u -d @$(DT_BUILD_EPOCH) +%H:%M 2>/dev/null || date -u -r $(DT_BUILD_EPOCH) +%H:%M)
# The compiler's own __DATE__ and __TIME__ (the "Build Time" of the USB info text) are that moment too
 export SOURCE_DATE_EPOCH := $(DT_BUILD_EPOCH)
 UDEFS += -D__DT_PART_B__ -DDT_BUILD_ID=$(DT_BUILD_ID)u -DDT_BUILD_DAY=\"$(DT_BUILD_DAY)\" -DDT_BUILD_HM=\"$(DT_BUILD_HM)\"
# The .bin holds part A only. A .bin of both parts would carry zeros over the stock slot in
# between and erase the factory calibration when flashed. Install the .dfu or the .hex.
 BIN = $(CP) -O binary -R .dt_partb
endif
# DipStick Lite with a Smith chart and no SD card support: make TARGET=F072 SMITH=1
ifeq ($(SMITH),1)
 UDEFS+= -DDT_LITE_SMITH
endif
#Enable if use RTC and need auto select source LSE or LSI
UDEFS+= -DVNA_AUTO_SELECT_RTC_SOURCE
# DipStick debug build (crash screen + dtlog): make TARGET=F303 DT_DEBUG=1
ifeq ($(DT_DEBUG),1)
 UDEFS+= -DDT_DEBUG
endif
#Enable if install external 32.768kHz clock quartz on PC14 and PC15 pins on STM32 CPU and no VNA_AUTO_SELECT_RTC_SOURCE
#UDEFS+= -DVNA_USE_LSE
#UDEFS+= -D__VNA_Z_RENORMALIZATION__ -D__VNA_FAST_RENDER__

# Define ASM defines here
UADEFS =

# List all user directories here
UINCDIR =

# List the user directory to look for the libraries here
ULIBDIR =

# List all user libraries here
ULIBS = -lm

#
# End of user defines
##############################################################################

RULESPATH = $(CHIBIOS)/os/common/startup/ARMCMx/compilers/GCC
include $(RULESPATH)/rules.mk

# These files stay at -O2 (signal processing, fast maths); the rest is -Os.
# (lcd.c at -O2 costs 1.6 KB for DMA set-up code: not worth it)
DT_HOT_SRC = dsp vna_math
$(addprefix $(OBJDIR)/,$(addsuffix .o,$(DT_HOT_SRC))): OPT := $(subst -Os,-O2,$(OPT))

ifeq ($(TARGET),F303)
# The H4's two parts in one DfuSe file: dfu-util erases and writes only the pages each part
# covers, so the stock calibration slot between them is left alone.
DT_DFU = $(BUILDDIR)/$(PROJECT).dfu
all: $(DT_DFU)
$(DT_DFU): $(BUILDDIR)/$(PROJECT).elf $(BUILDDIR)/$(PROJECT).bin tools/dfuse_pack.py
	@echo Creating $@
	@$(CP) -O binary -j .dt_partb $< $(BUILDDIR)/$(PROJECT)-partB.bin
	@python3 tools/dfuse_pack.py $@ \
	   0x08000000:$(BUILDDIR)/$(PROJECT).bin \
	   0x$$($(TRGT)nm $< | awk '$$3 == "__dt_partb_start" {print $$1}'):$(BUILDDIR)/$(PROJECT)-partB.bin

# dfu-util stays in update mode after a .dfu; the second command reads 4 bytes and leaves it.
flash: $(DT_DFU)
	dfu-util -d 0483:df11 -a 0 -D $(DT_DFU)
	-dfu-util -d 0483:df11 -a 0 -s 0x08000000:4:leave -U $(BUILDDIR)/leave.tmp && rm -f $(BUILDDIR)/leave.tmp
else
flash: build/$(PROJECT).bin
	dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D build/$(PROJECT).bin
endif

dfu:
	-@printf "reset dfu\r" >/dev/cu.usbmodem401

TAGS: Makefile
ifeq ($(TARGET),F303)
	@etags *.[ch] NANOVNA_STM32_F303/*.[ch] $(shell find ChibiOS/os/hal/ports/STM32/STM32F3xx ChibiOS/os -name \*.\[ch\] -print) 
else
	@etags *.[ch] NANOVNA_STM32_F072/*.[ch] $(shell find ChibiOS/os/hal/ports/STM32/STM32F0xx ChibiOS/os -name \*.\[ch\] -print) 
endif
	@ls -l TAGS


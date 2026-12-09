# SPDX-License-Identifier: GPL-3.0-or-later
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment and install devkitPro.")
endif

TOPDIR ?= $(CURDIR)

TARGET      := MetrolistNX-Switch1
BUILD       := build
SOURCES     := ../common/src
DATA        :=
INCLUDES    := ../common/include

APP_TITLE   := Metrolist NX
APP_AUTHOR  := Metrolist NX contributors
APP_VERSION := 0.1.0
NO_ICON     := 1

ARCH        := -march=armv8-a -mtune=cortex-a57 -mtp=soft -fPIE
DEFINES     := -DMETROLIST_SWITCH1=1
CFLAGS      := -g -Wall -Werror -O2 -ffunction-sections -fdata-sections $(ARCH) $(DEFINES)
CXXFLAGS    := $(CFLAGS) -std=gnu++17 -fno-rtti -fno-exceptions
ASFLAGS     := -g $(ARCH)
LDFLAGS     := -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH)

include $(DEVKITPRO)/libnx/switch_rules

# switch_rules defines PORTLIBS and LIBNX; do not evaluate these before it.
LIBDIRS     := $(PORTLIBS) $(LIBNX)
LIBS        := -ldeko3d -lnx

# INCLUDE is exported by the outer make and inherited by the recursive make.
# Keep these additions outside the outer/inner conditional: the inner make
# re-reads this file with BUILD=build and must also append its include paths.
CFLAGS   += $(INCLUDE) -D__SWITCH__
CXXFLAGS += $(INCLUDE) -D__SWITCH__

# The outer invocation prepares shaders and enters the recursive devkitPro
# build. The inner invocation compiles and links the actual NRO.
ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT  := $(CURDIR)/$(TARGET)
export TOPDIR  := $(CURDIR)
export VPATH   := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
                  $(foreach dir,$(DATA),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export OFILES_BIN := $(addsuffix .o,$(BINFILES))
export OFILES_SRC := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES     := $(OFILES_BIN) $(OFILES_SRC)
export HFILES_BIN := $(addsuffix .h,$(subst .,_,$(BINFILES)))
export INCLUDE    := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                     $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                     -I$(CURDIR)/$(BUILD)
export LIBPATHS   := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

# Keep RomFS absolute because the recursive make runs from build/.
export NROFLAGS += --romfsdir=$(TOPDIR)/romfs

.PHONY: all clean shader-assets clean-shader-assets
all: $(BUILD)

$(BUILD): shader-assets
	@mkdir -p "$@"
	@$(MAKE) --no-print-directory -C "$@" -f "$(CURDIR)/Makefile"

shader-assets:
	sh "$(TOPDIR)/../scripts/compile_shaders.sh" switch1
	mkdir -p "$(TOPDIR)/romfs/shaders"
	cp "$(TOPDIR)/../generated/shaders/switch1/"*.dksh "$(TOPDIR)/romfs/shaders/"

clean:
	@rm -rf "$(BUILD)" "$(TARGET).nro" "$(TARGET).elf" "$(TARGET).nacp"
	@$(MAKE) --no-print-directory clean-shader-assets

clean-shader-assets:
	rm -rf "$(TOPDIR)/romfs/shaders"

else

DEPENDS := $(OFILES:.o=.d)

.PHONY: all
all: $(OUTPUT).nro

$(OUTPUT).nro: $(OUTPUT).elf $(OUTPUT).nacp
$(OUTPUT).elf: $(OFILES)

$(OFILES_SRC): $(HFILES_BIN)

%_bin.h %.bin.o: %.bin
	@echo $(notdir $<)
	@$(bin2o)

-include $(DEPENDS)

endif

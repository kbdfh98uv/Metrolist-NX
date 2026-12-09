# SPDX-License-Identifier: GPL-3.0-or-later
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment and install the Ounce Switch 2 devkit.")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libounce/switch2_rules

TARGET      := MetrolistNX-Switch2
BUILD       := build
SOURCES     := ../common/src
DATA        :=
INCLUDES    := ../common/include

APP_TITLE   := Metrolist NX
APP_AUTHOR  := Metrolist NX contributors
APP_VERSION := 0.1.0
NO_ICON     := 1

ARCH        := $(SWITCH2_CPU) -mtp=soft -fPIE
DEFINES     := -DMETROLIST_SWITCH2=1 -D__SWITCH2__

CFLAGS      := -g -Wall -Werror -O2 -ffunction-sections -fdata-sections $(ARCH) $(DEFINES)
CFLAGS      += $(INCLUDE) -D__SWITCH__
CXXFLAGS    := $(CFLAGS) -std=gnu++17 -fno-rtti -fno-exceptions
ASFLAGS     := -g $(ARCH)
LDFLAGS     = -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBDIRS     := $(PORTLIBS) $(LIBNX)
LIBS        := -ldrako3d -lnx

# Shader assets are generated on the host before the Ounce devkit enters
# its recursive build directory. Keep UAM2 and DKSH outputs target-specific.
ifneq ($(BUILD),$(notdir $(CURDIR)))
.PHONY: shader-assets clean-shader-assets

# Export an absolute RomFS path once from the outer Make invocation. The
# devkit rules recurse into build/, where ROMFS-relative paths would shift.
export NROFLAGS += --romfsdir=$(TOPDIR)/romfs

$(BUILD): shader-assets

shader-assets:
	sh "$(TOPDIR)/../scripts/compile_shaders.sh" switch2
	mkdir -p "$(TOPDIR)/romfs/shaders"
	cp "$(TOPDIR)/../generated/shaders/switch2/"*.dksh "$(TOPDIR)/romfs/shaders/"

clean: clean-shader-assets

clean-shader-assets:
	rm -rf "$(TOPDIR)/romfs/shaders"
endif

# SPDX-License-Identifier: GPL-3.0-or-later
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment and install devkitPro.")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libnx/switch_rules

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
CFLAGS      += $(INCLUDE) -D__SWITCH__
CXXFLAGS    := $(CFLAGS) -std=gnu++17 -fno-rtti -fno-exceptions
ASFLAGS     := -g $(ARCH)

LIBDIRS     := $(PORTLIBS) $(LIBNX)
LIBS        := -ldeko3d -lnx

# Shader assets are generated on the host before devkitPro enters its
# recursive build directory. Keep UAM and DKSH outputs target-specific.
ifneq ($(BUILD),$(notdir $(CURDIR)))
.PHONY: shader-assets clean-shader-assets

# Export an absolute RomFS path once from the outer Make invocation. The
# devkit rules recurse into build/, where ROMFS-relative paths would shift.
export NROFLAGS += --romfsdir=$(TOPDIR)/romfs

$(BUILD): shader-assets

shader-assets:
	sh "$(TOPDIR)/../scripts/compile_shaders.sh" switch1
	mkdir -p "$(TOPDIR)/romfs/shaders"
	cp "$(TOPDIR)/../generated/shaders/switch1/"*.dksh "$(TOPDIR)/romfs/shaders/"

clean: clean-shader-assets

clean-shader-assets:
	rm -rf "$(TOPDIR)/romfs/shaders"
endif

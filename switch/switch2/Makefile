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

ifeq ($(strip $(DEVKITPRO)),)
$(error "DEVKITPRO is not set. Install devkitPro and export DEVKITPRO.")
endif

TARGET      := MetrolistNX-Switch1
BUILD       := build
SOURCES     := ../common/src
DATA        :=
INCLUDES    := ../common/include

DEFINES     := -DMETROLIST_SWITCH1=1
LIBS        := -ldeko3d -lnx

APP_TITLE   := Metrolist NX
APP_AUTHOR  := Metrolist NX contributors
APP_VERSION := 0.1.0
NO_ICON     := 1

include $(DEVKITPRO)/libnx/switch_rules

CFLAGS      += -std=gnu11
CXXFLAGS    += -std=gnu++17 -fno-rtti -fno-exceptions

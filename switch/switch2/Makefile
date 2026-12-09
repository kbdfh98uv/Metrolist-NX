ifeq ($(strip $(DEVKITPRO)),)
$(error "DEVKITPRO is not set. Install devkitPro and libounce.")
endif

TARGET      := MetrolistNX-Switch2
BUILD       := build
SOURCES     := ../common/src
DATA        :=
INCLUDES    := ../common/include

DEFINES     := -DMETROLIST_SWITCH2=1 -D__SWITCH2__
LIBS        := -ldrako3d -lnx

APP_TITLE   := Metrolist NX
APP_AUTHOR  := Metrolist NX contributors
APP_VERSION := 0.1.0
NO_ICON     := 1

include $(DEVKITPRO)/libounce/switch2_rules

CFLAGS      += -std=gnu11
CXXFLAGS    += -std=gnu++17 -fno-rtti -fno-exceptions

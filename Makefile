#---------------------------------------------------------------------------------
# MedSim3DS — Dual-Target Makefile (Nintendo 3DS .3dsx/.cia + Host `make test`)
#---------------------------------------------------------------------------------
.SUFFIXES:

HOST_CXX      ?= g++
HOST_CXXFLAGS := -std=c++17 -Wall -Wextra -Werror -pedantic -O2 -Isource
TEST_BIN      := build_host/test_core

IS_HOST_TEST := $(if $(MAKECMDGOALS),$(if $(filter-out test test-clean,$(MAKECMDGOALS)),,yes),)

ifeq ($(IS_HOST_TEST),yes)

.PHONY: test test-clean

test:
	@mkdir -p build_host
	$(HOST_CXX) $(HOST_CXXFLAGS) tests/test_core.cpp source/storage/case_store.cpp source/net/gemini_client.cpp source/core/sim_engine.cpp -o $(TEST_BIN) -lm
	./$(TEST_BIN)

test-clean:
	@rm -rf build_host

else

ifeq ($(strip $(DEVKITARM)),)
$(error "DEVKITARM tanimli degil. 3DS derlemesi icin DEVKITARM ayarlayin veya masaustu testleri icin 'make test' calistirin.")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

TARGET      := MedSim3DS
BUILD       := build
SOURCES     := source source/core source/net source/storage source/input source/audio source/ui
DATA        := data
INCLUDES    := include source
GRAPHICS    := gfx
ROMFS       := romfs

APP_TITLE       := MedSim3DS
APP_DESCRIPTION := AI Klinik Vaka Simülatörü (Gemini Pro · 8 Panel · Sonsuz Vaka)
APP_AUTHOR      := MedSim3DS Team
ICON            := assets/icon.png

ARCH        := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS      := -g -Wall -Wextra -O2 -mword-relocations \
               -fomit-frame-pointer -ffunction-sections \
               $(ARCH)
CFLAGS      += $(INCLUDE) -D__3DS__

CXXFLAGS    := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17

ASFLAGS     := -g $(ARCH)
LDFLAGS     := -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS        := -lcitro2d -lcitro3d -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -lctru -lm

PORTLIBS    := $(DEVKITPRO)/portlibs/3ds
LIBDIRS     := $(CTRULIB) $(PORTLIBS)

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT   := $(CURDIR)/$(TARGET)
export TOPDIR   := $(CURDIR)

export VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
                   $(foreach dir,$(DATA),$(CURDIR)/$(dir)) \
                   $(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir))

export DEPSDIR  := $(CURDIR)/$(BUILD)

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES    := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
GFXFILES    := $(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.t3s)))
BINFILES    := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifeq ($(strip $(CPPFILES)),)
    export LD := $(CC)
else
    export LD := $(CXX)
endif

export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES_BIN     := $(addsuffix .o,$(BINFILES)) $(GFXFILES:.t3s=.t3x.o)
export OFILES         := $(OFILES_BIN) $(OFILES_SOURCES)
export HFILES         := $(addsuffix .h,$(subst .,_,$(BINFILES))) $(GFXFILES:.t3s=_t3x.h)

export INCLUDE        := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                         $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                         -I$(CURDIR)/$(BUILD)

export LIBPATHS       := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

ifneq ($(strip $(ROMFS)),)
    export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
endif

.PHONY: $(BUILD) clean all

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(OUTPUT).smdh $(TARGET).elf $(TARGET).cia

else

.PHONY: all

DEPENDS := $(OFILES:.o=.d)

all: $(OUTPUT).3dsx

$(OUTPUT).3dsx: $(OUTPUT).elf $(_3DSXDEPS)

$(OFILES_SOURCES): $(HFILES)

$(OUTPUT).elf: $(OFILES)

%.t3x.o %_t3x.h: %.t3x
	@echo $(notdir $<)
	@$(bin2o)

%.t3x: %.t3s
	@echo $(notdir $<)
	@tex3ds -i $< -o $@

-include $(DEPENDS)

endif
endif

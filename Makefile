# Native Game Boy Advance build using devkitPro / devkitARM + libgba.
# main.c currently lives in the repository root.
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO to your devkitPro installation.")
endif
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM to your devkitARM installation.")
endif

TARGET := pilgrims_progress_market_square
SOURCES := .
CFILES := $(notdir $(wildcard $(SOURCES)/*.c))
OFILES := $(CFILES:.c=.o)
export VPATH := $(CURDIR)

CC := $(DEVKITARM)/bin/arm-none-eabi-gcc
OBJCOPY := $(DEVKITARM)/bin/arm-none-eabi-objcopy
GBAFIX := $(DEVKITPRO)/tools/bin/gbafix

CFLAGS := -g -Wall -O2 -mcpu=arm7tdmi -mtune=arm7tdmi -mthumb -mthumb-interwork
CFLAGS += -ffunction-sections -fdata-sections -I$(DEVKITPRO)/libgba/include
LDFLAGS := -g -mthumb -mthumb-interwork -Wl,--gc-sections -specs=gba.specs
LDFLAGS += -L$(DEVKITPRO)/libgba/lib
LIBS := -lgba

.PHONY: all clean
all: $(TARGET).gba

$(TARGET).gba: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	$(GBAFIX) $@ -tPILGRIMSPROG -cPP01 -m01

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $(OFILES) $(LIBS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o *.elf *.gba

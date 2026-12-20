# devkitPro / devkitARM + libgba
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. See devkitPro installation instructions.")
endif
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment.")
endif

TARGET := pilgrims_progress_market_square
SOURCES := source
CFILES := $(notdir $(wildcard $(SOURCES)/*.c))
OFILES := $(CFILES:.c=.o)
export VPATH := $(CURDIR)/$(SOURCES)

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

# Bare-metal build for the MSP430FR2433 Thyone-e host.
# Toolchain: msp430-elf-gcc from MSP430-GCC-OPENSOURCE (tested with 9.3.1.11)
# plus the MSP430 GCC support files (tested with 1.212).

MCU    := msp430fr2433
CC     := msp430-elf-gcc
TARGET := build/msp430_thyone_e

GCC_DIR ?=
ifneq ($(GCC_DIR),)
  CC := $(GCC_DIR)/msp430-elf-gcc
endif

SUPPORT_FILE_DIRECTORY ?=

CFLAGS  := -mmcu=$(MCU) -std=c11 -Os -g -Wall -Wextra -ffunction-sections -fdata-sections -MMD -MP -Isrc
LDFLAGS := -mmcu=$(MCU) -Wl,--gc-sections

ifneq ($(SUPPORT_FILE_DIRECTORY),)
  CFLAGS  += -I$(SUPPORT_FILE_DIRECTORY)
  LDFLAGS += -L$(SUPPORT_FILE_DIRECTORY) -T $(MCU).ld
endif

SRCS := src/main.c src/board.c src/thyone.c
OBJS := $(SRCS:src/%.c=build/%.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all clean size

all: $(TARGET).elf size

build:
	mkdir -p build

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

size: $(TARGET).elf
	$(CC:gcc=size) $<

clean:
	rm -rf build

-include $(DEPS)

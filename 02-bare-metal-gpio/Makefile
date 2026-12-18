MCU     = atmega328p
F_CPU   = 16000000UL
PORT   ?= /dev/ttyACM0
TARGET ?= blink
CC      = avr-gcc
CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -std=gnu11 -Wall -Wextra
.RECIPEPREFIX = >

all: $(TARGET).hex

$(TARGET).elf: $(TARGET).c
> $(CC) $(CFLAGS) -o $@ $<

$(TARGET).hex: $(TARGET).elf
> avr-objcopy -O ihex -R .eeprom $< $@
> avr-size $<

flash: $(TARGET).hex
> avrdude -p $(MCU) -c arduino -P $(PORT) -b 115200 -U flash:w:$<:i

clean:
> rm -f *.elf *.hex

.PHONY: all flash clean

# Build the reconstructed firmware with SDCC.
#
#   make            compile and link, report size
#   make clean
#
# This produces a WORKING-SHAPED image, not the original one. SDCC is not
# Keil C51: different code generator, different runtime, different register
# allocation. The point of building is to prove the reconstruction is
# well-formed C that describes a consistent program - not to reproduce
# #7F61.

CC      := sdcc
TARGET  := dgplus
BUILD   := build

# --code-loc 0 / --code-size 0x8000  : the 32 KiB EPROM
# --xram-loc 0 / --xram-size 0x0800  : the 2 KiB battery-backed TimeKeeper
# --model-small                      : locals in DATA, as the original
CFLAGS  := -mmcs51 --model-small --stack-auto --std-c99 \
           --code-loc 0x0000 --code-size 0x8000 \
           --xram-loc 0x0000 --xram-size 0x0800 \
           --iram-size 0x100 -I. \
           -Wl-bBSEG=0x60

SRCS    := main.c inputs.c outputs.c heater.c temperature.c schedule.c \
           clock_nvram.c panel_i2c.c eeprom_i2c.c panel.c display.c \
           ui.c service.c tables.c crt0.c init.c
RELS    := $(SRCS:%.c=$(BUILD)/%.rel)

.PHONY: all clean size bin
all: $(BUILD)/$(TARGET).ihx size

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/%.rel: %.c dgplus.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).ihx: $(RELS)
	$(CC) $(CFLAGS) -o $@ $(RELS)

size: $(BUILD)/$(TARGET).ihx
	@echo "--- memory use ---"
	@grep -E 'ROM/EPROM|EXTERNAL RAM|Stack starts|^(DATA|IDATA|OVERLAY)' \
	      $(BUILD)/$(TARGET).mem 2>/dev/null || true
	@echo
	@echo "--- reference: the original image ---"
	@echo "ROM/EPROM        0x0000 0x278F   10128 bytes (of 32768)"

bin: $(BUILD)/$(TARGET).ihx
	objcopy -I ihex -O binary $< $(BUILD)/$(TARGET).bin 2>/dev/null || \
	  makebin -p < $< > $(BUILD)/$(TARGET).bin
	@ls -l $(BUILD)/$(TARGET).bin

clean:
	rm -rf $(BUILD)

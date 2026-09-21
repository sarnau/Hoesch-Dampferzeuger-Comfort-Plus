# Build the two images the comparison needs.
#
#   make            orig.hex and recon.hex
#   make compare    run both and compare their RAM
#   make states     which UiState and ScreenNum values are ever dispatched on
#   make signals    compare the pins - I2C buses and the relay port
#   make hw         compare them with the I2C slaves, NTC and RTC modelled
#   make coverage   how much of the original the scenarios execute, per function
#   make branches   the same, per basic block - the honest number. Slow:
#                   it runs every scenario in the repository, about 60 of
#                   them, and takes several minutes.
#
# Needs SDCC (for s51, the uCsim 8051 simulator) on PATH.

ROM  := ../DG-Plus V3.00- NTC #7F61 12.03.01.bin

.PHONY: all compare coverage branches states signals hw src-build clean
all: orig.hex recon.hex

# The ROM's filename has spaces and a '#' in it, which make cannot carry in a
# prerequisite list, so it appears only in the recipe.
orig.hex: bin2hex.py
	python3 bin2hex.py "$(ROM)" $@

# src-build is phony on purpose. Making recon.hex depend on the .ihx alone
# meant an edit in ../src did not rebuild it, and the comparison then ran the
# NEW map against the OLD binary - which looks exactly like the
# reconstruction hanging.
recon.hex: src-build
	cp ../src/build/dgplus.ihx $@

src-build:
	$(MAKE) -C ../src

compare: all
	python3 compare.py
	python3 scenario.py

coverage: all
	python3 coverage.py

# needs /tmp/dg_blocks.txt from ghidra_scripts/DgBlocks.java
branches: all
	python3 branches.py

states: all
	python3 states.py

signals: all
	python3 signals.py

hw: all
	python3 hwsim.py

clean:
	rm -f orig.hex recon.hex

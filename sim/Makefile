# Build the two images the comparison needs.
#
#   make            orig.hex and recon.hex
#   make compare    run both and report
#
# Needs SDCC (for s51, the uCsim 8051 simulator) on PATH.

ROM  := ../DG-Plus V3.00- NTC #7F61 12.03.01.bin

.PHONY: all compare coverage clean
all: orig.hex recon.hex

orig.hex: $(ROM) bin2hex.py
	python3 bin2hex.py "$(ROM)" $@

recon.hex: ../src/build/dgplus.ihx
	cp $< $@

../src/build/dgplus.ihx:
	$(MAKE) -C ../src

compare: all
	python3 compare.py
	python3 scenario.py

coverage: all
	python3 coverage.py

clean:
	rm -f orig.hex recon.hex

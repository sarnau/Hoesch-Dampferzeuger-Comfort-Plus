# Build the two images the comparison needs.
#
#   make            orig.hex and recon.hex
#   make compare    run both and report
#
# Needs SDCC (for s51, the uCsim 8051 simulator) on PATH.

ROM  := ../DG-Plus V3.00- NTC #7F61 12.03.01.bin

.PHONY: all compare coverage signals src-build clean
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

signals: all
	python3 signals.py

clean:
	rm -f orig.hex recon.hex

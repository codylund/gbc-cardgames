GBDK ?= /opt/gbdk
export GBDK

.PHONY: all roms web test check
all: web

roms:
	cd games/src && sh build

web: roms
	python3 make.py

test: roms
	$(MAKE) check

check:
	cd games/src && python3 tests.py
	python3 run_tests.py

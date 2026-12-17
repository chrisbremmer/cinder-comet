GBDK_HOME ?= $(HOME)/Library/Application Support/modretro-chromatic/toolchain/.local/gbdk
PYTHON ?= $(HOME)/Library/Application Support/modretro-chromatic/toolchain/.local/pyboy-venv/bin/python
LCC = "$(GBDK_HOME)/bin/lcc"
FLAGS = -Wm-yC -Wm-yo32 -Wl-yt0x1B -Wm-ya1 -Wm-ynCINDERCOMET -Wl-m -Wl-j -Ibuild -Isrc
ROM = dist/cinder-comet.gbc
all: $(ROM)
build/art.h: $(wildcard art/*.png) art/pack.py
	mkdir -p build dist
	"$(PYTHON)" art/pack.py
$(ROM): build/art.h $(wildcard src/*)
	$(LCC) $(FLAGS) -o $@ src/*.c build/art*.c
bench: build/art.h
	$(LCC) $(FLAGS) -o build/bench.gbc tests/bench.c src/video.c src/audio.c build/art*.c
	"$(PYTHON)" tests/bench.py
.PHONY: all bench
audio:
	mkdir -p build
	$(LCC) $(FLAGS) -o build/audio_probe.gbc src/audio.c tests/audio_probe.c
	"$(PYTHON)" tests/test_audio.py
build/simulate: src/engine.c src/engine.h tools/simulate.c
	mkdir -p build
	$(CC) -std=c11 -O3 -Isrc src/engine.c tools/simulate.c -lm -o $@
sim: build/simulate
	./build/simulate
preview: all
	"$(PYTHON)" tools/preview.py
	"$(PYTHON)" -m http.server 8765 --bind 127.0.0.1 --directory build/web
.PHONY: audio sim preview
math: build/simulate
	$(CC) -std=c11 -O3 -Isrc tests/engine_test.c -lm -o build/engine_test
	./build/engine_test
	"$(PYTHON)" tests/theory.py
rom-test: all build/simulate
	"$(PYTHON)" tests/rom_math.py
seed ?= 0xdba10702UL
replay: build/art.h
	$(LCC) $(FLAGS) -DFIXED_SEED=$(seed) -o build/replay.gbc src/*.c build/art*.c
.PHONY: math rom-test replay
build/drive_sim: src/engine.c src/drive.c src/drive.h tools/drive_sim.c
	mkdir -p build
	$(CC) -std=c11 -O3 -Isrc src/engine.c src/drive.c tools/drive_sim.c -lm -o $@
drive: build/drive_sim
	$(CC) -std=c11 -O3 -Isrc src/engine.c src/drive.c tests/drive_test.c -o build/drive_test
	./build/drive_test
.PHONY: drive
check: math drive bench audio rom-test
	"$(PYTHON)" tests/cartridge.py
	"$(PYTHON)" tests/audio_release.py
	"$(PYTHON)" tests/save_test.py
	"$(PYTHON)" tests/migration.py
	"$(PYTHON)" tests/overdrive.py
	"$(PYTHON)" tests/jukebox.py
	"$(PYTHON)" tests/art_v11.py
	"$(PYTHON)" tests/pilot.py
	"$(PYTHON)" tests/tempo.py
	"$(PYTHON)" tests/visual_audit.py
reference:
	mkdir -p build
	$(CC) -std=c11 -O3 tests/cascade_ref.c -lm -o build/cascade_ref
	./build/cascade_ref
.PHONY: check reference

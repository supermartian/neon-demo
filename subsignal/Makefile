# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

CC = xcrun clang
BASE = -I. -Isrc -std=c11 -arch arm64 -mmacosx-version-min=13.0 -Wall -Wextra
CFLAGS = $(BASE) -ffast-math -Oz
FRAMEWORKS = -framework AppKit -framework CoreFoundation -framework AudioToolbox -framework CoreAudio -lobjc
STRIP = -Wl,-dead_strip,-x,-no_exported_symbols,-no_function_starts,-no_compact_unwind
LTO = -flto -Wl,-mllvm,-enable-machine-outliner=never,-mllvm,-enable-misched=0
SCENE = draw timeline alley mesh armor tether figure forest cloud fx score
HDR = src/format.h src/demo.h src/engine.h src/mesh.h compact/plan.h Makefile
OBJ = $(addprefix build/,$(addsuffix .o,$(SCENE))) build/simd.o
APP = Subsignal\ 64K.app
BIN = $(APP)/Contents/MacOS/Subsignal

.DELETE_ON_ERROR:
.PHONY: all run check clean
all: $(BIN)
	codesign --verify --strict $(APP)
	@find $(APP) -type f -exec stat -f %z {} + | awk '{s+=$$1} END {print "Signed app",s,"bytes"; exit(!s||s>64000)}'

run: all
	$(BIN)

build:
	mkdir -p $@

# Keep hot loops inlined in the full-frame NEON pass.
build/fx.o: EXTRA = -Os
build/%.o: src/%.c $(HDR) | build
	$(CC) $(CFLAGS) -flto -DNDEBUG $(EXTRA) -c $< -o $@
build/simd.o: src/simd.S Makefile | build
	$(CC) -arch arm64 -mmacosx-version-min=13.0 -c $< -o $@

# Only the host imports macOS symbols. Resolve renderer branches before packing.
build/renderer.bin: $(OBJ) compact/shader.S
	$(CC) $(CFLAGS) $(LTO) -dynamiclib -Wl,-dead_strip,-no_compact_unwind,-no_function_starts,-exported_symbol,_passes,-map,build/shader.map $^ -o $@
	imports=$$(nm -u $@) && test -z "$$imports"

build/encode: compact/encode.c compact/codec.h Makefile | build
	$(CC) $(BASE) -O3 $< -o $@

$(BIN): build/renderer.bin build/encode compact/pipeline.h compact/sign.plist src/player.c src/buffers.c Info.plist
	cd build && ./encode > scene.h
	@mkdir -p $(APP)/Contents/MacOS
	plutil -insert Shader -data "$$(base64 -i build/tail.bin)" -o $(APP)/Contents/Info.plist Info.plist
	plutil -convert binary1 $(APP)/Contents/Info.plist
	$(CC) $(CFLAGS) $(STRIP) -Ibuild src/player.c src/buffers.c $(FRAMEWORKS) -o "$@"
	codesign -fs - -o runtime --entitlements compact/sign.plist $(APP)

build/verify: tests/verify.c src/format.h Makefile | build
	$(CC) $(BASE) -O3 $< -o $@

check: all build/verify
	@bash tests/check.sh $(BIN)

clean:
	$(RM) -r build $(APP)

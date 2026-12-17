# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

CXX := xcrun clang++
PYTHON := python3
LIMIT := 1999999
FLAGS := -std=c++20 -arch arm64 -mcpu=apple-m1 -mmacosx-version-min=14.0 \
         -ffp-contract=off -fno-exceptions -fno-rtti -fno-math-errno -fobjc-arc -Ibuild
LIBS := -framework Metal -framework CoreGraphics -framework ImageIO -framework QuartzCore \
        -framework AppKit -framework AudioToolbox -lcompression -Wl,-dead_strip,-x
SRC := src/Intro.mm src/Art.S sound/PCM.S
HEADERS := $(wildcard art/*.hpp src/*.hpp sound/*.hpp sound/*.inc)
MEDIA := $(wildcard media/*.webp media/face/*.webp) media/face.txt media/Tabby.skin \
         media/Song.m4a sound/Envelopes.u8 art/scene.metal
PLAYER := dist/SixthFloor

.DELETE_ON_ERROR:
.PHONY: all run audit app check test bench continuity geometry verify validate monitor sanitize clips clean
all: $(PLAYER)

.PHONY: web web-test
web:
	sh web/build.sh

web-test: web
	node tests/web.mjs

# bake.py creates the read-only sections and their offsets as one transaction.
build/Data.hpp: $(MEDIA) tools/bake.py Makefile
	$(PYTHON) tools/bake.py

build/SixthFloor: $(SRC) $(HEADERS) build/Data.hpp Makefile
	$(CXX) $(FLAGS) -Oz -flto -Wl,-map,build/link.map $(SRC) $(LIBS) -o $@
	codesign -f -s - $@

# Only a signed, budget-checked file can reach dist/.
$(PLAYER): build/SixthFloor tools/audit.py
	$(PYTHON) tools/audit.py $< --limit $(LIMIT) --json build/size.json > /dev/null
	mkdir -p dist
	cp -p $< $@
	wc -c $@

audit: $(PLAYER)
	$(PYTHON) tools/audit.py $< --limit $(LIMIT) --simd --map build/link.map --json build/audit.json

app: $(PLAYER)
	$(PYTHON) tools/package.py

run: $(PLAYER)
	./$(PLAYER)

check: test bench continuity geometry validate

test validate verify monitor: $(PLAYER)
	./$(PLAYER) --$@

bench: build/Data.hpp
	sh tests/check.sh

continuity: $(PLAYER)
	$(PYTHON) tests/continuity.py

geometry: build/Data.hpp
	$(PYTHON) tests/check_flight.py

sanitize: build/Data.hpp
	$(CXX) $(FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all $(SRC) $(LIBS) -o build/Sanitized
	./build/Sanitized --test

clips: $(PLAYER)
	$(PYTHON) tools/clips.py

clean:
	$(RM) -r build dist

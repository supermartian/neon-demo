# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

.PHONY: all subsignal sixth-floor check clean
all: subsignal sixth-floor

subsignal sixth-floor:
	$(MAKE) -C $@

check:
	$(MAKE) -C subsignal check
	$(MAKE) -C sixth-floor check

clean:
	$(MAKE) -C subsignal clean
	$(MAKE) -C sixth-floor clean

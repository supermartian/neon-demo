#!/bin/bash
# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

set -euo pipefail

# Check the signed host for direct file and process creation imports.
imports=$(nm -u "$1")
if grep -E '^_(open(at)?|fopen|freopen|creat|mk[a-z]*temp|unlink|posix_spawnp?|exec[a-z]*|fork|system|popen)($|\$)' <<< "$imports"; then
    exit 1
fi

# Stream the actual app's output. Include the first frame of the next loop.
{ "$1" --pcm && "$1" --raw 60 && "$1" --frame 96; } | build/verify

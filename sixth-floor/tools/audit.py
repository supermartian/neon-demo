#!/usr/bin/env python3
# Copyright (c) 2026 Yuzhong Wen
# SPDX-License-Identifier: MIT

"""Read-only signed size and section audit for thin arm64 macOS executables."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re
import struct
import subprocess
import sys

def check(ok, message):
    if not ok:
        raise ValueError(message)

def inspect(path):
    blob = path.read_bytes()
    magic, cpu, _, kind, count, size = struct.unpack_from("<6I", blob)
    check((magic, cpu, kind) == (0xfeedfacf, 0x100000c, 2), "expected thin arm64 MH_EXECUTE")
    pos, end = 32, 32 + size
    check(end <= len(blob), "truncated load commands")
    segments, signature = [], None
    spans = []
    name = lambda raw: raw.partition(b"\0")[0].decode("ascii")
    for _ in range(count):
        cmd, length = struct.unpack_from("<II", blob, pos)
        check(length >= 8 and length % 8 == 0 and pos+length <= end, "bad command length")
        if cmd == 0x19:
            seg, _, vm, start, used, _, prot, n = struct.unpack_from("<16s4Q3I", blob, pos+8)
            check(start+used <= len(blob) and length == 72+80*n, "bad segment")
            check(prot & 6 != 6, "writable and executable segment")
            sections = {}
            last = end if name(seg) == "__TEXT" else start
            for j in range(n):
                p = pos+72+j*80
                label = name(blob[p:p+16])
                address, nbytes, off = struct.unpack_from("<QQI", blob, p+32)
                flags, = struct.unpack_from("<I", blob, p+64)
                zero = (flags & 255) in (1, 12, 18)
                spans.append((address,address+nbytes,label,zero))
                if zero:  # S_ZEROFILL, S_GB_ZEROFILL, S_THREAD_LOCAL_ZEROFILL
                    continue
                if nbytes:
                    check(start <= off <= off+nbytes <= start+used, "section outside segment")
                    last = max(last, off + nbytes)
                    sections[label] = nbytes
            row = dict(name=name(seg), file=used, vm=vm, sections=sections)
            if sections:
                row["trailing_file_gap"] = start+used-last
            segments.append(row)
        elif cmd == 0x1d:
            check(length == 16, "bad signature command")
            offset, signature = struct.unpack_from("<II", blob, pos+8)
            check(signature > 0 and offset+signature <= len(blob), "bad signature range")
        pos += length
    check(pos == end and signature, "missing signature or invalid load commands")
    subprocess.run(["codesign","--verify","--strict",str(path)], check=True)
    return dict(bytes=len(blob), signature_bytes=signature, segments=segments), spans

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("file", type=Path)
    ap.add_argument("--limit", type=int)
    ap.add_argument("--simd", action="store_true")
    ap.add_argument("--map", type=Path, help="matching ld -map file")
    ap.add_argument("--json", type=Path)
    a = ap.parse_args()
    path = a.file.resolve()
    report, spans = inspect(path)
    if a.simd:
        asm = subprocess.check_output(["xcrun","otool","-tv",str(path)], text=True)
        ops = re.findall(r"^\s*[0-9a-f]+\s+([a-z0-9]+\.\d+[bhsd])\s", asm, re.M)
        report["static_vector_ops"] = dict(Counter(ops).most_common())
    if a.map:
        text = a.map.read_text().split("# Symbols:")[-1].split("# Dead Stripped Symbols:")[0]
        items = re.findall(r"^(0x\w+)\s+(0x\w+)\s+\[.*?\]\s+(.+)$", text, re.M)
        by_kind = {"file_symbols": [], "zerofill_symbols": [], "unmapped_symbols": []}
        for address, size, label in items:
            addr, n = int(address,16), int(size,16)
            if n == 0:
                continue
            for start, stop, section, zero in spans:
                if start <= addr and addr+n <= stop:
                    by_kind["zerofill_symbols" if zero else "file_symbols"].append((n,section,label))
                    break
            else:
                by_kind["unmapped_symbols"].append((n,"?",label))
        for group, values in by_kind.items():
            report[group] = sorted(values,reverse=True)[:12]
    if a.limit is not None:
        report["spare"] = a.limit-report["bytes"]
    output = json.dumps(report, indent=2, ensure_ascii=False)
    if a.json:
        check(a.json.resolve() != path, "choose a separate report path")
        a.json.write_text(output+"\n")
    print(output)
    if report.get("spare",0) < 0:
        sys.exit(f"over budget by {-report['spare']} B")

if __name__ == "__main__":
    main()

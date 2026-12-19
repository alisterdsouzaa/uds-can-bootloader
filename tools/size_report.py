#!/usr/bin/env python3
"""Print a clean Flash & RAM utilization bar from GNU `size` output."""
from __future__ import annotations

import argparse
import subprocess
import sys


def make_bar(used: int, total: int, width: int = 36) -> str:
    pct = (100.0 * used / total) if total > 0 else 0.0
    filled = min(width, int(round(width * used / total))) if total > 0 else 0
    return f"[{'=' * filled}{'-' * (width - filled)}] {pct:5.1f}% ({used} / {total} B)"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--size-tool", required=True)
    ap.add_argument("--name", required=True)
    ap.add_argument("--flash-max", type=int, required=True)
    ap.add_argument("--ram-max", type=int, required=True)
    ap.add_argument("elf")
    args = ap.parse_args()

    out = subprocess.check_output([args.size_tool, args.elf], text=True)
    lines = [ln.strip() for ln in out.splitlines() if ln.strip()]
    if len(lines) < 2:
        print(out)
        return 0

    cols = lines[1].split()
    text_b, data_b, bss_b = int(cols[0]), int(cols[1]), int(cols[2])
    flash_used = text_b + data_b
    ram_used = data_b + bss_b

    print(f"\n=== {args.name} ===")
    print(f"  FLASH : {make_bar(flash_used, args.flash_max)}")
    print(f"  RAM   : {make_bar(ram_used, args.ram_max)}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""
Architecture guard: verifies that boot/ and shared/ NEVER include MCU/vendor headers.
Run via `make check-isolation` or automatically in GitHub Actions CI.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
CHECK_DIRS = [REPO_ROOT / "shared", REPO_ROOT / "boot"]

FORBIDDEN_INCLUDE_RE = re.compile(
    r'^\s*#\s*include\s*[<"]([^>"]*(?:stm32|cmsis|core_cm|driverlib|ti/|msp|tm4c|hal_|host_sim)[^>"]*)[>"]',
    re.IGNORECASE,
)


def main() -> int:
    violations: list[str] = []
    for base in CHECK_DIRS:
        for path in sorted(base.rglob("*")):
            if path.suffix not in (".c", ".h"):
                continue
            for lineno, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                m = FORBIDDEN_INCLUDE_RE.match(line)
                if m:
                    rel = path.relative_to(REPO_ROOT)
                    violations.append(f"  {rel}:{lineno}: forbidden HW include '{m.group(1)}'")

    if violations:
        print("[check_isolation] FAILED — hardware dependency leaked into boot/ or shared/:")
        for v in violations:
            print(v)
        return 1

    print("[check_isolation] PASSED — boot/ and shared/ have zero MCU/vendor dependencies.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

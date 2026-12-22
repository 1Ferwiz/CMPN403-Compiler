#!/usr/bin/env python3
"""Golden tests for quadruple generation.

tests/ir/NAME.core is compiled and the quadruple listing (everything from the
first "[" section header) must equal tests/ir/NAME.expected exactly.
Also checks that erroneous programs never print quadruples.
"""

import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

ERROR_CASES = [
    ("semantic error prints no quadruples", "int x = \"s\";\n"),
    ("flow error prints no quadruples", "int x;\nint y = x;\n"),
    ("syntax error prints no quadruples", "int x = ;\n"),
]


def listing(stdout):
    """The quadruple section: after the "Quadruples:" header, before the summary."""
    start = stdout.find("Quadruples:\n")
    end = stdout.find("\nCompilation")
    if start < 0 or end < 0:
        return ""
    return stdout[start + len("Quadruples:\n"):end]


def main():
    compiler = Path(sys.argv[1] if len(sys.argv) > 1 else "build/compiler").resolve()
    directory = Path(__file__).resolve().parent / "ir"
    passed = total = 0

    for source in sorted(directory.glob("*.core")):
        total += 1
        expected = source.with_suffix(".expected").read_text()
        result = subprocess.run([str(compiler), str(source)], capture_output=True, text=True, timeout=10)
        ok = result.returncode == 0 and listing(result.stdout) == expected
        print(f"{'PASS' if ok else 'FAIL'} {source.stem}")
        if ok:
            passed += 1
        else:
            print(f"  exit={result.returncode} stderr={result.stderr!r}")
            print("  --- got ---")
            print(listing(result.stdout))

    with TemporaryDirectory(prefix="corelang-ir-") as tmp:
        path = Path(tmp) / "bad.core"
        for name, text in ERROR_CASES:
            total += 1
            path.write_text(text)
            result = subprocess.run([str(compiler), str(path)], capture_output=True, text=True, timeout=10)
            ok = result.returncode == 1 and listing(result.stdout) == "" and "(CLASS" not in result.stdout
            print(f"{'PASS' if ok else 'FAIL'} {name}")
            passed += int(ok)

    print(f"\n{passed}/{total} quadruple tests passed.")
    return 0 if passed == total else 1


if __name__ == "__main__":
    raise SystemExit(main())

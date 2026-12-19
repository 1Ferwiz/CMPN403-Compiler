#!/usr/bin/env python3
"""Exercise Phase II declaration checks in the compiler's normal mode."""

import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


CASES = (
    ("duplicate variable", "int x;\nfloat x;\n", 2),
    ("nested variable shadowing", "int x;\n{ float x; }\n", None),
    ("constant and variable collision", "const int x = 1;\nint x;\n", 2),
    ("parameter and local collision", "int f(int x) {\n    int x;\n    return x;\n}\n", 2),
    ("nested parameter shadowing", "int f(int x) {\n    { int x = 2; }\n    return x;\n}\n", None),
    ("repeated parameter", "int f(int x, float x) { return x; }\n", 1),
    ("method parameter and local collision",
     "class Box {\n    void set(int x) { int x; }\n};\n", 2),
    ("constructor parameter and local collision",
     "class Box {\n    Box(int x) { int x; }\n};\n", 2),
    ("separate for and enclosing scopes",
     "for (int x = 0; x < 1; x++) {}\nint x;\n", None),
)


def main():
    compiler = Path(sys.argv[1] if len(sys.argv) > 1 else "build/compiler").resolve()
    passed = 0

    with TemporaryDirectory(prefix="corelang-phase2-") as directory:
        source_path = Path(directory) / "declarations.core"

        for name, source, duplicate_line in CASES:
            source_path.write_text(source, encoding="utf-8")
            result = subprocess.run(
                [str(compiler), str(source_path)],
                capture_output=True,
                text=True,
                timeout=10,
            )

            errors = [line for line in result.stderr.splitlines() if " error at " in line]
            if duplicate_line is None:
                ok = (
                    result.returncode == 0
                    and "Semantic analysis successful." in result.stdout
                    and not errors
                )
            else:
                # Exactly one error, at the duplicate, however many warnings
                # (unused variables) accompany it.
                prefix = f"Semantic error at line {duplicate_line}, column "
                ok = (
                    result.returncode == 1
                    and len(errors) == 1
                    and errors[0].startswith(prefix)
                    and errors[0].endswith("duplicate declaration of 'x'")
                )

            print(f"{'PASS' if ok else 'FAIL'} {name}")
            if ok:
                passed += 1
            else:
                print(f"  exit={result.returncode}")
                print(f"  stdout={result.stdout!r}")
                print(f"  stderr={result.stderr!r}")

    print(f"\n{passed}/{len(CASES)} Phase II declaration tests passed.")
    return 0 if passed == len(CASES) else 1


if __name__ == "__main__":
    raise SystemExit(main())

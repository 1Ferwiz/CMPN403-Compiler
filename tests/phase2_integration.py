#!/usr/bin/env python3
"""End-to-end CLI and GUI-logic tests (no display needed)."""

import json
import os
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
COMPILER = os.path.join(ROOT, "build", "compiler")
sys.path.insert(0, os.path.join(ROOT, "gui"))
import app  # noqa: E402


def run(source, *flags):
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "t.core")
        with open(path, "w") as f:
            f.write(source)
        p = subprocess.run([COMPILER, *flags, path], capture_output=True, text=True, timeout=20)
    return p


def js(source):
    p = run(source, "--json")
    return p.returncode, json.loads(p.stdout)


class CliTests(unittest.TestCase):
    def test_valid_text_sections(self):
        p = run("int a = 1; int b = a + 2; b = b * 3;")
        self.assertEqual(p.returncode, 0, p.stderr)
        for s in ("Symbol table:", "Quadruples:", "Compilation successful"):
            self.assertIn(s, p.stdout)

    def test_syntax_only(self):
        p = run("int a = 1;", "--syntax-only")
        self.assertEqual(p.returncode, 0)
        self.assertIn("Parsing successful", p.stdout)

    def test_multiple_syntax_errors_with_recovery(self):
        p = run("int a = ;\nint b = 2;\nb = = 3;\nint c = 4;\n")
        self.assertEqual(p.returncode, 1)
        self.assertGreaterEqual(p.stderr.count("Syntax error"), 2)
        self.assertNotIn("Quadruples:", p.stdout)

    def test_partial_symbols_after_recovery(self):
        src = "int first; int bad = ; int last; int last;"
        code, r = js(src)
        self.assertEqual(code, 1)
        self.assertFalse(r["complete"])
        self.assertEqual([s["name"] for s in r["symbols"]], ["first", "last"])
        self.assertEqual({d["phase"] for d in r["diagnostics"]}, {"syntax", "semantic"})
        self.assertEqual(r["quadruples"], [])
        self.assertTrue(all(s["used"] is None for s in r["symbols"]))
        text = run(src).stdout
        self.assertIn("Symbol table (partial", text)
        self.assertNotIn("unused", text)
        self.assertNotIn("Semantic error", run(src, "--syntax-only").stderr)

    def test_partial_symbols_at_eof(self):
        code, r = js("int first; int broken =")
        self.assertEqual(code, 1)
        self.assertEqual([s["name"] for s in r["symbols"]], ["first"])
        self.assertEqual(r["quadruples"], [])

    def test_bad_signature_is_skipped(self):
        code, r = js("int bad(int ) { return missing; } int good;")
        self.assertEqual(code, 1)
        self.assertEqual([s["name"] for s in r["symbols"]], ["good"])
        self.assertTrue(all(d["phase"] == "syntax" for d in r["diagnostics"]))

    def test_lexical_plus_syntax(self):
        p = run("int a = 1 @;\nint b = ;\n")
        self.assertEqual(p.returncode, 1)
        self.assertIn("line 1", p.stderr)
        self.assertIn("line 2", p.stderr)

    def test_semantic_errors_suppress_ir(self):
        p = run("int a = 1; int a = 2; b = 3;")
        self.assertEqual(p.returncode, 1)
        self.assertIn("not generated", p.stdout)
        self.assertIn("Semantic error", p.stderr)

    def test_warnings_keep_exit_zero(self):
        p = run("int unused = 1;")
        self.assertEqual(p.returncode, 0)
        self.assertIn("warning", p.stderr.lower())

    def test_use_before_init(self):
        p = run("int a; int b = a;")
        self.assertIn("initialized", p.stderr)

    def test_bad_usage(self):
        p = subprocess.run([COMPILER], capture_output=True, text=True)
        self.assertEqual(p.returncode, 1)
        p = subprocess.run([COMPILER, "/nonexistent.core"], capture_output=True, text=True)
        self.assertEqual(p.returncode, 1)

    def test_widening_quad(self):
        _, r = js("int i = 2; float f = i;")
        self.assertIn("I2F", [q["op"] for q in r["quadruples"]])

    def test_narrowing_rejected(self):
        code, r = js("float f = 1.5; int i = f;")
        self.assertEqual(code, 1)
        self.assertEqual(r["status"], "failed")

    def test_short_circuit_has_labels(self):
        _, r = js("bool a = true; bool b = false; bool c = a && b;")
        ops = [q["op"] for q in r["quadruples"]]
        self.assertTrue(any(o.startswith("J") or o == "LABEL" for o in ops), ops)

    def test_defaults_and_single_statement_if(self):
        source = "int add(int a,int b=10){if(a>0)return a+b;else return b;} int x=add(1);"
        report = app.run_compiler(COMPILER, source)
        self.assertEqual(report["status"], "ok", report["diagnostics"])
        signature = next(row[3] for row in app.symbol_rows(report) if row[1] == "add")
        self.assertEqual(signature, "int(int, int = 10)")
        args = [q["arg1"] for q in report["quadruples"] if q["op"] == "ARG"]
        self.assertEqual(args, ["1", "10"])
        self.assertTrue(any(q["op"] == "JMP_IF_FALSE" for q in report["quadruples"]))

    def test_defaultable_uninitialized_argument(self):
        source = "float x=5.5; int y; void func(float a,float p=9.5){return;} func(9,y);"
        code, report = js(source)
        self.assertEqual(code, 1)
        errors = [d for d in report["diagnostics"] if d["severity"] == "error"]
        self.assertEqual(len(errors), 1)
        self.assertIn("variable 'y' is used before it is initialized", errors[0]["message"])
        self.assertEqual(report["quadruples"], [])

    CLASS_SRC = """
class Counter {
    int n;
    Counter(int start) { this.n = start; }
    void inc() { this.n = this.n + 1; }
    int get() { return this.n; }
};
Counter c(5);
c.inc();
int v = c.get();
"""

    def test_class_program(self):
        code, r = js(self.CLASS_SRC)
        self.assertEqual(code, 0, r["diagnostics"])
        kinds = {s["kind"] for s in r["symbols"]}
        self.assertTrue({"class", "object", "method"} <= kinds, kinds)
        ops = {q["op"] for q in r["quadruples"]}
        self.assertTrue({"CLASS", "CALL_CTOR", "CALL_METHOD"} <= ops, ops)

    def test_unknown_member(self):
        p = run("class A { int x; };\nA a;\na.y = 1;\na.m();\nB b;\n")
        self.assertEqual(p.returncode, 1)
        self.assertGreaterEqual(p.stderr.count("Semantic error"), 3)

    def test_method_arg_checks(self):
        p = run("class A { void f(int x) { } };\nA a;\na.f();\na.f(\"s\");\n")
        self.assertEqual(p.returncode, 1)
        self.assertGreaterEqual(p.stderr.count("Semantic error"), 2)


class JsonTests(unittest.TestCase):
    def test_schema_and_agreement_with_text(self):
        with open(os.path.join(ROOT, "examples", "demo.core")) as f:
            src = f.read()
        code, r = js(src)
        self.assertEqual(code, 0)
        self.assertEqual(r["schemaVersion"], 1)
        self.assertEqual(r["status"], "ok")
        self.assertTrue(r["complete"])
        text = run(src).stdout
        self.assertEqual(len(r["quadruples"]), len(app.quad_rows(r)))
        for s in r["symbols"]:
            self.assertIn(s["displayName"], text)
        listing = text.split("Quadruples:\n", 1)[1].split("\nCompilation", 1)[0]
        self.assertGreaterEqual(len(listing.strip().splitlines()), len(r["quadruples"]))

    def test_failed_report(self):
        code, r = js("int a = ;")
        self.assertEqual(code, 1)
        self.assertEqual(r["status"], "failed")
        self.assertFalse(r["complete"])
        self.assertEqual(r["quadruples"], [])
        self.assertEqual(r["diagnostics"][0]["phase"], "syntax")

    def test_examples(self):
        for name, expected in (("demo.core", 0), ("invalid.core", 1), ("semantic_errors.core", 1)):
            p = subprocess.run([COMPILER, os.path.join(ROOT, "examples", name)],
                               capture_output=True, text=True)
            self.assertEqual(p.returncode, expected, name)


class GuiLogicTests(unittest.TestCase):
    def test_run_valid_and_invalid(self):
        r = app.run_compiler(COMPILER, "int a = 1; a = a + 1;")
        self.assertEqual(r["status"], "ok")
        self.assertIn("Compilation successful", app.format_diagnostics(r))
        r = app.run_compiler(COMPILER, "int a = ;")
        self.assertEqual(r["status"], "failed")
        self.assertIn("Syntax error at line 1", app.format_diagnostics(r))
        self.assertEqual(app.quad_rows(r), [])

    def test_tables(self):
        r = app.run_compiler(COMPILER, "int a = 1;")
        self.assertEqual(len(app.symbol_rows(r)[0]), len(app.SYMBOL_COLUMNS))
        self.assertEqual(len(app.quad_rows(r)[0]), len(app.QUAD_COLUMNS))

    def test_extended_language_report(self):
        source = r'''char ch = '\n'; int x = 5; int old = x++; int latest = ++x;'''
        report = app.run_compiler(COMPILER, source)
        self.assertEqual(report["status"], "ok", report["diagnostics"])
        self.assertIn("char", [row[3] for row in app.symbol_rows(report)])
        rows = app.quad_rows(report)
        self.assertIn("'\\n'", [row[3] for row in rows])
        self.assertEqual([row[2] for row in rows].count("ADD"), 2)

    def test_extended_language_errors(self):
        cases = [("char c = 'AB';", "lexical"),
                 ('string s = "a"; s += "b";', "semantic"),
                 ("const int x = 1; int y = ++x;", "semantic")]
        for source, phase in cases:
            with self.subTest(source=source):
                code, report = js(source)
                self.assertEqual(code, 1)
                self.assertEqual(report["quadruples"], [])
                self.assertIn(phase, [d["phase"] for d in report["diagnostics"]])

    def test_missing_compiler(self):
        with self.assertRaises(app.CompileFailure):
            app.run_compiler("/no/such/compiler", "int a;")

    def test_not_json_and_bad_exit(self):
        with tempfile.TemporaryDirectory() as tmp:
            for body, label in (("echo hi", "json"), ("exit 3", "exit")):
                fake = os.path.join(tmp, label)
                with open(fake, "w") as f:
                    f.write("#!/bin/sh\n" + body + "\n")
                os.chmod(fake, 0o755)
                with self.assertRaises(app.CompileFailure):
                    app.run_compiler(fake, "int a;")

    def test_timeout_and_cleanup(self):
        with tempfile.TemporaryDirectory() as tmp:
            fake = os.path.join(tmp, "slow")
            with open(fake, "w") as f:
                f.write("#!/bin/sh\nsleep 5\n")
            os.chmod(fake, 0o755)
            before = set(os.listdir(tempfile.gettempdir()))
            with self.assertRaises(app.CompileFailure):
                app.run_compiler(fake, "int a;", timeout=1)
            leaked = [n for n in set(os.listdir(tempfile.gettempdir())) - before
                      if n.startswith("corelang_")]
            self.assertEqual(leaked, [])

    def test_stale_results_dropped(self):
        import threading
        got = []
        done = threading.Event()

        def deliver(gen, report, error):
            got.append(gen)
            done.set()

        c = app.Controller(lambda: COMPILER, deliver)
        c.start("int a = 1;")
        last = c.start("int b = 2;")
        done.wait(10)
        import time
        time.sleep(1)
        self.assertIn(last, got)
        self.assertEqual(got.count(last), 1)


if __name__ == "__main__":
    if not os.path.isfile(COMPILER):
        sys.exit("Build the compiler first: make")
    unittest.main(verbosity=1)

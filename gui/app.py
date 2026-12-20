"""CoreLang GUI: a small Tkinter front end for the compiler.

The compiler is run as a subprocess with --json on an owned temporary file.
All non-display logic lives in CompilerRunner / helper functions so it can be
tested without a display (see tests/phase2_integration.py). Tkinter is imported
only when the window is created.
"""

import json
import os
import queue
import subprocess
import sys
import tempfile
import threading

SCHEMA_VERSION = 1
DEFAULT_TIMEOUT = 15
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_COMPILER = os.path.join(ROOT, "build", "compiler")


class CompileFailure(Exception):
    """The compiler could not be run or produced unusable output."""


def run_compiler(compiler, source, timeout=DEFAULT_TIMEOUT):
    """Compile `source` text and return the parsed JSON report (a dict)."""
    if not compiler or not os.path.isfile(compiler):
        raise CompileFailure("Compiler not found: %s" % (compiler or "(none)"))
    if not os.access(compiler, os.X_OK):
        raise CompileFailure("Compiler is not executable: %s" % compiler)
    fd, path = tempfile.mkstemp(suffix=".core", prefix="corelang_")
    try:
        with os.fdopen(fd, "w", encoding="utf-8", newline="") as handle:
            handle.write(source)
        try:
            proc = subprocess.run([compiler, "--json", path], capture_output=True,
                                  text=True, timeout=timeout)
        except subprocess.TimeoutExpired:
            raise CompileFailure("Compiler timed out after %d seconds." % timeout)
        except OSError as exc:
            raise CompileFailure("Could not start compiler: %s" % exc)
    finally:
        try:
            os.remove(path)
        except OSError:
            pass
    if proc.returncode not in (0, 1):
        detail = proc.stderr.strip() or "exit code %d" % proc.returncode
        raise CompileFailure("Compiler failed: %s" % detail)
    try:
        report = json.loads(proc.stdout)
    except ValueError as exc:
        raise CompileFailure("Compiler produced invalid JSON: %s" % exc)
    return validate_report(report)


def validate_report(report):
    if not isinstance(report, dict):
        raise CompileFailure("Report is not a JSON object.")
    if report.get("schemaVersion") != SCHEMA_VERSION:
        raise CompileFailure("Unsupported report schema version: %r" % report.get("schemaVersion"))
    for key in ("status", "summary", "diagnostics", "symbols", "quadruples"):
        if key not in report:
            raise CompileFailure("Report is missing '%s'." % key)
    return report


def format_diagnostics(report):
    lines = []
    for d in report["diagnostics"]:
        begin = d.get("span", {}).get("begin", {})
        phase = {"flow": "semantic"}.get(d["phase"], d["phase"]).capitalize()
        kind = "error" if d["severity"] == "error" else "warning"
        lines.append("%s %s at line %s, column %s: %s" % (
            phase, kind, begin.get("line", "?"), begin.get("column", "?"), d["message"]))
    s = report["summary"]
    lines.append("")
    lines.append("%s: %d errors, %d warnings." % (
        "Compilation successful" if report["status"] == "ok" else "Compilation failed",
        s["errors"], s["warnings"]))
    return "\n".join(lines)


SYMBOL_COLUMNS = ("ID", "Name", "Kind", "Type", "Scope", "Line:Col")


def symbol_rows(report):
    return [(s["id"], s.get("displayName", s["name"]), s["kind"], s["type"],
             s["scope"], "%s:%s" % (s["line"], s["column"])) for s in report["symbols"]]


QUAD_COLUMNS = ("#", "Region", "Op", "Arg1", "Arg2", "Result")


def quad_rows(report):
    return [(i + 1, q["region"], q["op"], q["arg1"], q["arg2"], q["result"])
            for i, q in enumerate(report["quadruples"])]


class Controller:
    """Runs compiles on a worker thread; only the newest run may deliver results."""

    def __init__(self, compiler_getter, deliver):
        self._compiler = compiler_getter
        self._deliver = deliver  # called from the worker; must hop to the UI thread
        self._lock = threading.Lock()
        self._generation = 0

    def start(self, source):
        with self._lock:
            self._generation += 1
            generation = self._generation
        compiler = self._compiler()
        threading.Thread(target=self._work, args=(generation, compiler, source),
                         daemon=True).start()
        return generation

    def _work(self, generation, compiler, source):
        try:
            result = (run_compiler(compiler, source), None)
        except CompileFailure as exc:
            result = (None, str(exc))
        except Exception as exc:  # never let the worker die silently
            result = (None, "Unexpected error: %s" % exc)
        with self._lock:
            if generation != self._generation:
                return  # a newer run superseded this one
        self._deliver(generation, *result)


def main():
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    root = tk.Tk()
    root.title("CoreLang Compiler")
    root.geometry("1100x760")
    results = queue.Queue()
    compiler_var = tk.StringVar(value=DEFAULT_COMPILER)
    status_var = tk.StringVar(value="Ready")

    top = ttk.Frame(root, padding=6)
    top.pack(fill="x")
    ttk.Button(top, text="Open...", command=lambda: open_file()).pack(side="left")
    compile_btn = ttk.Button(top, text="Compile", command=lambda: compile_now())
    compile_btn.pack(side="left", padx=6)
    ttk.Label(top, text="Compiler:").pack(side="left", padx=(12, 2))
    ttk.Entry(top, textvariable=compiler_var, width=44).pack(side="left")
    ttk.Button(top, text="Browse...", command=lambda: pick_compiler()).pack(side="left", padx=4)

    panes = ttk.PanedWindow(root, orient="vertical")
    panes.pack(fill="both", expand=True, padx=6)
    editor = tk.Text(panes, font=("Courier", 11), undo=True, wrap="none", height=14)
    panes.add(editor, weight=3)
    tabs = ttk.Notebook(panes)
    panes.add(tabs, weight=3)

    diag_text = tk.Text(tabs, font=("Courier", 10), state="disabled", wrap="none")
    tabs.add(diag_text, text="Diagnostics")

    def make_table(title, columns):
        frame = ttk.Frame(tabs)
        tree = ttk.Treeview(frame, columns=columns, show="headings")
        for c in columns:
            tree.heading(c, text=c)
            tree.column(c, width=90, anchor="w")
        bar = ttk.Scrollbar(frame, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=bar.set)
        tree.pack(side="left", fill="both", expand=True)
        bar.pack(side="right", fill="y")
        tabs.add(frame, text=title)
        return tree

    sym_tree = make_table("Symbol table", SYMBOL_COLUMNS)
    quad_tree = make_table("Quadruples", QUAD_COLUMNS)
    ttk.Label(root, textvariable=status_var, anchor="w").pack(fill="x", padx=6, pady=4)

    def set_diag(text):
        diag_text.configure(state="normal")
        diag_text.delete("1.0", "end")
        diag_text.insert("1.0", text)
        diag_text.configure(state="disabled")

    def deliver(generation, report, error):
        results.put((generation, report, error))
        root.after_idle(poll)

    controller = Controller(lambda: compiler_var.get().strip(), deliver)
    current = {"gen": 0}

    def poll():
        while True:
            try:
                generation, report, error = results.get_nowait()
            except queue.Empty:
                return
            if generation != current["gen"]:
                continue
            compile_btn.configure(state="normal")
            sym_tree.delete(*sym_tree.get_children())
            quad_tree.delete(*quad_tree.get_children())
            if error:
                set_diag(error)
                status_var.set("Error")
                continue
            set_diag(format_diagnostics(report))
            for row in symbol_rows(report):
                sym_tree.insert("", "end", values=row)
            for row in quad_rows(report):
                quad_tree.insert("", "end", values=row)
            status_var.set("Compilation successful" if report["status"] == "ok"
                           else "Compilation failed")

    def compile_now():
        compile_btn.configure(state="disabled")
        status_var.set("Compiling...")
        current["gen"] = controller.start(editor.get("1.0", "end-1c"))

    def open_file():
        path = filedialog.askopenfilename(filetypes=[("CoreLang", "*.core"), ("All", "*.*")])
        if not path:
            return
        try:
            with open(path, encoding="utf-8") as handle:
                text = handle.read()
        except (OSError, UnicodeDecodeError) as exc:
            messagebox.showerror("Open failed", str(exc))
            return
        editor.delete("1.0", "end")
        editor.insert("1.0", text)

    def pick_compiler():
        path = filedialog.askopenfilename(title="Select compiler binary")
        if path:
            compiler_var.set(path)

    root.mainloop()


if __name__ == "__main__":
    sys.exit(main())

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
    import re
    import tkinter as tk
    from tkinter import filedialog, font, messagebox, ttk

    root = tk.Tk()
    root.title("CoreLang Compiler | Christmas Edition")
    width = min(1320, root.winfo_screenwidth() - 48)
    height = min(850, root.winfo_screenheight() - 90)
    root.geometry(f"{width}x{height}")
    root.minsize(min(940, width), min(580, height))

    pine = "#143C32"
    dark = "#102B24"
    editor_bg = "#10251F"
    editor_header = "#1C4438"
    snow = "#F8F5ED"
    white = "#FFFEFA"
    ink = "#203A32"
    muted = "#67786F"
    cranberry = "#C4384E"
    gold = "#F4CB79"
    mint = "#AFDCC4"

    root.configure(background=dark)
    installed_fonts = set(font.families(root))
    sans = next((name for name in ("Inter", "Segoe UI", "DejaVu Sans", "Arial")
                 if name in installed_fonts), "TkDefaultFont")
    mono = next((name for name in ("Cascadia Code", "JetBrains Mono", "Consolas", "DejaVu Sans Mono")
                 if name in installed_fonts), "TkFixedFont")
    root.option_add("*Font", (sans, 10))

    style = ttk.Style(root)
    style.theme_use("clam")
    style.configure("Toolbar.TButton", background="#285447", foreground=snow,
                    borderwidth=0, padding=(12, 8), font=(sans, 10, "bold"))
    style.map("Toolbar.TButton", background=[("active", "#376A58"), ("pressed", pine)])
    style.configure("Compile.TButton", background=cranberry, foreground="#FFFFFF",
                    borderwidth=0, padding=(20, 9), font=(sans, 10, "bold"))
    style.map("Compile.TButton", background=[("disabled", "#5B6158"),
              ("pressed", "#A72B40"), ("active", "#DF4960")],
              foreground=[("disabled", "#D7DDD5")])
    style.configure("Compiler.TEntry", background="#285447", fieldbackground="#193C32",
                    foreground=snow, insertcolor=snow, bordercolor="#476C59",
                    lightcolor="#476C59", darkcolor="#476C59", padding=7)
    style.configure("Workspace.TPanedwindow", background=dark, sashwidth=9)
    style.configure("Result.TNotebook", background=snow, borderwidth=0, padding=0)
    style.configure("Result.TNotebook.Tab", background="#E7EEE5", foreground="#36584A",
                    padding=(10, 9), font=(sans, 10, "bold"), borderwidth=0)
    style.map("Result.TNotebook.Tab", background=[("selected", pine), ("active", "#D2E3D8")],
              foreground=[("selected", snow)])
    style.configure("Result.Treeview", background=white, fieldbackground=white,
                    foreground=ink, borderwidth=0, rowheight=29, font=(mono, 9))
    style.configure("Result.Treeview.Heading", background="#DDE9DD", foreground=pine,
                    relief="flat", padding=(6, 8), font=(sans, 9, "bold"))
    style.map("Result.Treeview", background=[("selected", "#24634C")],
              foreground=[("selected", "#FFFFFF")])
    for direction in ("Vertical", "Horizontal"):
        style.configure(f"Editor.{direction}.TScrollbar", background="#325649",
                        troughcolor=editor_bg, bordercolor=editor_bg, arrowsize=12,
                        lightcolor="#325649", darkcolor="#325649")
        style.configure(f"Result.{direction}.TScrollbar", background="#CFDED2",
                        troughcolor=snow, bordercolor=snow, arrowsize=12,
                        lightcolor="#CFDED2", darkcolor="#CFDED2")

    results = queue.Queue()
    compiler_var = tk.StringVar(value=DEFAULT_COMPILER)
    status_var = tk.StringVar(value="Ready to compile")
    file_var = tk.StringVar(value="holiday.core  (example)")
    cursor_var = tk.StringVar(value="Ln 1, Col 1")

    # Header illustration, drawn with Tk so it works with the existing dependencies.
    header = tk.Frame(root, background=pine)
    header.pack(fill="x")
    logo = tk.Canvas(header, width=62, height=64, background=pine, highlightthickness=0)
    logo.pack(side="left", padx=(19, 12), pady=12)
    logo.create_oval(4, 6, 58, 60, fill=cranberry, outline=gold, width=2)
    logo.create_line(24, 24, 15, 33, 24, 42, fill=snow, width=3, capstyle="round")
    logo.create_line(39, 24, 48, 33, 39, 42, fill=snow, width=3, capstyle="round")
    logo.create_line(35, 22, 28, 44, fill=gold, width=2, capstyle="round")
    brand = tk.Frame(header, background=pine)
    brand.pack(side="left")
    tk.Label(brand, text="CoreLang", background=pine, foreground=snow,
             font=(sans, 25, "bold"), anchor="w").pack(anchor="w")
    tk.Label(brand, text="CHRISTMAS EDITION  /  COMPILER STUDIO", background=pine,
             foreground=gold, font=(sans, 9, "bold")).pack(anchor="w")

    art = tk.Canvas(header, width=260, height=82, background=pine, highlightthickness=0)
    art.pack(side="right", padx=(8, 20))
    for x, y, size in ((18, 33, 5), (58, 14, 3), (91, 51, 4), (241, 22, 5),
                       (229, 61, 3), (118, 18, 2)):
        art.create_line(x-size, y, x+size, y, fill=mint, width=1)
        art.create_line(x, y-size, x, y+size, fill=mint, width=1)
    for x, y, color in ((43, 52, cranberry), (81, 31, gold)):
        art.create_line(x, 0, x, y-8, fill=mint)
        art.create_oval(x-8, y-8, x+8, y+8, fill=color, outline=snow)
        art.create_rectangle(x-3, y-10, x+3, y-7, fill=snow, outline="")
    art.create_oval(124, 70, 226, 78, fill="#285447", outline="")
    art.create_rectangle(169, 62, 181, 74, fill="#B88761", outline="")
    for top, bottom, half in ((12, 43, 21), (24, 56, 31), (35, 70, 42)):
        art.create_polygon(175, top, 175-half, bottom, 175+half, bottom,
                           fill="#398362", outline=mint, width=1)
    art.create_polygon(175, 2, 177, 8, 184, 8, 179, 12, 181, 18, 175, 14,
                       169, 18, 171, 12, 166, 8, 173, 8, fill=gold, outline="")
    for x, y, color in ((173, 31, gold), (160, 48, cranberry), (188, 45, gold),
                        (150, 62, gold), (177, 59, cranberry), (198, 63, cranberry)):
        art.create_oval(x-3, y-3, x+3, y+3, fill=color, outline="")
    tk.Frame(root, background=gold, height=2).pack(fill="x")

    toolbar = tk.Frame(root, background=dark)
    toolbar.pack(fill="x", padx=18, pady=12)
    ttk.Button(toolbar, text="New", style="Toolbar.TButton",
               command=lambda: load_source("", "untitled.core")).pack(side="left")
    ttk.Button(toolbar, text="Open file...", style="Toolbar.TButton",
               command=lambda: open_file()).pack(side="left", padx=6)
    compile_btn = ttk.Button(toolbar, text="Compile  ▶", style="Compile.TButton",
                             command=lambda: compile_now())
    compile_btn.pack(side="left", padx=(6, 18))
    ttk.Button(toolbar, text="Browse...", style="Toolbar.TButton",
               command=lambda: pick_compiler()).pack(side="right")
    path_entry = ttk.Entry(toolbar, textvariable=compiler_var, style="Compiler.TEntry")
    tk.Label(toolbar, text="Compiler", background=dark, foreground=mint,
             font=(sans, 9, "bold")).pack(side="left", padx=(0, 8))
    path_entry.pack(side="left", fill="x", expand=True, padx=(0, 8))

    panes = ttk.PanedWindow(root, orient="horizontal", style="Workspace.TPanedwindow")
    panes.pack(fill="both", expand=True, padx=18, pady=(0, 10))
    source_panel = tk.Frame(panes, background=editor_header)
    output_panel = tk.Frame(panes, background=snow)
    panes.add(source_panel, weight=5)
    panes.add(output_panel, weight=6)

    source_head = tk.Frame(source_panel, background=editor_header)
    source_head.pack(fill="x", padx=15, pady=(13, 11))
    tk.Label(source_head, text="Source editor", foreground=snow, background=editor_header,
             font=(sans, 14, "bold")).pack(anchor="w")
    source_file = tk.Frame(source_head, background=editor_header)
    source_file.pack(fill="x", pady=(3, 0))
    tk.Label(source_file, text=".core", foreground=gold, background="#30594A",
             font=(mono, 9, "bold"), padx=7, pady=3).pack(side="left")
    tk.Label(source_file, textvariable=file_var, foreground=mint, background=editor_header,
             font=(mono, 9), anchor="w").pack(side="left", padx=8, fill="x", expand=True)
    ttk.Button(source_file, text="Load example", style="Toolbar.TButton",
               command=lambda: load_example()).pack(side="right")

    viewport = tk.Frame(source_panel, background=editor_bg)
    viewport.pack(fill="both", expand=True, padx=1, pady=(0, 1))
    viewport.columnconfigure(1, weight=1)
    viewport.rowconfigure(0, weight=1)
    gutter = tk.Canvas(viewport, width=46, background="#162F27", highlightthickness=0)
    gutter.grid(row=0, column=0, sticky="ns")
    editor = tk.Text(viewport, font=(mono, 11), undo=True, wrap="none", width=1, height=1,
                     background=editor_bg, foreground="#E4F0E8", insertbackground=gold,
                     selectbackground="#38694F", selectforeground=snow, borderwidth=0,
                     highlightthickness=0, padx=12, pady=12, spacing1=1, spacing3=1,
                     tabs=("36p",))
    editor.grid(row=0, column=1, sticky="nsew")
    editor_vbar = ttk.Scrollbar(viewport, orient="vertical", style="Editor.Vertical.TScrollbar",
                                command=editor.yview)
    editor_vbar.grid(row=0, column=2, sticky="ns")
    editor_hbar = ttk.Scrollbar(viewport, orient="horizontal", style="Editor.Horizontal.TScrollbar",
                                command=editor.xview)
    editor_hbar.grid(row=1, column=1, sticky="ew")
    editor.configure(xscrollcommand=editor_hbar.set)
    editor_footer = tk.Frame(source_panel, background=editor_header)
    editor_footer.pack(fill="x", padx=13, pady=8)
    tk.Label(editor_footer, text="CoreLang", background=editor_header, foreground=mint,
             font=(sans, 9)).pack(side="left")
    tk.Label(editor_footer, textvariable=cursor_var, background=editor_header, foreground=mint,
             font=(mono, 9)).pack(side="right")

    output_head = tk.Frame(output_panel, background=snow)
    output_head.pack(fill="x", padx=15, pady=(14, 10))
    tk.Label(output_head, text="Compilation results", background=snow, foreground=ink,
             font=(sans, 14, "bold")).pack(side="left")
    state_label = tk.Label(output_head, text="READY", background="#E1EADF", foreground=pine,
                           font=(sans, 9, "bold"), padx=10, pady=5)
    state_label.pack(side="right")

    metrics = tk.Frame(output_panel, background=snow)
    metrics.pack(fill="x", padx=12, pady=(0, 10))
    counts = {}
    for column, (label, fill, color) in enumerate((
        ("Errors", "#F8E2E4", "#A52E40"), ("Warnings", "#F8EBCB", "#885A13"),
        ("Symbols", "#DCEDE0", "#236547"), ("Quadruples", "#E1E9EE", "#3B5D75"),
    )):
        metrics.columnconfigure(column, weight=1, uniform="metric")
        card = tk.Frame(metrics, background=fill)
        card.grid(row=0, column=column, sticky="nsew", padx=3)
        count = tk.Label(card, text="—", background=fill, foreground=color,
                         font=(sans, 21, "bold"), anchor="w")
        count.pack(fill="x", padx=10, pady=(7, 0))
        tk.Label(card, text=label, background=fill, foreground=color,
                 font=(sans, 9, "bold"), anchor="w").pack(fill="x", padx=10, pady=(0, 9))
        counts[label] = count

    tabs = ttk.Notebook(output_panel, style="Result.TNotebook")
    tabs.pack(fill="both", expand=True, padx=15, pady=(0, 15))
    diag_frame = tk.Frame(tabs, background=white)
    tabs.add(diag_frame, text="Diagnostics")
    diag_text = tk.Text(diag_frame, font=(mono, 10), state="disabled", wrap="word",
                        width=1, height=1, background=white, foreground=ink, borderwidth=0,
                        highlightthickness=0, padx=14, pady=14, spacing3=6,
                        selectbackground="#D8E7DD", selectforeground=ink)
    diag_bar = ttk.Scrollbar(diag_frame, orient="vertical", style="Result.Vertical.TScrollbar",
                            command=diag_text.yview)
    diag_text.configure(yscrollcommand=diag_bar.set)
    diag_bar.pack(side="right", fill="y")
    diag_text.pack(fill="both", expand=True)
    for tag, color in (("error", "#A52E40"), ("warning", "#885A13"),
                       ("success", "#236547"), ("hint", muted)):
        diag_text.tag_configure(tag, foreground=color)

    def make_table(title, columns, widths):
        frame = tk.Frame(tabs, background=white)
        frame.rowconfigure(0, weight=1)
        frame.columnconfigure(0, weight=1)
        tree = ttk.Treeview(frame, columns=columns, show="headings", style="Result.Treeview")
        for name, size in zip(columns, widths):
            tree.heading(name, text=name)
            tree.column(name, width=size, minwidth=size, anchor="w",
                        stretch=name in ("Name", "Type", "Region", "Arg1", "Arg2", "Result"))
        tree.tag_configure("even", background=white)
        tree.tag_configure("odd", background="#F0F5EE")
        vbar = ttk.Scrollbar(frame, orient="vertical", style="Result.Vertical.TScrollbar",
                             command=tree.yview)
        hbar = ttk.Scrollbar(frame, orient="horizontal", style="Result.Horizontal.TScrollbar",
                             command=tree.xview)
        tree.configure(yscrollcommand=vbar.set, xscrollcommand=hbar.set)
        tree.grid(row=0, column=0, sticky="nsew")
        vbar.grid(row=0, column=1, sticky="ns")
        hbar.grid(row=1, column=0, sticky="ew")
        tabs.add(frame, text=title)
        return tree

    sym_tree = make_table("Symbol table", SYMBOL_COLUMNS, (42, 124, 82, 88, 60, 72))
    quad_tree = make_table("Quadruples", QUAD_COLUMNS, (38, 105, 92, 90, 90, 90))

    footer = tk.Frame(root, background=pine)
    footer.pack(fill="x")
    tk.Label(footer, text="\u25CF", foreground=gold, background=pine).pack(side="left", padx=(18, 6), pady=9)
    tk.Label(footer, textvariable=status_var, background=pine, foreground=snow,
             font=(sans, 10), anchor="w").pack(side="left", fill="x", expand=True)
    tk.Label(footer, text="Ctrl+O  Open     Ctrl+Enter  Compile", background=pine, foreground=mint,
             font=(sans, 9)).pack(side="right", padx=18)

    # Highlight only lexical categories. The real compiler validates the source.
    tokens = re.compile(
        r'(?P<comment>/\*[\s\S]*?(?:\*/|\Z)|//[^\r\n]*)'
        r'|(?P<string>"(?:\\[^\r\n]|[^"\\\r\n])*"?)'
        r"|(?P<character>'(?:\\[^\r\n]|[^'\\\r\n])*'?)"
        r'|(?P<type>\b(?:int|float|bool|string|char|void)\b)'
        r'|(?P<keyword>\b(?:const|if|else|while|for|repeat|until|do|switch|case|default|'
        r'break|continue|return|class|this)\b)'
        r'|(?P<literal>\b(?:true|false)\b)'
        r'|(?P<number>\b\d+(?:\.\d+)?\b)'
        r'|(?P<operator>[+*/%<>=!&|.-]+)'
    )
    token_colors = {"comment": "#8FB4A3", "string": "#F5B6A9", "character": "#F5B6A9", "type": "#8FD6A4",
                    "keyword": "#F7A5B3", "literal": gold, "number": gold,
                    "operator": "#9AD9DE"}
    for tag, color in token_colors.items():
        editor.tag_configure(tag, foreground=color)

    example = '''// Christmas delivery tracker
class GiftBox {
    int count = 0;

    void pack(int amount) {
        this.count += amount;
    }

    int total() {
        return this.count;
    }
};

GiftBox sleigh;
sleigh.pack(12);
int delivered = sleigh.total();
bool ready = delivered > 0;
if (ready) {
    delivered += 1;
}
'''
    generation = 0
    busy = False
    compiled_source = None
    highlight_job = None
    gutter_job = None

    def redraw_gutter():
        nonlocal gutter_job
        gutter_job = None
        gutter.delete("all")
        index = editor.index("@0,0 linestart")
        last = int(editor.index("end-1c").split(".")[0])
        while int(index.split(".")[0]) <= last:
            info = editor.dlineinfo(index)
            if info is None:
                break
            line = index.split(".")[0]
            gutter.create_text(36, info[1] + info[3] / 2, text=line, anchor="e",
                               font=(mono, 9), fill="#8FB4A3")
            index = editor.index(f"{index} + 1 line")

    def schedule_gutter(_event=None):
        nonlocal gutter_job
        if gutter_job is None:
            gutter_job = root.after_idle(redraw_gutter)

    def sync_scroll(first, last):
        editor_vbar.set(first, last)
        schedule_gutter()

    def update_cursor(_event=None):
        line, column = editor.index("insert").split(".")
        cursor_var.set(f"Ln {line}, Col {int(column) + 1}")

    def highlight():
        nonlocal highlight_job
        highlight_job = None
        source = editor.get("1.0", "end-1c")
        for tag in token_colors:
            editor.tag_remove(tag, "1.0", "end")
        if len(source) <= 200_000:
            for match in tokens.finditer(source):
                editor.tag_add(match.lastgroup, f"1.0 + {match.start()} chars",
                               f"1.0 + {match.end()} chars")
        editor.tag_raise("sel")
        schedule_gutter()

    def set_state(name, color, fill, message):
        state_label.configure(text=name, foreground=color, background=fill)
        status_var.set(message)

    def editor_changed(_event=None):
        nonlocal highlight_job
        if not editor.edit_modified():
            return
        editor.edit_modified(False)
        if highlight_job is not None:
            root.after_cancel(highlight_job)
        highlight_job = root.after(80, highlight)
        update_cursor()
        schedule_gutter()
        if not busy and compiled_source is not None:
            set_state("EDITED", "#885A13", "#F8EBCB", "Source changed. Compile again to refresh results.")

    editor.configure(yscrollcommand=sync_scroll)
    editor.bind("<Configure>", schedule_gutter)
    editor.bind("<<Modified>>", editor_changed)
    editor.bind("<KeyRelease>", update_cursor)
    editor.bind("<ButtonRelease-1>", update_cursor)

    def set_diag(text, default_tag=""):
        diag_text.configure(state="normal")
        diag_text.delete("1.0", "end")
        for line in text.split("\n"):
            tag = default_tag
            if " error at line " in line or line.startswith("Compilation failed"):
                tag = "error"
            elif " warning at line " in line:
                tag = "warning"
            elif line.startswith("Compilation successful"):
                tag = "success"
            diag_text.insert("end", line + "\n", tag)
        diag_text.configure(state="disabled")

    def clear_results():
        for tree in (sym_tree, quad_tree):
            tree.delete(*tree.get_children())
        for count in counts.values():
            count.configure(text="—")

    def fill_table(tree, rows):
        for index, row in enumerate(rows):
            tree.insert("", "end", values=row, tags=("even" if index % 2 == 0 else "odd",))

    # The worker only writes to a queue. All Tk calls run on the main thread.
    controller = Controller(lambda: compiler_var.get().strip(),
                            lambda gen, report, error: results.put((gen, report, error)))

    def poll():
        nonlocal busy
        while True:
            try:
                received, report, error = results.get_nowait()
            except queue.Empty:
                break
            if received != generation:
                continue
            busy = False
            compile_btn.configure(state="normal", text="Compile  ▶")
            clear_results()
            if error:
                set_diag(error, "error")
                set_state("ERROR", "#A52E40", "#F8E2E4", "Compiler could not complete the request")
                tabs.select(diag_frame)
                continue
            summary = report["summary"]
            for label, amount in (("Errors", summary["errors"]), ("Warnings", summary["warnings"]),
                                  ("Symbols", len(report["symbols"])), ("Quadruples", len(report["quadruples"]))):
                counts[label].configure(text=str(amount))
            message = format_diagnostics(report)
            if not report["diagnostics"]:
                message = "No errors or warnings.\n" + message
            set_diag(message)
            fill_table(sym_tree, symbol_rows(report))
            fill_table(quad_tree, quad_rows(report))
            if editor.get("1.0", "end-1c") != compiled_source:
                set_state("EDITED", "#885A13", "#F8EBCB", "Source changed. Compile again to refresh results.")
            elif report["status"] == "ok":
                set_state("SUCCESS", "#236547", "#DCEDE0", "Compilation successful")
            else:
                set_state("FAILED", "#A52E40", "#F8E2E4", "Compilation failed. Review the diagnostics.")
                tabs.select(diag_frame)
        root.after(60, poll)

    def compile_now(_event=None):
        nonlocal generation, busy, compiled_source
        if busy:
            return "break"
        busy = True
        compiled_source = editor.get("1.0", "end-1c")
        compile_btn.configure(state="disabled", text="Compiling...")
        clear_results()
        set_diag("Compiling source...", "hint")
        set_state("RUNNING", "#885A13", "#F8EBCB", "Compiler is running")
        generation = controller.start(compiled_source)
        return "break"

    def load_source(source, filename):
        editor.delete("1.0", "end")
        editor.insert("1.0", source)
        editor.edit_reset()
        editor.mark_set("insert", "1.0")
        editor.see("1.0")
        file_var.set(filename)
        update_cursor()
        editor.focus_set()

    def load_example():
        load_source(example, "holiday.core  (example)")

    def open_file(_event=None):
        path = filedialog.askopenfilename(filetypes=[("CoreLang", "*.core"), ("All files", "*.*")])
        if path:
            try:
                with open(path, encoding="utf-8") as handle:
                    source = handle.read()
            except (OSError, UnicodeDecodeError) as exc:
                messagebox.showerror("Open failed", str(exc))
            else:
                load_source(source, os.path.basename(path))
        return "break"

    def pick_compiler():
        path = filedialog.askopenfilename(title="Select compiler binary")
        if path:
            compiler_var.set(path)

    root.bind("<Control-o>", open_file)
    root.bind("<Control-Return>", compile_now)
    root.bind("<F5>", compile_now)
    # Handle shortcuts before the Text widget's default editing bindings.
    editor.bind("<Control-o>", open_file)
    editor.bind("<Control-Return>", compile_now)
    editor.bind("<F5>", compile_now)
    load_example()
    set_diag("Ready to compile.\n\nPress Compile or Ctrl+Enter to view diagnostics, symbols and quadruples.", "hint")
    root.after(60, poll)
    root.mainloop()


if __name__ == "__main__":
    sys.exit(main())

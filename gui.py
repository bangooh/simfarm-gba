"""Optional Tk front end for build.py. Run with the same Python as the CLI."""

import os
from pathlib import Path
from queue import Empty, Queue
import re
import subprocess
import sys
import threading

from src.version import ROM_NAME, VERSION

try:
    import tkinter as tk
    from tkinter import filedialog, font, messagebox, ttk
    from tkinter.scrolledtext import ScrolledText
except ImportError:
    raise SystemExit(
        "Tk를 사용할 수 없습니다. 터미널에서 python build.py --help를 실행하세요.\n"
        "Tk is unavailable. Run python build.py --help or install Python with Tk support."
    )

BUILDER = Path(__file__).resolve().with_name("build.py")
TOOLS = ("zig", "opl3", "header")
STEP = re.compile(r"^\[(10|[1-9])/10\]")
TEXT = {
    "title": ("SimFarm 롬 제작기", "SimFarm ROM Builder"),
    "intro": ("보유한 영문 DOS판에서 게임 데이터를 읽어 이 컴퓨터에서 GBA 롬을 만듭니다.",
              "Build a GBA ROM locally from your own English DOS copy of SimFarm."),
    "source": ("DOS 원본", "DOS game"),
    "target": ("저장할 롬", "Output ROM"),
    "folder": ("폴더 선택", "Folder…"),
    "save": ("저장 위치 선택", "Save as…"),
    "zip": ("ZIP 선택", "ZIP…"),
    "more": ("도구 경로 설정", "Show tool paths"),
    "auto": ("자동으로 찾을 도구는 빈칸으로 두세요.", "Leave a path blank to use automatic detection."),
    "zig": ("Zig 실행 파일", "Zig executable"),
    "opl3": ("Nuked-OPL3 폴더", "Nuked-OPL3 folder"),
    "header": ("GBA 헤더", "GBA header"),
    "hint": ("헤더에는 gbafix.c, gbafix 실행 파일 또는 본인이 만든 GBA 롬을 선택하세요.",
             "Choose gbafix.c, the gbafix executable or your own homebrew GBA ROM."),
    "pick": ("찾아보기", "Browse…"),
    "log": ("빌드 기록", "Build log"),
    "build": ("롬 만들기", "Build ROM"),
    "start": ("원본 ZIP 또는 설치 폴더를 선택하세요.", "Choose a ZIP or installed game folder."),
    "ready": ("저장 위치를 확인하고 롬을 만드세요.", "Check the output location and start the build."),
    "working": ("롬을 만드는 중입니다.", "Building your ROM…"),
    "done": ("롬을 저장했습니다.", "ROM saved."),
    "failed": ("제작에 실패했습니다. 아래 기록을 확인하세요.", "Build failed. See the log below."),
    "missing": ("원본 ZIP 또는 폴더를 찾을 수 없습니다.", "Select an existing ZIP or game folder."),
    "output": ("저장할 파일의 확장자는 .gba여야 합니다.", "Choose an output filename ending in .gba."),
    "taken": ("같은 이름의 롬이나 세이브 파일이 있습니다. 새 이름을 선택하세요.",
              "A ROM or save file already has this name. Please choose a new output name."),
    "wait": ("완료 후 창을 닫아 주세요.", "Please wait for the build to finish before closing."),
    "install": ("같은 폴더에 build.py가 필요합니다.", "Keep build.py next to gui.py."),
}


def command(paths):
    """Pass filenames literally, including whitespace and shell metacharacters."""
    args = [sys.executable, str(BUILDER), paths["source"], "-o", paths["target"]]
    for key in TOOLS:
        if paths[key]:
            args.extend(["--" + key, paths[key]])
    return args


def output_taken(target):
    names = {target.name.casefold(), target.with_suffix(".sav").name.casefold()}
    try:
        return any(f.name.casefold() in names for f in target.parent.iterdir())
    except OSError:
        # The builder performs final validation and reports filesystem errors.
        return os.path.lexists(target) or os.path.lexists(target.with_suffix(".sav"))


def run_builder(args, events):
    """Only the UI thread may touch Tk, including its string variables."""
    status = 1
    try:
        with subprocess.Popen(
            args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            encoding="utf-8", errors="replace",
            env=dict(os.environ, PYTHONUNBUFFERED="1", PYTHONIOENCODING="utf-8"),
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        ) as child:
            for line in child.stdout:
                events.put(("line", line))
            status = child.wait()
    except (OSError, ValueError) as exc:
        events.put(("line", str(exc) + "\n"))
    finally:
        events.put(("end", status))


class Builder:
    def __init__(self, root):
        self.root = root
        self.events = Queue()
        self.controls = []
        self.labels = []
        self.paths = {key: tk.StringVar() for key in ("source", "target", *TOOLS)}
        self.status = "start"
        self.language = 0
        self.busy = False
        self.more = tk.BooleanVar()
        self.heading = font.nametofont("TkDefaultFont").copy()
        self.heading.configure(size=19, weight="bold")
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.columnconfigure(0, weight=1)
        self.root.rowconfigure(0, weight=1)

        panel = ttk.Frame(root, padding=(24, 20, 24, 18))
        panel.grid(sticky="nsew")
        panel.columnconfigure(0, weight=1)
        panel.rowconfigure(7, weight=1)

        top = ttk.Frame(panel)
        top.grid(row=0, sticky="ew")
        top.columnconfigure(0, weight=1)
        self.label(top, "title", font=self.heading).grid(row=0, column=0, sticky="w")
        lang = ttk.Combobox(top, state="readonly", width=10, values=("한국어", "English"))
        lang.current(0)
        lang.grid(row=0, column=1, sticky="e")
        lang.bind("<<ComboboxSelected>>", lambda event: self.translate(lang.current()))
        self.label(panel, "intro").grid(row=1, sticky="w", pady=(5, 16))

        files = ttk.Frame(panel)
        files.grid(row=2, sticky="ew")
        files.columnconfigure(1, weight=1)
        self.field(files, 0, "source")
        self.field(files, 1, "target")
        self.button(files, "zip", lambda: self.choose("source")).grid(row=0, column=2, sticky="ew")
        self.button(files, "folder", lambda: self.choose("source", True)).grid(row=0, column=3, sticky="ew")
        self.button(files, "save", self.save_as).grid(row=1, column=2, columnspan=2, sticky="ew")

        toggle = ttk.Checkbutton(panel, variable=self.more, command=self.toggle)
        toggle.grid(row=3, sticky="w", pady=(10, 4))
        self.labels.append((toggle, "more"))
        self.options = ttk.Frame(panel, padding=(15, 1, 0, 4))
        self.options.grid(row=4, sticky="ew")
        self.options.columnconfigure(1, weight=1)
        self.label(self.options, "auto").grid(row=0, columnspan=3, sticky="w", pady=(0, 4))
        for row, key in enumerate(TOOLS, 1):
            self.field(self.options, row, key)
            self.button(self.options, "pick", lambda k=key: self.choose(k, k == "opl3")).grid(
                row=row, column=2, sticky="ew"
            )
        self.label(self.options, "hint").grid(row=4, columnspan=3, sticky="w", pady=(4, 0))
        self.options.grid_remove()

        actions = ttk.Frame(panel)
        actions.grid(row=5, sticky="ew", pady=(12, 12))
        actions.columnconfigure(0, weight=1)
        self.state = ttk.Label(actions)
        self.state.grid(row=0, column=0, sticky="w")
        self.progress = ttk.Progressbar(actions, maximum=10)
        self.progress.grid(row=1, column=0, sticky="ew", padx=(0, 14), pady=(5, 0))
        self.button(actions, "build", self.build, padding=(15, 9)).grid(row=0, column=1, rowspan=2)
        self.label(panel, "log").grid(row=6, sticky="w", pady=(0, 5))
        self.log = ScrolledText(panel, width=78, height=9, wrap="word", state="disabled",
                                font="TkFixedFont", relief="flat", padx=9, pady=8)
        self.log.grid(row=7, sticky="nsew")
        self.paths["source"].trace_add("write", self.changed)
        self.paths["target"].trace_add("write", self.changed)
        self.translate(0)
        root.minsize(680, 500)

    def label(self, parent, key, **options):
        widget = ttk.Label(parent, **options)
        self.labels.append((widget, key))
        return widget

    def button(self, parent, key, action, **options):
        widget = ttk.Button(parent, command=action, **options)
        self.controls.append(widget)
        self.labels.append((widget, key))
        return widget

    def field(self, parent, row, key):
        self.label(parent, key).grid(row=row, column=0, sticky="w", padx=(0, 12))
        entry = ttk.Entry(parent, textvariable=self.paths[key], width=32)
        entry.grid(row=row, column=1, sticky="ew", padx=(0, 6), pady=4, ipady=3)
        self.controls.append(entry)

    def toggle(self):
        if self.more.get():
            self.options.grid()
        else:
            self.options.grid_remove()

    def text(self, key):
        return TEXT[key][self.language]

    def translate(self, language):
        self.language = language
        self.root.title(self.text("title") + f"  ·  {VERSION}")
        for widget, key in self.labels:
            widget.configure(text=self.text(key))
        self.state.configure(text=self.text(self.status))

    def changed(self, *_):
        if not self.busy:
            self.status = "ready" if self.paths["source"].get() else "start"
            self.state.configure(text=self.text(self.status))
            self.progress.configure(value=0)

    def choose(self, key, folder=False):
        args = dict(parent=self.root, title=self.text(key))
        if folder:
            path = filedialog.askdirectory(**args, mustexist=True)
        else:
            if key == "source":
                args["filetypes"] = [("ZIP", "*.zip"), ("All", "*")]
            path = filedialog.askopenfilename(**args)
        if path:
            self.paths[key].set(path)

    def save_as(self):
        path = filedialog.asksaveasfilename(
            parent=self.root, title=self.text("save"), defaultextension=".gba",
            filetypes=[("GBA", "*.gba")], initialfile=ROM_NAME, confirmoverwrite=False,
        )
        if path:
            self.paths["target"].set(path)

    def warn(self, key):
        messagebox.showwarning(self.text("title"), self.text(key), parent=self.root)

    def build(self):
        if self.busy:
            return
        if not BUILDER.is_file():
            return self.warn("install")
        src = self.paths["source"].get()
        if not src or not Path(os.path.expanduser(src)).exists():
            return self.warn("missing")
        if not self.paths["target"].get():
            self.save_as()
            if not self.paths["target"].get():
                return
        paths = {k: os.path.expanduser(v.get()) for k, v in self.paths.items()}
        if Path(paths["target"]).suffix.lower() != ".gba":
            return self.warn("output")
        if output_taken(Path(paths["target"])):
            return self.warn("taken")
        self.busy = True
        self.status = "working"
        self.state.configure(text=self.text(self.status))
        self.progress.configure(value=0)
        self.log.configure(state="normal")
        self.log.delete("1.0", "end")
        self.log.configure(state="disabled")
        for widget in self.controls:
            widget.state(["disabled"])
        args = command(paths)
        threading.Thread(target=run_builder, args=(args, self.events), daemon=True).start()
        self.root.after(80, self.poll)

    def poll(self):
        self.log.configure(state="normal")
        for _ in range(200):
            try:
                kind, data = self.events.get_nowait()
            except Empty:
                break
            if kind == "end":
                self.busy = False
                self.status = "done" if data == 0 else "failed"
                self.state.configure(text=self.text(self.status))
                if data == 0:
                    self.progress.configure(value=10)
                for widget in self.controls:
                    widget.state(["!disabled"])
                break
            step = STEP.match(data)
            if step:
                self.progress.configure(value=int(step.group(1)) - 1)
            self.log.insert("end", data)
        self.log.see("end")
        self.log.configure(state="disabled")
        if self.busy:
            self.root.after(80, self.poll)

    def close(self):
        if self.busy:
            return self.warn("wait")
        self.root.destroy()


if __name__ == "__main__":
    try:
        window = tk.Tk()
    except tk.TclError as exc:
        raise SystemExit(
            f"{exc}\n화면을 열 수 없습니다. 터미널에서 python build.py --help를 실행하세요.\n"
            "No desktop display available. Run python build.py --help for the command-line builder."
        )
    app = Builder(window)
    window.mainloop()

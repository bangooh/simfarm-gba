"""Resolve host tools without uploading the user's input or executing any DOS code."""
from hashlib import sha256
import os
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parent
LOCAL = ROOT / "tools"
PINS = {
    "opl3.c": "bb8b987c31760efe1a2d9da4a8815f1a66ef4567749d320f2bca0259ee5ff454",
    "opl3.h": "a84266b8d71a4929f15f573afbe407fd24310b77757d855835dacabf68763679",
    "gbafix.c": "cba3496659a7658aa7e8182c112c2846397f67d298631381575047c4780ba92e",
}
HEADER_SHA = "08a0153cfd6b0ea54b938f7d209933fa849da0d56f5a34c481060c9ff2fad818"


def find_zig(explicit=None):
    candidate = explicit or os.environ.get("ZIG")
    if not candidate:
        try:
            import ziglang
            candidate = Path(ziglang.__file__).with_name("zig.exe" if os.name == "nt" else "zig")
        except ImportError:
            candidate = "zig"
    exe = shutil.which(str(candidate))
    if not exe:
        raise ValueError("Zig 0.15.2 not found. Install requirements.txt or use --zig PATH.")
    path = str(Path(exe).resolve())
    version = subprocess.check_output([path, "version"], text=True).strip()
    if version != "0.15.2":
        raise ValueError(f"Expected Zig 0.15.2, got {version}. Use --zig PATH.")
    return path


def source(name, folder=None):
    path = (folder if folder is not None else LOCAL) / name
    if not path.is_file():
        raise ValueError(f"Missing {path}. See NOTICE.md for the required local tool files.")
    with path.open("rb") as f:
        raw = f.read(131073)
    if len(raw) > 131072:
        raise ValueError(f"Unexpected size for {name}. See NOTICE.md.")
    # Permit checkouts with CRLF or extra trailing newlines, but never compile
    # unverified C source from the installation or a writable cache.
    data = raw.replace(b"\r\n", b"\n").rstrip(b"\n") + b"\n"
    if sha256(data).hexdigest() != PINS[name]:
        raise ValueError(f"{name} version mismatch. Use the pinned upstream version in NOTICE.md.")
    return data


def header_bytes(data):
    """Read the standard 156-byte region from a local header, tool or homebrew ROM."""
    def valid(buf):
        return len(buf) == 156 and sha256(buf).hexdigest() == HEADER_SHA

    if valid(data):
        return data
    if valid(data[4:160]):
        return data[4:160]
    # Look for gbafix's default branch instruction in the tool's data section.
    for match in re.finditer(re.escape(bytes.fromhex("2e0000ea")), data):
        candidate = data[match.end():match.end()+156]
        if valid(candidate):
            return candidate
    if len(data) <= 131072:
        values = bytes(int(n, 16) for n in re.findall(rb"0[xX]([a-fA-F0-9]{2})\b", data))
        for start in range(len(values)-155):
            candidate = values[start:start+156]
            if valid(candidate):
                return candidate
    raise ValueError("No supported GBA header found. Use gbafix.c or a valid homebrew .gba.")


def stage(work, opl3, header):
    for name in ("opl3.c", "opl3.h"):
        (work / name).write_bytes(source(name, opl3))
    if header is None and not (LOCAL / "gbafix.c").is_file():
        binary = shutil.which("gbafix")
        if binary:
            header = Path(binary)
    if header is not None:
        if not header.is_file():
            raise ValueError(f"Header file not found: {header}")
        with header.open("rb") as f:
            data = f.read(160 if header.suffix.lower() == ".gba" else 4 * 1024 * 1024)
    else:
        data = source("gbafix.c")
    (work / "header.bin").write_bytes(header_bytes(data))

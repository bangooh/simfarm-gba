#!/usr/bin/env python3
"""Build a native GBA cartridge from a local English SimFarm DOS installation."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import dos_input
import toolchain
from src.version import ROM_HEADER, ROM_NAME, VERSION

ROOT = Path(__file__).resolve().parent
ROM_SHA = "fc221628112418bf71415946bbff0f9a32f7634291ca8e459c74fad0c4e2076d"
ROM_SIZE = 12053652
GENERATED = {"regiondata93.h", "climate93.h", "audio.h", "db.h", "frames74.h", "content54.h", "titledata.h", "rom.h",
             "flightdata.h", "townart.h", "worlddata.h", "crop_files90.h"}


def step(number, message):
    print(f"[{number}/10] {message}", flush=True)


def check_destination(out):
    if out.suffix.lower() != ".gba":
        raise ValueError("Choose a .gba output filename.")
    if not out.parent.is_dir():
        raise ValueError(f"Select an existing output folder: {out.parent}")
    protected = {out.name.casefold(), out.with_suffix(".sav").name.casefold()}
    for other in out.parent.iterdir():
        if other.name.casefold() in protected:
            raise ValueError(f"Will not replace a ROM or reuse an existing save. Choose a new name: {other}")


def write_output(out, data):
    # Check twice because conversion can run for a while. Exclusive creation also
    # protects existing files and dangling symlinks if the name changes mid-build.
    check_destination(out)
    with out.open("xb") as f:
        try:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        except BaseException:
            f.close()
            out.unlink(missing_ok=True)
            raise


def verify(data, modified=False):
    if not 192 < len(data) <= 32*1024*1024 or len(data) % 4:
        raise ValueError("Invalid cartridge size or alignment.")
    if (sha256(data[4:160]).hexdigest() != toolchain.HEADER_SHA
            or data[160:179] != ROM_HEADER
            or (sum(data[160:190])+25) & 255 or b"FLASH1M_V103" not in data):
        raise ValueError("Invalid GBA header, checksum or Flash signature.")
    digest = sha256(data).hexdigest()
    if digest != ROM_SHA or len(data) != ROM_SIZE:
        if not modified:
            raise ValueError(f"ROM differs from {VERSION}. Expected {ROM_SHA}, got {digest}. No output written.")
        print(f"Warning: modified build, not a verified {VERSION} image.", flush=True)
    return digest


def build(args):
    source = args.source.expanduser().absolute()
    out = args.output.expanduser().absolute()
    if not args.check_only:
        check_destination(out)
    with tempfile.TemporaryDirectory(prefix=f"simfarm-{VERSION}-") as temp:
        work = Path(temp).resolve()
        step(1, "Checking the local DOS data")
        dos_input.normalize(source, work/"dos.zip")
        print(f"  {len(dos_input.REQUIRED)} English DOS files verified by SHA-256.", flush=True)
        if args.check_only:
            return
        step(2, "Checking compiler, graphics and audio tools")
        try:
            import PIL
        except ImportError:
            raise ValueError("Pillow is missing. Install requirements.txt first.") from None
        if PIL.__version__ != "11.3.0":
            raise ValueError(f"Expected Pillow 11.3.0, got {PIL.__version__}. Install requirements.txt.")
        zig = toolchain.find_zig(args.zig)
        toolchain.stage(work, args.opl3, args.header)
        for path in (ROOT / "src").iterdir():
            if path.name not in GENERATED | {"opl3.h", "opl3.c", "gbafix.c"} and path.suffix in {".s", ".ld", ".py", ".c", ".h"} and path.is_file():
                shutil.copyfile(path, work/path.name)
        env = dict(os.environ, ZIG_LOCAL_CACHE_DIR=str(work / ".zig-cache"),
                   PYTHONHASHSEED="0", PYTHONDONTWRITEBYTECODE="1",
                   PYTHONUTF8="1", PYTHONIOENCODING="utf-8")
        env.pop("PYTHONOPTIMIZE", None)
        env.pop("PYTHONPATH", None)

        def run(*command):
            # Only execute the host tools. Input files are passed as data, never as commands.
            result = subprocess.run(command, cwd=work, env=env, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace")
            if args.verbose:
                print(result.stdout, end="", flush=True)
            if result.returncode:
                tail = result.stdout[-2200:].strip()
                raise ValueError(f"Command failed ({Path(command[0]).name}, {result.returncode})\n{tail}")

        def generate(*scripts):
            for name in scripts:
                run(sys.executable, "-B", "-X", "utf8", name + ".py")

        renderer = "renderfm.exe" if os.name == "nt" else "renderfm"
        compiler = shutil.which("clang") if sys.platform == "darwin" else None
        cc = [compiler] if compiler else [zig, "cc"]
        run(*cc, "-O3", "-I.", "renderfm.c", "opl3.c", "-o", renderer)
        step(3, "Converting crops, scenarios, terrain and machinery")
        generate("crops", "season")
        step(4, "Converting title, regions and weather")
        generate("title", "region93")
        step(5, "Rendering music and converting sound effects")
        generate("music")
        step(6, "Generating world and town data")
        generate("tables", "extras54")
        step(7, "Converting menus, windows and flight artwork")
        generate("panels74", "flightart")
        missing = sorted(name for name in GENERATED | {"audio.bin"} if not (work/name).is_file())
        if missing:
            raise ValueError("Missing generated files: " + ", ".join(missing))
        step(8, "Compiling the GBA engine for ARM7TDMI")
        run(zig, "cc", "-target", "thumb-freestanding-eabi", "-mcpu=arm7tdmi", "-Oz",
            "-Wall", "-Wextra", "-Werror", "-fno-builtin", "-nostdlib", "-rtlib=compiler-rt",
            "-g", "-Wl,-T,link.ld", "main.c", "start.s", "-o", "test.elf")
        step(9, "Linking audio, save routines and the cartridge header")
        run(zig, "objcopy", "-O", "binary", "test.elf", "field.gba")
        generate("fix")
        step(10, "Checking ROM, Flash type and SHA-256")
        data = (work / "field.gba").read_bytes()
        if data.count((work / "audio.bin").read_bytes()) != 1:
            raise ValueError("ROM does not contain the converted sound bank. Refusing stale build.")
        print("Verified complete music and sound effect bank in ROM", flush=True)
        digest = verify(data, args.allow_modified)
        if args.qa:
            cc_test = shutil.which("clang")
            if not cc_test:
                raise ValueError("--qa requires Clang with UndefinedBehaviorSanitizer")
            for test in ("bank93", "regiontest93", "report93", "save93", "red6", "crop97", "map97", "atlas98", "market98", "buy98", "edit101", "trough", "move", "haz101", "schedule101", "purchase101", "air102", "routes102", "terrain102map", "parity102", "sim102long", "routes103", "haz103", "schedule103", "map103", "housetax103", "sfx103actions", "mixer103"):
                print("Checking " + test, flush=True)
                exe = work / (test + (".exe" if os.name == "nt" else ""))
                run(cc_test, "-O1", "-fsanitize=undefined", "-fno-sanitize-recover=all",
                    "-I.", str(ROOT / "tests" / (test + ".c")), "-o", str(exe))
                run(str(exe))
            run(sys.executable, "-B", str(ROOT / "tests" / "checkbank103.py"))
            run(sys.executable, "-B", str(ROOT / "tests" / "sfx103verify.py"), str(work / "dos.zip"))
            if os.environ.get("SIMFARM_REPLAY_DOS") == "1":
                # Replays must inspect the same validated input as the ROM.
                env["SIMFARM_TEST_INPUT"] = str(work / "dos.zip")
                for suite in ("traffic", "economy", "rows"):
                    run(sys.executable, "-B", str(ROOT / "tests" / ("sim102" + suite + ".py")))
                run(sys.executable, "-B", str(ROOT / "tests" / "sim103town.py"))
        if args.mgba_test:
            for name in ("migrate93.c", "migrate93.sh"):
                shutil.copyfile(ROOT / "tests" / name, work / name)
            run("sh", "migrate93.sh")
            print("mGBA save / restart / reload passed", flush=True)
        write_output(out, data)
    print(f"ROM {out}\n{len(data):,} bytes | Flash 128 KiB\nSHA-256 {digest}", flush=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", action="version", version=f"SimFarm GBA {VERSION}")
    parser.add_argument("source", type=Path, help="English DOS ZIP or game folder")
    parser.add_argument("-o", "--output", type=Path, default=Path(ROM_NAME), help="new .gba output path")
    parser.add_argument("--check-only", action="store_true", help="validate DOS files offline, without building")
    parser.add_argument("--opl3", type=Path, help="directory with pinned opl3.c and opl3.h")
    parser.add_argument("--header", type=Path, help="gbafix.c, gbafix executable, or your own homebrew .gba")
    parser.add_argument("--qa", action="store_true", help="run host regression tests with Clang and UBSan")
    parser.add_argument("--mgba-test", action="store_true", help="run optional mGBA save test with MGBA_INCLUDE and MGBA_LIB")
    parser.add_argument("--zig", help="path to Zig 0.15.2")
    parser.add_argument("--verbose", action="store_true", help="show converter and compiler logs")
    parser.add_argument("--allow-modified", action="store_true",
                        help="developers only: allow a changed output hash for a modified engine")
    args = parser.parse_args(argv)
    try:
        build(args)
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        print(f"Error: {exc}", file=sys.stderr, flush=True)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

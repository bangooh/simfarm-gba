"""Read only verified English DOS inputs. No game file is executed or extracted."""

import hashlib
import os
from pathlib import Path
import stat
import zipfile
import zlib

# Relative DOS path -> uncompressed byte count and SHA-256.
# The archive name, packaging, setup files and player saves are irrelevant.
REQUIRED = {
    "CROPS/ALMONDS.CRP": (5890, "6453724581539bb8d00f25902e198f99b1530fee5ff8e7bb892fe8313c942fd0"),
    "CROPS/APPLES.CRP": (5890, "fe73912ebbd5d730c018330d7d42fa583a8bc030f464361952aac1f570678c16"),
    "CROPS/BARLEY.CRP": (5890, "9168322d48e9638ba4b68432e13492d1ae6b5f9f9c2c163f26397a5bb925109b"),
    "CROPS/CARROTS.CRP": (5890, "bae42be5bd33f78f67030bffb41b806ba7992e9dc109dde3534f8851aecaa921"),
    "CROPS/CORN.CRP": (5890, "4145da2db039b98e40dba44622dd25b295cd945b115d35c42784d28b7f14928f"),
    "CROPS/COTTON.CRP": (5890, "12ffc14faa154d7090f14d64de233c73ada3bf5746f06b856fcf82f5cbbe7a19"),
    "CROPS/GLADIOLU.CRP": (5890, "26bc50a3e57e90979aca09b17b147cb91dc3300dd8e9505aa5aa8ef5a972c769"),
    "CROPS/GRAPES.CRP": (5890, "415d2b57febacbbc10ae44d215c1e43694ffa5c6be52206520b88ef4f926b4d8"),
    "CROPS/LETTUCE.CRP": (5890, "2ca31bb94b1773cd0ed740029a771210403d757508dceb54c5decff0f540e9b4"),
    "CROPS/OATS.CRP": (5890, "5a8e8349dff62c3d0baa54b2126d20e4fca271a8d8b3fea75c8f83c700d2d1d6"),
    "CROPS/ONIONS.CRP": (5890, "8a83fcf2f141e21d9711bc143536f11caf97250241555703a87dbfee23347f56"),
    "CROPS/ORANGES.CRP": (5890, "fd5281cbc36c6d726645465a45f16b4540ddd157d43d336717841cd348d821b3"),
    "CROPS/PEANUTS.CRP": (5890, "e8a65b6aced5b6bcab43618ce1bb1d32596e33d4efe744db47073f7490e008dc"),
    "CROPS/POTATOES.CRP": (5890, "28ea74edd75d887a24c61d868a014531cdcabd325b7d55dee4421ad3f07a1ff0"),
    "CROPS/RICE.CRP": (5890, "0c3f2c16bc163f24e2a7d2756a7072c76a1b7f02b5a25c0839a173be5e120a47"),
    "CROPS/SORGHUM.CRP": (5890, "ca2318054a78c5aef2a1d258b856b9f2261b1c1b63ef8e652be6b6b8a30a2a33"),
    "CROPS/SOYBEANS.CRP": (5890, "f02a2448295c727fe6b4ec88bf7c727ed31f4a2dc9c05f151b6a51dc69fcd55e"),
    "CROPS/STRAWBER.CRP": (5890, "8ed18e38ce9d2fb72ceca7acab4d3640383189e54f6ad8679514667269682e1d"),
    "CROPS/SUGAR.CRP": (5890, "59bdb6a7cb9b3b56a3b7fa66f767d49c6eb0a3209114f17ffd3b7c215fbc65a6"),
    "CROPS/SUNFLOWE.CRP": (5890, "8aae60c11b6c53c8192eeca210f648e15210553bb6496f52fe1ad2989578db43"),
    "CROPS/SWEET.CRP": (5890, "c784e2401c8e3e25d5cfd8f30af5ec3ce37990861a4d456294f30f653aca3b07"),
    "CROPS/TOBACCO.CRP": (5890, "6f1053cf9840862353702d79b40797f06725aedfae60cdf5f95cb2a17280bcd8"),
    "CROPS/TOMATOES.CRP": (5890, "c66ddd4232953d10a448e962a7d8998f3ee6245368dfbe03088ec38da7b01220"),
    "CROPS/WHEAT.CRP": (5890, "8c6ce3e4ef13e7846f56f289d4dcac5b57a6ed1cd7d26ce82ed9b243e3e696d8"),
    "MEGADATA.EEA": (2213377, "fc606502cd14cd2de8b84b3769ac273aaefa09872da9608855b206a25e7b7416"),
    "MEGADATA.IDX": (3040, "61c7dc75ffe97258c796c353b6dc6420e29477257de145126f1d020f8f3e2a35"),
    "SCEN0.SSM": (139072, "5cec6eaaf7a14b76ce39d59ac7a5421495488917e263fd11e976df062ac7b741"),
    "SCEN1.SSM": (139072, "6da96919c811793cd4156a1129df88beddd1e3b871a6ce3934af9bbb5a6a1d79"),
    "SCEN2.SSM": (139072, "7f5240bb0cf98a93e8eaf4bf51e3284ce0a2ce0ec226c7b43f5b0747d0203d27"),
    "SCEN3.SSM": (139072, "483131fbfb925946b7ebc5b2ba52f7cb4bee7efeffa8dd55503ce793d43a93c7"),
    "SCEN4.SSM": (139072, "b71edd14ecaa93432b5eadb2be472326533b8a019235bed0a61ace7e1b1b4f19"),
    "SCEN5.SSM": (139072, "924ea02f7325022ecf722cfc7658e8f74e268ba5a89094dcf962797ed298d01d"),
    "SCEN6.SSM": (139072, "e3fafb762187739f8ba4e93897a43d9c8b17bbd3ef04686a1ab4e5b8e0fbc3af"),
    "SCEN7.SSM": (139072, "2ff825fb8af11e3e578da2d56637ef8f509d3632c3593ae658b63736b5e5d03a"),
    "SIMFARM.EXE": (595897, "8b86a2d3d07e0b6f77ce491e27e538feeccf5d1af149f42bc0f6a0631c3e58ce"),
    "SOUND/SIMFARM.OPL": (5591, "a3b073668f8f2c5c420392dbafbe3edc6d78ae21738485437c4220e2eef3b5b4"),
}

_MAX_FILES = 8192
_MAX_ZIP = 32 * 1024 * 1024


def _link(info):
    # Include Windows junctions and other reparse points on Python 3.9.
    return (stat.S_ISLNK(info.st_mode) or
            bool(getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT))


def _folder(root):
    pending = [root]
    count = 0
    while pending:
        folder = pending.pop()
        with os.scandir(folder) as entries:
            for entry in entries:
                count += 1
                if count > _MAX_FILES:
                    raise ValueError("Too many files. Select the DOS installation folder itself.")
                info = entry.stat(follow_symlinks=False)
                if _link(info):
                    continue
                path = Path(entry.path)
                if stat.S_ISDIR(info.st_mode):
                    pending.append(path)
                elif stat.S_ISREG(info.st_mode):
                    yield path.relative_to(root).as_posix(), path


def _select(entries):
    """Match only the allowlist, all under a single common DOS installation."""
    selected = {}
    root = None
    for name, item in entries:
        name = name.replace("\\", "/")
        if not name or name.endswith("/"):
            continue
        parts = [p.upper() for p in name.split("/") if p not in ("", ".")]
        if not parts:
            continue
        key = parts[-1] if parts[-1] in REQUIRED else "/".join(parts[-2:])
        if key not in REQUIRED:
            continue
        if name.startswith("/") or ".." in parts or ":" in name or "\0" in name:
            raise ValueError(f"Unsafe path for DOS file {key}")
        parent = parts[:-(1 + key.count("/"))]
        if root is None:
            root = parent
        if root != parent:
            raise ValueError("Multiple or mixed DOS installations. Select a single game folder.")
        if key in selected:
            raise ValueError(f"Duplicate DOS file (case-insensitive): {key}")
        selected[key] = item
    missing = sorted(REQUIRED.keys() - selected.keys())
    if missing:
        detail = ", ".join(missing[:4]) + (" ..." if len(missing) > 4 else "")
        raise ValueError(f"Missing {len(missing)} English DOS file(s): {detail}")
    return selected


def _verified(selected, archive=None):
    files = {}
    for key, (size, digest) in REQUIRED.items():
        item = selected[key]
        if archive is None:
            info = item.lstat()
            if _link(info) or not stat.S_ISREG(info.st_mode):
                raise ValueError(f"Not a regular DOS file: {key}")
            length = info.st_size
        else:
            kind = stat.S_IFMT(item.external_attr >> 16)
            if item.create_system == 3 and kind not in (0, stat.S_IFREG):
                raise ValueError(f"Not a regular ZIP entry: {key}")
            if item.flag_bits & 1 or item.compress_type not in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
                raise ValueError(f"Use a standard, unencrypted stored or deflated ZIP for {key}")
            length = item.file_size
        if length != size:
            raise ValueError(f"Unsupported DOS file {key}: expected {size} bytes, found {length}")
        with (archive.open(item) if archive is not None else item.open("rb")) as stream:
            data = stream.read(size + 1)
        if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"SHA-256 mismatch for {key}. Use the supported original English DOS release.")
        files[key] = data
    return files


def _check_entry_limit(stream):
    # ZipFile constructs its entire index on open. Bound its size first,
    # even for an archive consisting of hundreds of thousands of empty files.
    count = 0
    tail = b""
    for block in iter(lambda: stream.read(65536), b""):
        data = tail + block
        count += data.count(b"PK\x01\x02")
        if count > _MAX_FILES:
            raise ValueError("Too many ZIP entries. Select the DOS installation folder itself.")
        tail = data[-3:]
    stream.seek(0)


def _read(source):
    info = source.lstat()
    if _link(info):
        raise ValueError("Select the actual DOS folder or ZIP, not a symbolic link.")
    if stat.S_ISDIR(info.st_mode):
        return _verified(_select(_folder(source)))
    if not stat.S_ISREG(info.st_mode) or info.st_size > _MAX_ZIP:
        raise ValueError("Select a DOS folder or ZIP up to 32 MiB.")
    try:
        with source.open("rb") as stream:
            _check_entry_limit(stream)
            with zipfile.ZipFile(stream) as archive:
                files = _select((m.orig_filename, m) for m in archive.infolist())
                return _verified(files, archive)
    except (zipfile.BadZipFile, NotImplementedError, EOFError, zlib.error) as exc:
        raise ValueError(f"Damaged or unsupported DOS ZIP: {exc}") from exc


def normalize(source: Path, destination: Path) -> None:
    """Write a new private SimFarm/... ZIP. Validate before creating any output."""
    files = _read(Path(source))
    destination = Path(destination)
    stream = open(destination, "xb", opener=lambda path, flags: os.open(path, flags, 0o600))
    try:
        with stream, zipfile.ZipFile(stream, mode="w") as out:
            for key, data in files.items():
                out.writestr(zipfile.ZipInfo("SimFarm/" + key), data)
    except BaseException:
        destination.unlink(missing_ok=True)
        raise

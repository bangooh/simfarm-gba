from contextlib import redirect_stdout, redirect_stderr
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import build
import toolchain


class BuilderTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.base = Path(temp.name)
        self.out = self.base / "테스트 1.gba"

    def test_output_protection(self):
        for path in [self.out, self.out.with_suffix(".GBA"), self.out.with_suffix(".sAv")]:
            path.write_bytes(b"existing")
            with self.assertRaises(ValueError):
                build.write_output(self.out, b"new")
            self.assertEqual(path.read_bytes(), b"existing")
            path.unlink()
        build.write_output(self.out, b"new")
        self.assertEqual(self.out.read_bytes(), b"new")

    def test_no_output_for_invalid_input(self):
        archive = self.base / "invalid.zip"
        archive.write_bytes(b"test")
        with redirect_stderr(StringIO()), redirect_stdout(StringIO()), patch("toolchain.stage") as stage:
            self.assertEqual(build.main([str(archive), "-o", str(self.out)]), 1)
        stage.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_reject_wrong_extension(self):
        with self.assertRaises(ValueError):
            build.check_destination(self.out.with_suffix(".sav"))

    def test_mismatched_tools(self):
        (self.base/"opl3.c").write_bytes(b"wrong")
        with self.assertRaises(ValueError):
            toolchain.source("opl3.c", self.base)
        with self.assertRaises(ValueError):
            toolchain.header_bytes(bytes(192))

    def test_missing_tool_stops_build(self):
        with patch("toolchain.LOCAL", self.base):
            with self.assertRaisesRegex(ValueError, "opl3.c"):
                toolchain.stage(self.base, None, None)
        self.assertEqual(list(self.base.iterdir()), [])

    def test_local_tool_line_endings(self):
        from hashlib import sha256
        expected = b"test source\n"
        path = self.base / "opl3.c"
        path.write_bytes(b"test source\r\n")
        with patch.dict(toolchain.PINS, {path.name: sha256(expected).hexdigest()}):
            self.assertEqual(toolchain.source(path.name, self.base), expected)

    def test_bad_rom_header(self):
        for size in (0, 191, 192, 193, 65536):
            with self.assertRaises(ValueError):
                build.verify(bytes(size))

    def test_no_game_products_in_source(self):
        for path in (build.ROOT / "src").iterdir():
            if path.is_file():
                self.assertNotIn(path.name, build.GENERATED)
                self.assertIn(path.suffix, {".h", ".c", ".s", ".ld", ".py"})

    def test_release_identifiers(self):
        from src.version import VERSION, ROM_HEADER, ROM_NAME
        self.assertRegex(VERSION, r"^\d+\.\d+\.\d+$")
        self.assertEqual(ROM_HEADER[:12].rstrip(b"\0"), ("SIMFARM" + VERSION).encode("ascii"))
        self.assertEqual(ROM_HEADER[12:], b"BSF600\x96")
        self.assertEqual(ROM_NAME, "SimFarm-" + VERSION + ".gba")
        with redirect_stdout(StringIO()) as text, self.assertRaises(SystemExit) as exit_info:
            build.main(["--version"])
        self.assertEqual(exit_info.exception.code, 0)
        self.assertEqual(text.getvalue().strip(), "SimFarm GBA " + VERSION)

    def test_title_version_bounds(self):
        from src.version import VERSION, stamp_version

        class Surface:
            height = 160

            def __init__(self):
                self.cells = {}

            def getpixel(self, point):
                return self.cells.get(point, 0)

            def putpixel(self, point, color):
                self.cells[point] = color

        image = Surface()
        stamp_version(image, [321, 0, 0x7fff])
        white = {point for point, color in image.cells.items() if color == 2}
        x, y = zip(*white)
        self.assertEqual((min(x), min(y), max(y)), (2, 154, 158))
        self.assertEqual(max(x), 6 + sum(2 if c == "." else 4 for c in VERSION))
        self.assertEqual(set(image.cells), white | {(x + 1, y + 1) for x, y in white})

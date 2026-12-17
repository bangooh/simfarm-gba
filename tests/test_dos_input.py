"""Synthetic input checks. Set SIMFARM_TEST_INPUT to also test your own DOS files."""

import hashlib
import os
from pathlib import Path
import stat
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import dos_input


class DirectoryOrArchive(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.work = Path(temp.name)
        self.out = self.work / "normalized.zip"
        self.payloads = {
            "SIMFARM.EXE": b"not executable",
            "MEGADATA.EEA": b"dummy data",
            "CROPS/TEST.CRP": b"dummy crop",
            "SOUND/SIMFARM.OPL": b"dummy sound",
        }
        required = {name: (len(data), hashlib.sha256(data).hexdigest())
                    for name, data in self.payloads.items()}
        manifest = patch.object(dos_input, "REQUIRED", required)
        manifest.start()
        self.addCleanup(manifest.stop)

    def _folder(self):
        root = self.work / "Original files"
        for name, data in self.payloads.items():
            path = root / "nested" / name.lower()
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        (root / "nested" / "SAVE1.SSM").write_bytes(b"player save")
        return root

    def _zip(self, members, compression=zipfile.ZIP_DEFLATED):
        path = self.work / "wrapper with spaces.dat"
        with zipfile.ZipFile(path, "w", compression=compression) as z:
            for key, value in members.items():
                z.writestr(key, value)
        return path

    def _check_output(self):
        with zipfile.ZipFile(self.out) as z:
            self.assertEqual(z.namelist(), ["SimFarm/" + key for key in self.payloads])
            for key, data in self.payloads.items():
                self.assertEqual(z.read("SimFarm/" + key), data)
        if os.name != "nt":
            self.assertFalse(self.out.stat().st_mode & 0o077)

    def test_equivalent_folder_and_zip(self):
        folder = self._folder()
        dos_input.normalize(folder, self.out)
        self._check_output()
        baseline = self.out.read_bytes()
        self.out.unlink()
        members = {"./WRAPPER/a\\" + p.lower().replace("/", "\\"): data
                   for p, data in self.payloads.items()}
        members["WRAPPER/a/OTHER.CRP"] = b"not an input"
        members["unrelated.txt"] = b"irrelevant"
        source = self._zip(members)
        before = source.read_bytes()
        dos_input.normalize(source, self.out)
        self._check_output()
        self.assertEqual(self.out.read_bytes(), baseline)
        self.assertEqual(source.read_bytes(), before)

    def test_reject_bad_or_ambiguous_sources(self):
        for msg, entries in [
            ("Duplicate", {**self.payloads, "simfarm.exe": b""}),
            ("Multiple", {**self.payloads, "second/simfarm.exe": b""}),
            ("Unsafe", {**self.payloads, "../SimFarm.EXE": b""}),
            ("Unsafe", {**self.payloads, "C:\\DOS\\simfarm.exe": b""}),
            ("Missing", {"MEGADATA.EEA": b"dummy data"}),
            ("expected", {**self.payloads, "SIMFARM.EXE": b""}),
            ("SHA-256", {**self.payloads, "MEGADATA.EEA": b"DUMMY DATA"}),
        ]:
            with self.subTest(msg=msg):
                with self.assertRaisesRegex(ValueError, msg):
                    dos_input.normalize(self._zip(entries), self.out)
                self.assertFalse(self.out.exists())

    def test_nested_archive_irrelevant_files_not_copied(self):
        source = self._zip({**self.payloads, "old.zip": b"not a zip"}, zipfile.ZIP_STORED)
        dos_input.normalize(source, self.out)
        self._check_output()

    def test_malformed_zip_and_limits(self):
        src = self.work / "invalid.zip"
        src.write_bytes(b"not a ZIP")
        with self.assertRaisesRegex(ValueError, "ZIP"):
            dos_input.normalize(src, self.out)
        with patch.object(dos_input, "_MAX_FILES", 2):
            for src in [self._folder(), self._zip(self.payloads)]:
                with self.assertRaisesRegex(ValueError, "Too many"):
                    dos_input.normalize(src, self.out)
        with patch.object(dos_input, "_MAX_ZIP", 10):
            with self.assertRaisesRegex(ValueError, "ZIP"):
                dos_input.normalize(self._zip(self.payloads), self.out)
        self.assertFalse(self.out.exists())

    def test_no_follow_links(self):
        folder = self._folder()
        actual = self.work / "outside"
        sound = folder / "nested/sound"
        sound.rename(actual)
        try:
            sound.symlink_to(actual, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("Creating directory symlinks not supported")
        with self.assertRaisesRegex(ValueError, "Missing"):
            dos_input.normalize(folder, self.out)
        sound.unlink()
        actual.rename(sound)
        (sound / "simfarm.opl").rename(actual)
        (sound / "simfarm.opl").symlink_to(actual)
        with self.assertRaisesRegex(ValueError, "Missing"):
            dos_input.normalize(folder, self.out)
        self.assertFalse(self.out.exists())

    def test_no_zip_symlinks(self):
        info = zipfile.ZipInfo("SIMFARM.EXE")
        info.create_system = 3
        info.external_attr = (stat.S_IFLNK | 0o777) << 16
        members = dict(self.payloads)
        members[info] = members.pop("SIMFARM.EXE")
        with self.assertRaisesRegex(ValueError, "regular ZIP"):
            dos_input.normalize(self._zip(members), self.out)
        self.assertFalse(self.out.exists())

    def test_exclusive_and_failed_writes(self):
        src = self._zip(self.payloads)
        self.out.write_bytes(b"keep this")
        with self.assertRaises(FileExistsError):
            dos_input.normalize(src, self.out)
        self.assertEqual(self.out.read_bytes(), b"keep this")
        self.out.unlink()
        with patch.object(zipfile.ZipFile, "writestr", side_effect=OSError("simulated failure")):
            with self.assertRaisesRegex(OSError, "simulated failure"):
                dos_input.normalize(src, self.out)
        self.assertFalse(self.out.exists())


class OriginalData(unittest.TestCase):
    @unittest.skipUnless(os.getenv("SIMFARM_TEST_INPUT"), "optional original DOS data")
    def test_reference(self):
        with tempfile.TemporaryDirectory() as d:
            out = Path(d) / "input.zip"
            dos_input.normalize(Path(os.environ["SIMFARM_TEST_INPUT"]), out)
            with zipfile.ZipFile(out) as z:
                self.assertEqual(len(z.namelist()), 36)
                self.assertEqual(sum(i.file_size for i in z.infolist()), 4071841)
                self.assertIsNone(z.testzip())


if __name__ == "__main__":
    unittest.main()

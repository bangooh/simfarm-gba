"""Compare the fixed EXAMINE captions to the original records when available."""
import os
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
from zipfile import ZipFile
import dos_input
from src.dos_text import examine_rows

class Examine106(unittest.TestCase):
    @unittest.skipUnless(os.getenv("SIMFARM_TEST_INPUT"), "optional English DOS input")
    def test_examine(self):
        with TemporaryDirectory() as temp:
            normalized = Path(temp)/'input.zip'
            dos_input.normalize(Path(os.environ['SIMFARM_TEST_INPUT']), normalized)
            with ZipFile(normalized) as z:
                idx = list(struct.iter_unpack('<16sI', z.read('SimFarm/MEGADATA.IDX')))
                data = z.read('SimFarm/MEGADATA.EEA')
            at = next(i for i, (key, _) in enumerate(idx) if key.rstrip(b'\0') == b'itemtext.dat')
            raw = data[idx[at][1]:idx[at+1][1]]
        rows = examine_rows(raw)
        self.assertEqual(len(rows), 89)
        self.assertEqual(sum(bool(row[2]) for row in rows), 51)
        self.assertEqual(rows[15][:4], ['ROCKS', '', 'PETRIFIED ANCIENT', 'LLAMA DROPPINGS.'])
        self.assertEqual(rows[56][6:8], ['GREEN = ON', 'RED = OFF'])
        original = raw.decode('cp437').splitlines()
        for i, row in enumerate(rows):
            offset = 8*i if i < 88 else 1026
            source = ''.join(original[offset:offset+7]).replace('@','').replace('~','').upper()
            self.assertEqual(''.join(source.split()), ''.join(''.join(row).split()), i)
            self.assertEqual(row[1], '', i)

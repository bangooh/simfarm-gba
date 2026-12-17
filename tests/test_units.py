import ast
from pathlib import Path
from fractions import Fraction
import unittest
class TestUnits(unittest.TestCase):
    def test_weather_thermometer(self):
        # Isolate the converter function to avoid running the DOS asset build.
        path = Path(__file__).resolve().parents[1]/"src"/"panels74.py"
        module = ast.parse(path.read_text(encoding="utf-8"))
        module.body = [x for x in module.body if isinstance(x, ast.FunctionDef) and x.name=="celsius105"]
        namespace = {}
        exec(compile(module,str(path),"exec"), namespace)
        convert = namespace["celsius105"]
        for f in range(161):
            self.assertEqual(convert(f), round(Fraction(5*(f-32),9)))
        self.assertEqual([convert(f) for f in (0,31,32,55,70,74,160)], [-18,-1,0,13,21,23,71])

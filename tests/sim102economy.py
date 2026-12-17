"""Compare the ROM's weekly market loop with the supplied English DOS executable.
Run from the source directory after generating stock headers. No DOS data exported.
"""
from pathlib import Path
import hashlib, os, struct, subprocess, tempfile, zipfile
ZIP = Path(os.environ.get("SIMFARM_TEST_INPUT", Path.home()/"Downloads"/"Sim-Farm_DOS_EN.zip"))
def word(buf, at):
    return struct.unpack_from("<H",buf,at)[0]
def stock(z):
    crops = {Path(k).name:z.read(k) for k in z.namelist() if k.endswith(".CRP")}
    assert hashlib.sha256(b"".join(crops[k] for k in sorted(crops))).hexdigest()=="768620005db9029c888fe78b6a60db64f5ab08b4904bacd778df73a91991f4bf"
    return crops
with zipfile.ZipFile(ZIP) as z:
    exe=z.read("SimFarm/SIMFARM.EXE")
    if hashlib.sha256(exe).hexdigest()!="8b86a2d3d07e0b6f77ce491e27e538feeccf5d1af149f42bc0f6a0631c3e58ce":
        raise ValueError("Wrong DOS release")
    crops=stock(z)
    farms=[z.read(f"SimFarm/SCEN{n}.SSM") for n in range(8)]
assert word(exe,8)*16==0x2200
# The loan and tax schedules are independent source-derived formulas,
# while price updates and the RNGs run under an instruction interpreter.
def check(at,hexbytes):
    if not exe.startswith(bytes.fromhex(hexbytes),at):
        raise ValueError("DOS instruction mismatch at "+hex(at))
for addr,op in [
    (0xcc20,'26a15612c1e002'),(0xcde2,'26833e56120c'),(0xcded,'26c70656120000'),
    (0xcfa6,'9ad000fd05250700'),(0xcfb1,'8346fa08'),
    (0xd029,'0ee81df5'),(0xc566,'9a2e00661a'),(0xc5d3,'7319'),
    (0xc5e2,'262906aeb3261916b0b3'),(0xc5f8,'26a3aeb3'),(0xc65b,'26a3b2b3'),
    (0x47558,'ff36a4b36a0552500ee87e01'),(0x476fa,'8b460ac1e002'),
    (0x47705,'6a64'),(0x47712,'9a92348400'),(0x47719,'9af8338400'),
    (0x47726,'9af8338400'),(0x47743,'c746f80100'),(0x1d587,'9af8338400'),
    (0x1d5a7,'6a63'),(0x1d5b0,'9af8338400')]:
    check(addr,op)
for i,m in enumerate([2,6,9,0]):
    check(0xd009+i*8,'26833e5612%02x'%m)
assert (exe[0x1d52f]<<16|word(exe,0x1d538),exe[0x1d557]<<16|word(exe,0x1d560))==(150000,500000)
assert [exe[i] for i in (0x1d53f,0x1d567,0x1d57e)]==[10,5,3]
# DOS loads the CRP price into the trade record and current history cell, replacing stale SSM prices.
check(0x466d0,'268b95cec5')
check(0x466d9,'268997386f')
check(0x466e2,'6bd93c')
check(0x466e9,'2689973afa')
check(0x46712,'268b85d2c5c1e802')
check(0x4671e,'26898762723d0500730726c78762720500')
assert word(exe,0x4665b)+word(exe,0x466d3)-word(exe,0x4667d)==5410
assert word(exe,0x4665b)+word(exe,0x46715)-word(exe,0x4667d)==5414
stale=0
pack=bytearray(exe[:0x4b018])
for raw in farms:
    pack.extend(struct.pack('<HH',word(raw,136951),4*raw[136949]+raw[136945]))
    for i in range(16):
        name=raw[135571+14*i:135585+14*i].split(b'\0')[0].decode().upper()
        stale += word(raw,133524+(21+i)*18+6)!=word(crops[name],5410)
        pack.extend(struct.pack('<HH',word(crops[name],5410),word(crops[name],5414)))
print('SSM vs startup CRP quotes:',stale,'differences across 128 records')
with tempfile.TemporaryDirectory() as d:
    target=str(Path(d)/"economy")
    subprocess.run([os.environ.get("CC","clang"),"-O2","-fsanitize=undefined",
                    "-fno-sanitize-recover=all",str(Path(__file__).resolve().with_suffix(".c")),"-I.","-o",target],check=True)
    subprocess.run([target],input=pack,check=True)

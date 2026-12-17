"""Build the traffic replay and feed it verified DOS tables and raw scenarios."""
import hashlib,os,struct,subprocess,tempfile
from pathlib import Path
from zipfile import ZipFile
with ZipFile(os.environ.get('SIMFARM_TEST_INPUT',Path.home()/'Downloads/Sim-Farm_DOS_EN.zip')) as z:
    exe=z.read('SimFarm/SIMFARM.EXE')
    assert hashlib.sha256(exe).hexdigest()=='8b86a2d3d07e0b6f77ce491e27e538feeccf5d1af149f42bc0f6a0631c3e58ce'
    assert exe[0xd6f4:0xd6f9]==bytes.fromhex('9af41c3606')
    assert exe[0xd7a8:0xd7ae]==bytes.fromhex('26f687254c08')
    assert exe[0xd7e7:0xd7ed]==bytes.fromhex('807efe047f03')
    data=bytearray(exe[0x865ca:0x865ca+28])
    for k in [0,1,124]:
        data.extend((struct.unpack_from('<H',exe,0x4f4c6+2*k)[0],exe[0x4f602+k]))
    assert data[-6:]==bytes((150,11,161,11,172,2))
    for i in range(8):
        b=z.read('SimFarm/SCEN%d.SSM'%i)
        data.extend(b[136951:136953])
        data.extend((8*b[136971],8*b[136973]))
        data.extend(b[39556:39684])
        data.extend(b[86724:132804])
with tempfile.TemporaryDirectory() as d:
    subprocess.run([os.environ.get('CC','clang'),'-O1','-fsanitize=undefined','-fno-sanitize-recover=all',str(Path(__file__).resolve().with_suffix(".c")),"-I.",'-o',d+'/traffic'],check=True)
    subprocess.run([d+'/traffic'],input=data,check=True)

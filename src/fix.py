from pathlib import Path
from version import ROM_HEADER
p=Path('field.gba')
d=bytearray(p.read_bytes())
# Zig's ELF objcopy may fill an IWRAM overlay with zeroes. Copy its
# actual file-backed ELF segment to the ROM load address in either case.
import struct
elf=Path('test.elf').read_bytes()
assert elf[:6]==b'\x7fELF\x01\x01'
off=struct.unpack_from('<I',elf,28)[0]
entry,count=struct.unpack_from('<HH',elf,42)
found=False
for j in range(count):
    kind,start,ram,rom,size,mem,flags,align=struct.unpack_from('<8I',elf,off+j*entry)
    if kind!=1 or not size or ram!=0x03004800: continue
    pos=rom-0x08000000
    assert 192<=pos<=len(d) and size==mem and size<=6144 and not found
    code=elf[start:start+size]
    assert len(code)==size and any(code)
    d[pos:pos+size]=code
    found=True
assert found
logo=Path('header.bin').read_bytes()
assert len(logo)==156
d[4:160]=logo
d[160:179]=ROM_HEADER
d[189]=(-sum(d[160:189])-25)&255
p.write_bytes(d)
assert len(d)<=32*1024*1024
p.write_bytes(d.ljust((len(d)+3)&~3,b'\xff'))

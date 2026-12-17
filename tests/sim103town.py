"""Compare stock DOS weather and town logic with a generated host build.

Run in the generated source directory. SIMFARM_TEST_INPUT selects the English
DOS ZIP. Only the dry-day classifier runs under an instruction interpreter.
All other reference steps use checked DOS instructions or original SSM data.
"""
from pathlib import Path
import hashlib, os, struct, subprocess, tempfile, zipfile

with zipfile.ZipFile(os.environ.get('SIMFARM_TEST_INPUT',Path.home()/'Downloads/Sim-Farm_DOS_EN.zip')) as z:
    exe=z.read('SimFarm/SIMFARM.EXE')
    farms=[z.read('SimFarm/SCEN%d.SSM'%n) for n in range(8)]
assert hashlib.sha256(exe).hexdigest()=='8b86a2d3d07e0b6f77ce491e27e538feeccf5d1af149f42bc0f6a0631c3e58ce'
def check(addr, signature):
    assert exe.startswith(bytes.fromhex(signature),addr),hex(addr)
def word(a):
    return struct.unpack_from('<H',exe,a)[0]
pack=bytearray()
def write(*values):
    pack.extend(struct.pack('<'+'H'*len(values),*(v & 65535 for v in values)))

# Extract rain/snow masks independently from the stores to BP-relative locals.
p=0x1e648
days={}
while p<0x1e7a1:
    op=exe[p]
    if op==0x2a: al=0;p+=2
    elif op==0xb0: al=exe[p+1];p+=2
    elif op==0x88: days[exe[p+2]]=al;p+=3
    elif op==0xc6: days[exe[p+2]]=exe[p+3];p+=4
    else: raise AssertionError(hex(p))
assert len(days)==112
check(0x8257,'a902007402b201a904007402b60132d6d0ead1d8e2e8')
check(0x1e91d,'9a7d00fd0524078846fe')
def classify(temp,r):
    pc=0x1e927
    for _ in range(32):
        op=exe[pc]
        if op==0x83:
            assert exe[pc+1:pc+3]==b'\x7e\x06'
            delta=temp-exe[pc+3];pc+=4
        elif op==0x80:
            assert exe[pc+1:pc+3]==b'\x7e\xfe'
            delta=r-exe[pc+3];pc+=4
        elif op==0x3c:
            delta=r-exe[pc+1];pc+=2
        elif op in (0x74,0x75,0x7e,0x7f,0xeb):
            jump={0x74:delta==0,0x75:delta!=0,0x7e:delta<=0,0x7f:delta>0,0xeb:True}
            pc+=2+(struct.unpack_from('b',exe,pc+1)[0] if jump[op] else 0)
        elif op==0x2b:
            assert exe[pc+1]==0xc0
            return 0
        elif op==0xb8: return word(pc+1)
        else: raise AssertionError(hex(pc))
    raise AssertionError('unexpected dry-day control flow')
for addr,op in [(0x1e5ab,'26832efe2306'),(0x1e5b8,'26832efe2302'),(0x1e5d2,'268306fe2308'),
                (0x1e5ef,'26832efe2303'),(0x1e603,'26832efe2302'),(0x1e610,'26ff0efe23'),
                (0x1e7a5,'26833efe2308'),(0x1e7b1,'c1f803'),(0x1e7de,'26833efe23f8')]:
    check(addr,op)
for farm in farms:
    seed=struct.unpack_from('<H',farm,136951)[0]
    soil,balance=8,0
    for w in range(480):
        base=132804+3*(w%240)
        wind,rain,temp=farm[base:base+3]
        key=(128 if temp<=32 else 188)+7*rain
        codes=[]
        for d in range(7):
            c=days[key+d]
            if c<3:
                for _ in range(8):
                    seed=seed//2+32768*int(bool(seed&2)!=bool(seed&4))
                c=classify(temp,seed%8)
            codes.append(c)
        write(seed,wind,temp,*codes)
        for c in codes:
            if c>=3: balance+=exe[0x1e5d7]
            elif wind>=exe[0x1e5e8]: balance-=exe[(0x1e5b0,0x1e5f4,0x1e608)[c]]
            elif not c: balance-=exe[0x1e5bd]
            else: balance-=1
            write(balance)
        if abs(balance)>=8:
            soil=min(12,max(0,soil+balance//8))
            balance=0
        write(soil,balance)

# Fiscal trace. The old R102 implementation lost the reserve on a new farm,
# always returned to the centre, and used a full-width maintenance product.
for a,s in [(0x4061b,'26c7068e75409c'),(0x4062d,'26c7068a75c012'),
            (0x1d5fe,'2669061275c800'),(0x1d608,'c746fa0000'),
            (0x3b3cb,'80b89c94057506b80100'),(0x3b1a3,'833e8a7519'),
            (0x3b1bb,'832e8a7519'),(0x3b1f6,'83068a7519'),(0x3be91,'e86406'),
            (0x3c566,'3b16927574ac'),(0x3c570,'26390e30d574a1'),
            (0x3c5b9,'807efe07'),(0x3c8b1,'03061675')]:
    check(a,s)
ds=0x846f0
assert word(ds+0x7516)==15000 and exe[ds+0x9cac:ds+0x9cbc]==bytes([13]*16)
write(word(0x40620),word(0x40632),word(0x1d603))
for farm in farms:
    owners=list(farm[135796:135796+144*7:7])
    zone=list(farm[135795:135795+144*7:7])
    wet=[False]*144
    for p in range(9216):
        if farm[86725+5*p]&48: wet[(p//768)*12+p%96//8]=True
    hub=farm[136971]*12+farm[136973]
    i=farm[136975]*12+farm[136976]
    reserve=0
    pot=struct.unpack_from('<i',farm,137020)[0]
    for tick in range(480):
        if tick%48==0: pot+=(-6500,16000,8000,4000,30000)[tick//48%5]
        if pot>=25 and (zone[i]>>4)<13:
            if zone[i]!=5: zone[i]+=16
            pot-=25
        elif pot<0:
            if zone[i]>>4 or zone[i]==5:
                if zone[i]!=5: zone[i]-=16
                pot=min(0,pot+25)
            elif i!=hub:
                owners[i]=0
                a,b=divmod(i,12)
                i=next((j for d in range(1,7) for j,v in enumerate(owners) if v==2 and
                        j//12!=hub//12 and j%12!=hub%12 and a-d<=j//12<a+d and b-d<=j%12<b+d),hub)
        vote=0
        if tick%48==47:
            tax=(14000,52000,9000,14000,84000)[tick//48%5]
            pot+=tax
            cost=sum(z>>4 for z,v in zip(zone,owners) if v==2)*word(0x1d603)%65536
            pot-=cost
            if pot<0:
                pot,reserve=min(0,reserve+pot),max(0,reserve+pot)
            else:
                pot-=tax//4;reserve+=tax//4
                if reserve>=word(ds+0x7516):
                    lots=[j for j in range(144) if owners[j]==0 and not wet[j]]
                    if lots:
                        i=min(lots,key=lambda j:max(1,abs(j//12-hub//12),abs(j%12-hub%12)))
                        vote=1;reserve-=word(ds+0x7516);zone[i]=165;owners[i]=2
        write(i,zone[i],pot,pot>>16,reserve,reserve>>16,vote)
# Animal consumption and shelter branches, and tower withdrawal for a
# single empty trough. Independent from barn placement and route finding.
for a,op in [(0x12dc2,'8a84f821'),(0x12df1,'8a84fc21'),(0x12dd4,'3dff00'),
             (0x12e1f,'26803edc43207c08'),(0x12e27,'26803edc435f7e1e'),
             (0x12e39,'26f687026404'),(0x12e41,'6a05'),(0xc2e0,'6a40'),
             (0xc2e4,'9a0403d417'),(0xc2ef,'d1e0'),(0x1a27b,'2683bf008448'),
             (0x1a295,'3bc87305'),(0x1a2a5,'26c7870a840000')]:
    check(a,op)
for sp in range(4):
    write(exe[ds+0x21f8+160+sp],exe[ds+0x21fc+160+sp])
write(exe[0x12e24],exe[0x12e2c],exe[0x12e42],exe[0xc2e1])
with tempfile.TemporaryDirectory() as tmp:
    path=str(Path(tmp)/'town')
    subprocess.run([os.environ.get('CC','clang'),'-I.','-O1','-fsanitize=undefined',
                    '-fno-sanitize-recover=all',str(Path(__file__).resolve().with_suffix('.c')),'-o',path],check=True)
    subprocess.run([path],input=pack,check=True)

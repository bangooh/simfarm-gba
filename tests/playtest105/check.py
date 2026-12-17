"""Use each case's displayed money, regions and road pixels, and read-only gameplay checkpoints."""
from pathlib import Path
from PIL import Image
import sys,json
from collections import Counter
out=Path(sys.argv[1]).resolve()
s=json.loads((out/'states.json').read_text())
checks=[]
def test(area,case,ok,observed):
    msg=f"{'PASS' if ok else 'CHECK'} {area:>3} {case:16s} {observed}"
    print(msg)
    checks.append((area,case,bool(ok),str(observed)))
def img(case,tag):
    with Image.open(out/case/(tag+'.png')) as im:return im.convert('RGB')
def dif(a,b):
    return sum(x!=y for x,y in zip(a.getdata(),b.getdata()))
def ledger(case,tag):
    digits=['75557','26227','71747','71717','55711','74717','74757','71222','75757','75717']
    im=img(case,tag)
    def read(side,row):
        y=8+2+row*6-(row>=2)-(row>=14)
        result=''
        for x in range((225 if side else 120)-4,55,-4):
            bits=''.join(str(sum((4>>j) for j in range(3) if max(im.getpixel((x+j,y+i)))<32)) for i in range(5))
            if bits=='00000':break
            if bits not in digits:raise RuntimeError(f"Cannot read {case} {tag} {side} {row}: {x} {bits}")
            result=digits.index(bits).__str__()+result
        return int(result)
    return (read(0,2),read(0,3),read(0,5),read(0,10),read(1,3))
for k in ['road','dirt','cow','tractor','control']:
    if k not in s: continue
    end=s[k]['after']; data=(end['running'],end['now'],end['cash'],s[k]['speed']['running'])
    test(1,k,data==(2,30,40000,2),data)
for k,rate in [('fast',3),('slow',1)]:
    if k in s:
        data=(s[k]['before']['running'],s[k]['cancel']['running'],s[k]['cancel']['mode'])
        test(1,k,data==(rate,rate,0),data)
if 'paused' in s:
    data=[s['paused'][f]['running'] for f in ['pause','cancel','after']]
    test(1,'already paused',data==[0]*3,data)
if 'save' in s:
    d=s['save']
    data=(d['stored']['active'],d['stored']['now'],d['dismiss']['now'],d['target']['slot']+1,d['confirm']['confirm'],d['loaded']['active'],d['loaded']['now'],d['loaded']['cash'])
    test(2,'quit / reboot',data==(1,29,30,1,1,1,30,40000),data)
if 'cancel_quit' in s:
    d=s['cancel_quit']
    data=(d['confirm']['confirm'],d['back']['confirm'],d['back']['mode'],d['cancel']['now'],d['loaded']['now'])
    test(2,'cancel overwrite',data==(1,0,9,30,29),data)
if 'quit_two' in s:
    d=s['quit_two']
    data=(d['saved']['active'],d['target']['slot']+1,d['confirm']['confirm'],d['list']['slot']+1,d['loaded']['active'])
    test(2,'quit in slot 2',data==(2,2,1,2,2),data)
if 'latest' in s:
    d=s['latest']
    data=(d['target']['slot']+1,d['saved']['active'],d['list']['slot']+1,d['loaded']['active'])
    test(2,'save as / reboot',data==(2,2,2,2),data)
if 'ledger' in s:
    data=ledger('ledger','ledger')
    test(3,'prior ledger',data==(40000,17300,0,705776,0),data)
if 'plane' in s:
    data=ledger('plane','ledger')
    test(3,'buy duster',data==(34000,23300,0,705776,6000),data)
    data=ledger('plane','after')
    test(3,'resell duster',data[:4]==(40000,17300,0,705776),data)
if 'contract' in s:
    data=ledger('contract','ledger')
    test(4,'open futures',data==(40000,17300,0,705776,0),data)
if 'schedule' in s:
    d=s['schedule']
    data=[(d[t]['now'],d[t]['week'],d[t]['actions']) for t in ('w1','next','tap')]
    test(7,'week rollover',data[0]==(12,13,2) and data[1][0]==13 and data[1][1]>13 and data[2][2]==0,data)
if 'schedule_left' in s:
    d=s['schedule_left']
    data=(d['next']['week'],d['left']['week'],d['set']['week'],d['set']['actions'])
    test(7,'lower boundary',data==(14,14,14,0),data)
if 'immediate' in s:
    d=s['immediate']
    data=(d['tap']['now'],d['tap']['week'],d['tap']['actions'])
    test(7,'early confirm',data==(12,13,0),data)
for case,a,b in [('harvest','ready','tap'),('fertilizer','accepted','duplicate')]:
    if case in s:
        changed=dif(img(case,a),img(case,b))
        labels=[s[case][tag]['actions' if case=='harvest' else 'alert'] for tag in [a,b]]
        test(7,case,changed>0 and labels==([4,5] if case=='harvest' else [18,17]),str(changed)+' pixels changed '+str(labels))
if 'field' in s:
    d=s['field']
    data=[(d[t]['alert'],d[t]['cash']) for t in ['blocked','placed','occupied','second']]
    test(8,'field,occupied',data==[(13,40000),(7,39600),(13,39600),(7,39200)],data)
if 'gap' in s:
    d=s['gap']
    before,after=d['preview'],d['built']
    x=8*(40-before['originX']);y=8*(61-before['originY'])
    r=(x,y,x+8,y+8)
    n=dif(img('gap','preview').crop(r),img('gap','built').crop(r))
    data=(n,before['cash']-after['cash'],d['inspect']['mode'])
    test(10,'preview vs road',data==(0,115,36),data)
for k in ['region','region_saved','region_a']:
    if k in s:
        p=img(k,'selected');q=img(k,'cancel')
        data=(dif(p,q),dif(p.crop((94,13,240,131)),q.crop((94,13,240,131))))
        test(14,k,data==(0,0),data)
(out/'results.json').write_text(json.dumps(checks,indent=1)+'\n')
print(sum(1 for r in checks if r[2]),'of',len(checks),'checks passed')

if not checks or not all(row[2] for row in checks):
    raise SystemExit(1)

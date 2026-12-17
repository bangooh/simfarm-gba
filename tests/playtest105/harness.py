from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
import csv,sys,subprocess,re,os,hashlib,json
TOP=Path(__file__).resolve().parent
def compile_game_interface(src,out):
    syms=subprocess.check_output(['nm','-n',str(src/'test.elf')],text=True)
    out.mkdir(parents=True,exist_ok=True)
    (out/'symbols.h').write_text(''.join(f'#define LOC_{name} 0x{addr}\n' for addr,name in re.findall(r'^([0-9A-Fa-f]+) [bBdD] (\w+)$',syms,re.M)))
    text=(src/'main.c').read_text()
    record=text[text.index('typedef unsigned char u8;'):text.index('#include "audio.h"')]
    state=(src/'state.h').read_text().split('} Save;')[0]+'} Save;'
    (out/'layout.h').write_text(record+state+'\n')
    lib=os.environ['MGBA_LIB']
    include=os.environ['MGBA_INCLUDE']
    subprocess.run([os.environ.get('CC','clang'),'-O2','-I'+str(out),'-I'+include,str(TOP/'probe.c'),'-L'+lib,'-Wl,-rpath,'+lib,'-lmgba','-lz','-o',str(out/'probe')],check=True)
    (out/'hash.txt').write_text(hashlib.sha256((src/'field.gba').read_bytes()).hexdigest()+'\n')
# M=Start S=Select ^v<> are directions. Each key 9 frames down, 29 up.
WEST='w90 AA<<AA w145 '
NEW='w90 AAAA w240 '
PLOT=NEW+'BvvvvvvAAAA M^>>A IFSTOP AAvA> '
SAVE=WEST+'MvAvvA w40 S^>^AA w60 '
TITLE='w90 AAAvvA w60 '
REPLAY={
'road': WEST+'B<vA @tool B @cancel w2400 @wait EVENT @after M^>>A @speed',
'dirt': WEST+'BvA @tool B @cancel w2400 @wait EVENT @after M^>>A @speed',
'cow':WEST+'MAA @delivery BBM @cancel w2400 @wait EVENT @after M^>>A @speed',
'tractor':WEST+'MA^^A @delivery BBM @cancel w2400 @wait EVENT @after M^>>A @speed',
'paused': WEST+'M^>>AvvA @pause B<vAB @cancel w700 @after',
'fast': WEST+'M^>>A^A @before B<vAB @cancel',
'slow': WEST+'M^>>AvA @before MAA BBM @cancel',
'control': WEST+'MABM @exit w2400 @wait EVENT @after M^>>A @speed',
'ledger':WEST+'M<<<<A @ledger',
'plane':WEST+'MA^^< @buy AA M<<<<A @ledger B<<<<AvA^ @sell ABB>>>>A @after',
'contract':WEST+'M<A> @before BBAv^AvA^A @locked BBM<A> @market B<<<A @ledger',
'field':WEST+'MA^^AA @blocked ^^^^^A @placed A @occupied >A @second BB>AvA^ @sell',
'gap':NEW+'>>>vvvvvvvvv M^>AvvvvAM B<vAA>> @preview A @built B< +A40 @inspect',
'schedule':PLOT+'@w1 w2240 @next A @tap L @left A @set B @done',
'schedule_left':PLOT+'@w1 w2240 @next L @left A @set',
'immediate':PLOT+'@w1 A @tap B @done',
'harvest':WEST+'Av^<Av @ready A @tap > @next A @set',
'fertilizer':WEST+'Av^> @ready AvA @accepted ^>AvA @duplicate',
'region':'w90 AA<<vvAvv @selected A w80 @empty B w35 @cancel',
'save':[SAVE+'@stored w2250 @clock EVENT @dismiss MvA^A<A w130 @target A w100 @confirm CONFIRM w160 @exit',TITLE+'@list AA w130 @loaded'],
'cancel_quit':[SAVE+'@stored w2250 EVENT @dismiss MvA^A<A w130 @target A @confirm B @back B w70 @cancel',TITLE+'@list AA w125 @loaded'],
'quit_two':[SAVE+'MvAvvvA w100 A w170 @saved MvA^A<A w130 @target A @confirm CONFIRM w150 @exit',TITLE+'@list AA w130 @loaded'],
'latest':[SAVE+'@stored MvAvvvA w100 @target A w170 @saved',TITLE+'@list AA w120 @loaded'],
'region_a':'w90 AA<<vvAvv @selected A w80 @empty A w35 @cancel',
'region_saved':[SAVE+'@stored','w90 AA<<vvAvv @selected A w80 @list B w35 @cancel'],
}
def execute(src,out,case):
    folder=out/case
    folder.mkdir(parents=True,exist_ok=False)
    seq=REPLAY[case]
    if isinstance(seq,str):seq=[seq]
    states={}
    for i,args in enumerate(seq):
        (folder/f'keys{i}.txt').write_text(args+'\n')
        with (folder/f'err{i}.txt').open('w') as e:
            subprocess.run([str(out/'probe'),str(src/'field.gba'),*args.split()],cwd=folder,stdout=subprocess.DEVNULL,stderr=e,check=True,timeout=90)
        (folder/'checkpoint.csv').rename(folder/f'frames{i}.csv')
        for r in csv.DictReader((folder/f'frames{i}.csv').open()):
            tag=r.pop('tag');states[tag]={k:int(v) for k,v in r.items()}
            path=folder/f'{tag}.ppm'
            with Image.open(path) as img:img.save(path.with_suffix('.png'))
            path.unlink()
    return states
def play(src,out,cases):
    compile_game_interface(src,out)
    result={}
    with ThreadPoolExecutor(max_workers=3) as pool:
        jobs={n:pool.submit(execute,src,out,n) for n in cases}
        for name,job in jobs.items():
            result[name]=job.result()
    (out/'states.json').write_text(json.dumps(result,indent=1)+'\n')
    return result
if __name__=='__main__':
    play(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),sys.argv[3:] or list(REPLAY))

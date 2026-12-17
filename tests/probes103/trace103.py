from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os,subprocess,sys,re
ver=sys.argv[1]
prog='./qa/mix'+ver
rom='../SimFarm-R102.gba' if ver=='102' else 'field.gba'
def run(name):
 pre='qa/'+name+ver
 start='w90 1 1 32 32 1 1 w220 '
 after=start+('2 ' if ver=='102' else '')
 args={'map':start+('8 16 16 16 1 w36 ' if ver!='102' else '')+('128 64 16 32 '*29)+'w900','title':'w4520','play':after+'r4 h16,450 h32,450 h128,480 h64,480 w2500','market':after+'8 16 16 16 16 16 16 16 16 1 '+('16 32 '*57)+'w550','pause':after+'8 64 16 16 1 128 128 1 w4280'}[name].split()
 subprocess.run([prog,rom,pre]+args,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,check=True)
 print(name,flush=True)
with ThreadPoolExecutor(3) as pool:list(pool.map(run,sys.argv[2:] or ['map','title','play','market','pause']))

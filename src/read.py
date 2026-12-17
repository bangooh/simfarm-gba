import zipfile,struct,pathlib
# build.py normalizes and authenticates the selected files before running here.
z=zipfile.ZipFile(pathlib.Path(__file__).resolve().with_name('dos.zip'))
data=z.read('SimFarm/MEGADATA.EEA')
idx=[(n.split(b'\0')[0].decode(),o) for n,o in struct.iter_unpack('<16sI',z.read('SimFarm/MEGADATA.IDX'))]
files={n:data[o:t] for (n,o),(_,t) in zip(idx,idx[1:])}

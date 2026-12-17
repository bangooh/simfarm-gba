"""Create R105's crop header in the temporary build using the validated DOS data."""
from read import z
from pathlib import Path

files = sorted(k for k in z.namelist() if k.startswith('SimFarm/CROPS/') and k.endswith('.CRP'))
if len(files) != 24:
    raise ValueError('Expected 24 supported crop records')
seed = [max(5, int.from_bytes(z.read(k)[5414:5416], 'little') // 4) for k in files]
with open('crop_files90.h', 'w', encoding='ascii') as out:
    out.write('#ifndef CROP_FILES90_H\n#define CROP_FILES90_H\n')
    out.write('#define CROP_SAVE_MAGIC90 0x4b4d4653u\n')
    out.write('static const char cropFiles90[24][13]={\n')
    for name in files:
        out.write(' "' + Path(name).name + '",\n')
    out.write('};\nstatic const unsigned short cropSeed90[24]={\n ')
    out.write(','.join(map(str, seed)) + '\n};\n#endif\n')

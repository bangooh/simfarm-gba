"""Build the DOS US map and regional weather choices for GBA Mode 4."""
from read import files, z
import struct

def emit(name, dimensions, data, ctype="unsigned char"):
    def initializer(a):
        if not isinstance(a, (tuple, list)):
            return str(a)
        return "{" + ",".join(initializer(v) for v in a) + "}"
    # The GBA DMA routine copies both the palette and image as 32-bit words.
    align = "_Alignas(4) " if ctype == "unsigned short" else ""
    return f"{align}static const {ctype} {name}{dimensions}={initializer(data)};\n"

# The scenario ODT starts with three 18x18 weather planes followed by the
# land mask. Each ASCII value 'a' through 'd' is one bar step, i.e. 32 of
# the 96 DOS pixels. Only cells marked 'b' in plane 3 can be selected.
weather = files["scenario.odt"].splitlines()[:4]
assert all(len(row) == 324 and set(row) <= set(b"abcd") for row in weather)
assert set(weather[3]) == set(b"ab") and weather[3].count(b"b") == 178
grid = [[[row[18*y+x] - ord("a") for row in weather]
         for x in range(18)] for y in range(18)]

# The lookup loop at SIMFARM.EXE 0x32342 compares the two coordinate
# arrays in increasing SSM index. The default marker is not a preset.
exe = z.read("SimFarm/SIMFARM.EXE")
points = list(zip(exe[0x8ad9e:0x8ada6], exe[0x8ada6:0x8adae]))
start_x, start_y = struct.unpack_from("<HH", exe, 0x8adb0)
assert len(set(points)) == 8 and (start_x, start_y) not in points
assert all(grid[y][x][3] for x, y in points + [(start_x, start_y)])
cx, cy = 99, 11
centers = [(cx+8*x, cy+8*y) for x, y in points]
values = [grid[y][x][:3] for x, y in points]

# Only the 288x288 map portion of SCENARIO.INT is used. Each GBA pixel
# averages four DOS pixels. This keeps thin state borders at half scale.
src = files["scenario.int"]
pal = list(struct.iter_unpack("BBB", files["scenario.pal"]))
assert len(src) == 640*480//2 and len(pal) == 16
def pixel(x, y):
    offset = y*320 + (x >> 3)
    bit = 7 - (x & 7)
    return pal[sum(((src[offset+80*p] >> bit) & 1) << p for p in range(4))]

def bgr(r, g, b):
    return (r >> 1) | ((g >> 1) << 5) | ((b >> 1) << 10)

# Leave 16 palette entries for the view controls. The first seven entries
# are black, white, yellow, green, blue, light gray and dark gray.
colors = [bgr(*pal[i]) for i in (0,15,1,8,6,12,14,13,2,3,4,5,7,9,10,11)]
lookup = {c:i for i,c in enumerate(colors)}
dst = bytearray(240*160)
for sy in range(146):
    for sx in range(146):
        x, y = 246+sx*2, 38+sy*2
        block = (pixel(x,y),pixel(x+1,y),pixel(x,y+1),pixel(x+1,y+1))
        avg = bgr(*[(sum(channel)+2)//4 for channel in zip(*block)])
        if avg not in lookup:
            lookup[avg] = len(colors)
            colors.append(avg)
        dst[(sy+6)*240+sx+94] = lookup[avg]
# The DOS terrain preview uses the four map pixels in FAR_MAPC.MBM for
# each tile. Reduce them to a single pixel using the scenario VGA palette.
# The first preview uses tiles 23..26. GENERATE uses 15..30 by rainfall.
# The port stores that class in the SCEN0 base range 21..24 and rocks
# in 200..203 for a compact preview. Do not modify the actual farm.
mbm = files["far_mapc.mbm"]
def mini_color95(t):
    src_id = t+335 if 200 <= t < 204 else t
    block = []
    for row in mbm[2*src_id:2*src_id+2]:
        for col in (0,1):
            idx = sum(((row >> (7-2*bit-col)) & 1) << bit for bit in range(4))
            block.append(pal[idx])
    avg = bgr(*[(sum(c)+2)//4 for c in zip(*block)])
    if avg not in lookup:
        lookup[avg] = len(colors)
        colors.append(avg)
    return lookup[avg]
terrain_colors = [mini_color95(t) for t in range(204)]
assert len(colors) <= 256 and colors[terrain_colors[23]] == bgr(*pal[11])
with open("regiondata93.h", "w", encoding="ascii") as f:
    f.write("// Generated from DOS SCENARIO.INT, SCENARIO.PAL, SCENARIO.ODT, FAR_MAPC.MBM and SIMFARM.EXE\n")
    f.write(f"enum {{REGION_X93={cx},REGION_Y93={cy},REGION_DEFAULT_X93={start_x},REGION_DEFAULT_Y93={start_y},REGION_DEFAULT93=0}};\n")
    f.write(emit("regionPalette93", "[256]", colors, "unsigned short"))
    f.write(emit("terrainColor95", "[204]", terrain_colors))
    f.write(emit("regionPixels93", "[19200]", struct.unpack("<19200H", dst), "unsigned short"))
    f.write(emit("regionGridXY93", "[8][2]", points))
    f.write(emit("regionCenters93", "[8][2]", centers))
    f.write(emit("regionValues93", "[8][3]", values))
    f.write(emit("regionGrid93", "[18][18][4]", grid))

# SIMFARM.EXE 0x41032 calls the weather reader in overlay 25 (0x4a398).
# Each channel is chosen independently. Each DAT file is 60 rows of 4
# weeks. A preset SSM is a saved farm, whose rainfall need not be the
# same as a fresh world selected at its position on the map.
def load_series(name, level):
    rows = [line.split(b",") for line in files[f"{name}{level}.dat"].splitlines()]
    assert len(rows) == 60 and all(len(r) == 4 for r in rows)
    return [int(value) for row in rows for value in row]

with open("climate93.h", "w", encoding="ascii") as f:
    f.write("// Generated from DOS rain, temp, and wind DAT files.\n")
    for axis, name in enumerate(("rain", "temp", "wind")):
        series = [load_series(name, level) for level in range(4)]
        assert all(0 <= v <= (7 if name == "rain" else 255)
                   for level in series for v in level)
        f.write(emit(name+"93", "[4][240]", series))
        # Compare against the source SSMs before the DOS startup routine
        # replaces their weather with the regional DATs at 0x41032.
        # Last two SSM rain series are not equal to any of the four DATs.
        for n, chosen in enumerate(values):
            expected = (2,2,3,0,2,2,None,None)[n] if name == "rain" else chosen[axis]
            preset = z.read(f"SimFarm/SCEN{n}.SSM")
            raw = list(preset[132804+(1,2,0)[axis]:133524:3])
            assert len(raw) == 240
            if expected is None:
                assert raw not in series
            else:
                assert raw == series[expected]

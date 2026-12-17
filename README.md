# SimFarm GBA · R105

[한국어 사용법](README.ko.md) · [External tools and notices](NOTICE.md)

Build a native Game Boy Advance cartridge image from your own English DOS copy of SimFarm. This repository contains the C and assembly engine, asset converters, build scripts and tests. The builder reads game data locally without running the DOS program. It works offline once you have prepared the dependencies.

**Bring your own game ZIP or installation folder.** The repository excludes the DOS game, extracted assets, saves, prebuilt executables and finished ROMs.

## R105 source beta

QUIT → YES highlights the active slot and asks before overwriting. SAVE AS prefers a free slot. R105 orders new saves across all slots. If R104 slots share a sequence number, their relative age cannot be recovered. In this case check the farm name and date before loading.

Two labels intentionally depart from the DOS presentation. LOAN PAYMENTS includes principal repayments and leaves the expense and profit calculations unchanged. The thermometer rounds (°F − 32) × 5/9 to the nearest degree Celsius. Disaster stars indicate active events. The thunder effect plays at 17/32 of its original amplitude. See [test results](tests/results105.txt) and [playtest notes](tests/playtest105/REGRESSION.md).

The reference build was verified on macOS ARM64. Windows, interactive GUI use, cartridge save retention and audio on physical GBA hardware are pending tests. Map navigation reuses cached tiles. Entering a map or advancing the date can still cause a pause.

The builder reads the DOS event and housing notices, additional menu captions and evaluation labels from your game files. No Internet connection is used by the builder. The optional DOS replays use the same normalized input as the game build. Set `SIMFARM_REPLAY_DOS=1` when using `--qa`. The separate `SIMFARM_TEST_INPUT` variable is for the optional original-data unit test.

## Prepare the tools

Open a terminal in the project root, next to `build.py`. Use Python 3.9–3.13. You can check your game files with Python alone before setting up the compiler.

~~~sh
python3 build.py "Sim-Farm_DOS_EN.zip" --check-only
~~~

On Windows, use `py -3` in place of `python3`. Substitute your own ZIP or folder path. This check verifies 36 required files without compiling or writing a ROM.

### 1. Place three files in `tools/`

Create a directory named `tools` beside `build.py`. Save the three files linked in [NOTICE.md](NOTICE.md#external-tool-inputs) there, keeping their original filenames.

| Local path | Purpose |
|---|---|
| `tools/opl3.c` and `tools/opl3.h` | Render the game's FM music during conversion |
| `tools/gbafix.c` | Read the standard GBA header as data |

Use the exact revisions linked in the notice. The builder checks the files locally and stops if a required input is missing or incompatible. It never downloads dependencies.

### 2. Install the Python packages

Run the commands for your platform. This separate setup step uses pip to install Pillow 11.3.0 and Zig 0.15.2. For an offline installation, supply the matching local wheels with `--no-index --find-links /path/to/wheels`.

**macOS and Linux**

~~~sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
~~~

**Windows PowerShell**

~~~powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
~~~

On macOS the host audio renderer uses Clang when available. You may need the Apple Command Line Tools.

## Build the ROM

In the examples below, replace `python` with `.venv/bin/python` on macOS or Linux and `.\.venv\Scripts\python.exe` on Windows. Choose a new output name. The builder protects existing ROMs and matching `.sav` files.

~~~sh
python build.py "Sim-Farm_DOS_EN.zip" -o "SimFarm-R105.gba"
~~~

If the game is in a folder or you keep the tools elsewhere, you can specify their paths directly.

~~~sh
python build.py "DOS Games/SimFarm" --opl3 "Nuked-OPL3" --header "gbafix.c" -o "MyFarm.gba"
~~~

For the beta, use the command line first. If you prefer the optional GUI, test `python -m tkinter` in the same environment. If a window cannot open, use the CLI. This check needs a desktop session.

For a graphical interface, run `python gui.py` with a Tk-enabled Python in a desktop session. Select **English** at the top, choose **ZIP…** or **Folder…**, then **Save as…**. Use **Show tool paths** if needed. Click **Build ROM** to see the build log, final size and SHA-256.

### Options

- `--opl3` selects the directory containing the two pinned Nuked-OPL3 files.
- `--header` accepts a local `gbafix.c`, a gbafix executable or your own homebrew GBA ROM. If `tools/gbafix.c` is absent, the builder also checks the system path for gbafix.
- `--zig` selects a Zig 0.15.2 executable. Otherwise the builder checks the `ZIG` environment variable, the ziglang package and the system path in that order.
- `--verbose` shows converter and compiler logs.
- `--allow-modified` lets developers test a changed engine with a different ROM hash. Input checks, GBA header checks and save protection still apply.

## Compatibility and verification

The builder checks each required file by size and SHA-256. The supported English release contains `SIMFARM.EXE`, `MEGADATA.EEA`, `MEGADATA.IDX`, `SCEN0.SSM` through `SCEN7.SSM`, 24 crop records under `CROPS` and `SOUND/SIMFARM.OPL`.

Use a single installation. Filenames are case-insensitive and the ZIP can have an enclosing folder. Extra files and personal saves are ignored. Modified or mixed installations fail validation. ZIPs must be unencrypted, stored or deflated and at most 32 MiB. Both input types have a limit of 8,192 entries.

The builder generates data in a temporary folder and compiles the engine for ARM7TDMI. The default build writes a ROM only after it matches the R105 reference of **11,967,908 bytes** and this SHA-256 digest.

~~~text
fec3e694199ab2fb4dc320be684318227035fa7ebece1680fceebf02435c2554
~~~

Use **128 KiB Flash**. R105 keeps the S102 format introduced in R102. Choose **START → FILE → LOAD GAME** to load a farm saved with R105.

## Development

~~~sh
python -B -m unittest discover -s tests -v
~~~

Set `SIMFARM_TEST_INPUT` to your own ZIP or game directory to enable the optional input integration test. The other tests use synthetic files. The `src/` directory contains the engine, linker script and asset converters. The top-level `dos_input.py` and `toolchain.py` validate game files and local tools.

This is an unofficial project. Keep game data and generated files out of commits. The R105 reference build was tested on macOS ARM64 with Python 3.9.6, Pillow 11.3.0, Zig 0.15.2 and Apple Clang 17. Native Windows builds and interactive GUI use remain unverified.


## R105 map and menu controls

- Both preset and generated farms open in EDIT. Press START, select MAP and choose a layer with A. Move the rectangle by one world tile with the D-pad or hold it to repeat. Press A to go to the previewed area, or B to discard the move and return to the layers. The rectangle covers the visible EDIT terrain (26 × 17 cells, or 30 × 17 with the toolbar hidden). PROPERTY uses separate 8 × 8 parcels for trading. Hold SELECT for the legend.
- START → EDIT returns to your current farm view. Press L for editing tools. Buy structures and water facilities in the fourth BUY tab.
- MARKET VALUE opens the chart and 16 crops together. Select a crop with the D-pad and press B to close. Preset farms start with 29 zero samples and the current price. Designed farms use the DOS price history formula with a timer independent of the terrain seed. Saved farms retain their stored prices.
- The black date and funds text sits one pixel lower within the same gray band. The help button now ends just above that band.

The gray footer shows the date and funds. The black row lists shortcuts. The atlas reuses its rendered map while its data stays valid. During a drought, EXAMINE distinguishes exposed riverbed from remaining water using the current terrain.

- In SELL, pick a type on the left and press A to enter its list. Empty types show NOTHING FOR SALE. Choose an item and press A to sell it immediately.
- In LOAD CROP, choose an unlocked crop on the left and press A. Choose its replacement on the right and press A to apply it.
- Press B in either list to go back to the left without making a change.

On the map, hold A to examine an object. Release A to return to the same tile. Selecting a field opens SCHEDULE. Selecting a parked aircraft opens its service controls.

The preview averages each DOS map tile into one pixel. H and T use black ink. GENERATE updates soil colors for the selected rainfall.

SELL shows three rows with item number, name, original grade stamp and price. Scroll with the D-pad. A, B, C and X represent livestock health, machine or aircraft wear, or crop loss. Equipment prices halve at 64, 128 and 192 damage.

Save and load keys now occupy the last two rows inside the wooden frame. Start with a fresh Flash image for R105.

Press once per intro card. Move on the US map with the D-pad, press A for the menu or B to return to the map. The eight yellow squares use the original farms. The other 170 locations generate terrain with the selected climate. In DESIGN, press GENERATE after changing river or lake settings, then choose PLAY!.

R105 reads and writes only S102 saves. Keep your old ROM and save together. Use a separate copy when testing an existing save. Each of the three slots stores one active farm. The fourth Flash page protects against interrupted writes.

Terrain generation, pathfinding, long-term economics and real hardware timing still need comparison. New farms start in April of the RTC year, or 2026 without a readable clock. The eight scenarios start in 1993.

Append `--qa --verbose` to run the Clang/UBSan region, evaluation, transaction and save tests in the temporary build folder. For an optional mGBA save and reboot smoke test on macOS, set `MGBA_INCLUDE` and `MGBA_LIB` to the appropriate development directories and add `--mgba-test`.

## R105 toolbar and Farm Expert

Hold A on the toolbar question mark to see tool labels. Release to dismiss. Windows → Farm Expert opens the field icon index. Press B for the six topics. The START menu has no SELECT guide.

## Purchases and quitting

BUY starts on Cow. Reopening keeps the selected item. LOAD CROP lists all 24 files. Choose the left slot, then the right file. In-use slots and duplicate crops are protected. QUIT defaults to Cancel. Yes opens the save slots and only exits after a successful write. No exits without saving.

## R105 controls and verification

- Hold A over a water facility, shed, barn, silo or animal to examine it. Release A to return to the same map position.
- Use START → SPEED to change the clock. In the edit toolbar, PLANT and SPRAY open their local choices. In SCHEDULE use left/right to move a month, L/R to move a week and up/down to focus the tools. Use CUT on the chosen week to interrupt a planting.
- BUY supports machinery on open ground or in a shed. Planes require an available airport. The shared equipment limit is 126. A on a parked plane opens service.
- DISABLE blocks locusts. For the five other disasters, the first selection clears DISABLE and the next starts the event if allowed.
- In the idle EDIT view B closes the window. Reopen with EDIT. In Farm Expert, A on the farmer in a detail view plays the rooster sound. The ABOUT credits advance automatically.
- Set `SIMFARM_REPLAY_DOS=1` with `--qa` for additional replay tests. These compare isolated traffic, economic and scenario data. The long simulation checks repeatability on the port. Full DOS playthroughs, every random interaction and cartridge timing remain unverified.

## R105 playback and QA

The builder uses the English DOS Sound Blaster Pro FM instrument bank. The eight songs are rendered to mono PCM. The GBA timer interrupt controls music and effect boundaries even during map updates. The 25 VOC samples are checked independently. See tests/sfx103.md for the replay method. Controller feedback, mixes and musical timbres still need listening tests on physical hardware. GBA RTC fallback year remains 2026. The extra DOS replays test individual calculations and saved scenarios. Full long-term DOS equivalence remains unverified.
